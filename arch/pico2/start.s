@ start.s - the CoPro ROM's start-up, interrupt and context code for the Raspberry Pi Pico 2
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0
@
@ The ROM runs in RAM, at &20000000, and everything is on one stack, in thread mode with the main stack
@ pointer. The interrupts, most urgent first:
@
@   25  a message from the other core, that the host has used the Tube: bus_interrupt()
@   47  the Tube chip's NMI
@   46  the Tube chip's IRQ
@
@ The last two come from the Tube chip in ula.c by software. The first can interrupt them, which is why a client
@ that waits inside its interrupts for the host still works. "Interrupts off" is only ever for those two.

	.syntax	unified
	.thumb

	.set	STACK, 0x20004000
	.set	RAM_END, 0x20082000
	.set	BUS, 25
	.set	CLIENT_IRQ, 46
	.set	CLIENT_NMI, 47
	.set	INTERRUPTS, 52			@ How many the chip has
	.set	BUS_PRIORITY, 0x00
	.set	NMI_PRIORITY, 0x40
	.set	IRQ_PRIORITY, 0x80
	.set	INTERRUPTS_OFF, NMI_PRIORITY	@ For BASEPRI: nothing less urgent than that, or as urgent

	.set	NVIC_ENABLE_0, 0xE000E100
	.set	NVIC_ACTIVE_0, 0xE000E300
	.set	NVIC_PRIORITY, 0xE000E400
	.set	SCB, 0xE000ED00
	.set	VECTORS, 0x08			@ Offsets from that
	.set	CONFIGURATION, 0x14
	.set	HANDLER_CONTROL, 0x24
	.set	TRAP_DIVIDE, 0x10
	.set	FAULTS_ON, 0x70000
	.set	COPROCESSORS, 0x88
	.set	DOUBLES_ON, 0x300		@ Coprocessor 4, for programs

	.set	FRAME, 32			@ What an interrupt puts on the stack: R0 to R3, R12, R14, PC and PSR
	.set	FRAME_PC, 24
	.set	FRAME_PSR, 28
	.set	THUMB, 0x01000000		@ In the PSR
	.set	MISALIGNED, 0x200		@ There are four more bytes above the frame
	.set	RETURN_TO_THREAD, 0xFFFFFFF9
	.set	RETURN_TO_HANDLER, 0xFFFFFFF1

	.global	save_context, restart, enter_program, interrupts_on, leave_interrupts, boot, start, held

	.macro	function name
	.balign	4
	.thumb_func
\name:
	.endm

	.section .start, "ax"
	.word	STACK
	.word	boot
	.rept	14
	.word	fault
	.endr
	.rept	BUS
	.word	fault
	.endr
	.word	bus_interrupt
	.rept	CLIENT_IRQ - BUS - 1
	.word	fault
	.endr
	.word	irq_entry
	.word	nmi_interrupt
	.rept	INTERRUPTS - CLIENT_NMI - 1
	.word	fault
	.endr

	.text

@ Once, when the ROM has been put in RAM
function boot
	cpsid	i
	ldr	sp, =STACK
	ldr	r0, =SCB
	movs	r1, #0x20000000
	str	r1, [r0, #VECTORS]
	ldr	r1, [r0, #CONFIGURATION]
	orr	r1, #TRAP_DIVIDE
	str	r1, [r0, #CONFIGURATION]
	ldr	r1, =FAULTS_ON
	str	r1, [r0, #HANDLER_CONTROL]
	mov	r1, #DOUBLES_ON
	str	r1, [r0, #COPROCESSORS]
	dsb
	isb
	ldr	r0, =NVIC_PRIORITY
	movs	r1, #BUS_PRIORITY
	strb	r1, [r0, #BUS]
	movs	r1, #NMI_PRIORITY
	strb	r1, [r0, #CLIENT_NMI]
	movs	r1, #IRQ_PRIORITY
	strb	r1, [r0, #CLIENT_IRQ]
	ldr	r0, =ula_start
	ldr	r1, =ula_end
	movs	r2, #0
1:
	str	r2, [r0], #4
	cmp	r0, r1
	blo	1b
	bl	ula_reset
	ldr	r0, =NVIC_ENABLE_0
	ldr	r1, =1 << BUS
	str	r1, [r0]
	ldr	r1, =(1 << (CLIENT_IRQ - 32)) | (1 << (CLIENT_NMI - 32))
	str	r1, [r0, #4]

@ After each reset too
function start
	movs	r0, #INTERRUPTS_OFF
	msr	basepri, r0
	cpsie	i			@ The Tube chip must go on
	ldr	r0, =data_start		@ The data that is to survive a restart
	ldr	r1, =data_end
	ldr	r2, =data_image
1:
	cmp	r0, r1
	beq	restart
	ldrb	r3, [r2], #1
	strb	r3, [r0], #1
	b	1b

@ Starts, or starts again after a program has ended, with nothing on the stack
function restart
	movs	r0, #INTERRUPTS_OFF
	msr	basepri, r0
	ldr	sp, =STACK
	ldr	r0, =bss_start
	ldr	r1, =bss_end
	movs	r2, #0
1:
	cmp	r0, r1
	beq	2f
	str	r2, [r0], #4
	b	1b
2:
	bl	rom_main
	b	restart

@ While the host holds the reset line
function held
	movs	r0, #INTERRUPTS_OFF
	msr	basepri, r0
	cpsie	i
1:
	wfi
	b	1b

@ void interrupts_on(void)
function interrupts_on
	movs	r0, #0
	msr	basepri, r0
	bx	lr

@ IRQ: the C handler does the work. If it returns non-zero, the host has reported an error, so the operating system
@ call under way will get no answer: go back to where that call began, by the context it saved. This interrupt is
@ the least urgent, so what it interrupted was no other. It ends as any does, but with a frame made here.
function irq_entry
	push	{r4, lr}
	bl	irq_handler
	cbnz	r0, 1f
	pop	{r4, pc}
1:
	ldr	r0, =call_context
	ldmia	r0!, {r4-r11}
	ldmia	r0, {r1, r2}		@ The stack pointer and the return address
	ldr	r12, =THUMB
	subs	r3, r1, #FRAME
	tst	r1, #4			@ A frame is at a multiple of 8
	itt	ne
	subne	r3, #4
	orrne	r12, #MISALIGNED
	mov	sp, r3			@ First, as another interrupt uses what is below
	movs	r0, #1
	str	r0, [sp]
	bic	r2, #1
	str	r2, [sp, #FRAME_PC]
	str	r12, [sp, #FRAME_PSR]
	ldr	lr, =RETURN_TO_THREAD
	bx	lr

@ int save_context(void) - returns 0, and then 1 if an error ends the call
function save_context
	ldr	r0, =call_context
	stmia	r0!, {r4-r11}
	str	sp, [r0]
	str	lr, [r0, #4]
	movs	r0, #0
	bx	lr

@ void enter_program(const mos_api *api, unsigned int address) - the program may use any register
function enter_program
	dsb				@ The program has just come in by the Tube
	isb
	orr	r1, #1			@ As Thumb code
	blx	r1
	b	restart

@ void leave_interrupts(void (*next)(void)) - leaves every interrupt under way, and goes on at next in thread mode with
@ an empty stack. The CPU knows which it has begun and not ended, so each must be ended in turn.
function leave_interrupts
	cpsid	i
	mov	r4, r0
function leave_one
	ldr	sp, =STACK - FRAME
	mrs	r0, ipsr
	ldr	r1, =NVIC_ACTIVE_0
	ldr	r2, [r1]
	ldr	r1, [r1, #4]
	movs	r3, #BUS + 16		@ Which is the one below this? In the order in which they can be
	cmp	r0, r3
	beq	1f
	tst	r2, #1 << BUS
	bne	3f
1:
	movs	r3, #CLIENT_NMI + 16
	cmp	r0, r3
	beq	2f
	tst	r1, #1 << (CLIENT_NMI - 32)
	bne	3f
2:
	movs	r3, #CLIENT_IRQ + 16
	cmp	r0, r3
	beq	4f
	tst	r1, #1 << (CLIENT_IRQ - 32)
	beq	4f
3:
	ldr	r2, =leave_one
	ldr	lr, =RETURN_TO_HANDLER
	b	5f
4:
	movs	r3, #0			@ None
	mov	r2, r4
	ldr	lr, =RETURN_TO_THREAD
5:
	bic	r2, #1
	str	r2, [sp, #FRAME_PC]
	orr	r3, #THUMB
	str	r3, [sp, #FRAME_PSR]
	bx	lr

@ An instruction that cannot be obeyed, or an interrupt that nothing should cause
function fault
	mov	r5, sp
	ldr	sp, =STACK		@ The program's may be what is wrong
	movs	r6, #0			@ Where it happened
	ldr	r0, =0x20000000
	ldr	r1, =RAM_END - FRAME
	cmp	r5, r0
	blo	1f
	cmp	r5, r1
	bhi	1f
	ldr	r6, [r5, #FRAME_PC]
1:
	bl	fault_kind
	mov	r5, r0
	ldr	r0, =after_fault
	b	leave_interrupts

function after_fault
	movs	r0, #0
	msr	basepri, r0
	cpsie	i
	mov	r0, r5
	mov	r1, r6
	bl	exception
	b	restart

	.ltorg
