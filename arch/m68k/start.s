| start.s - the CoPro ROM's start-up, exception and context code for the 68000 family
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0
|
| The ROM is at &FFFF0000 and, after reset, also answers at 0. It runs where it is, as RAM is no
| faster. Its data is in the RAM below &8000, after the exception vectors.
|
| Everything runs in supervisor mode with the mask at 0, on one stack, on every member of the family.
| Interrupts are Tube IRQ at level 2, Tube NMI at level 5, and both together at level 7. All the code that
| knows what an exception puts on the stack is in this file. The status register is always at the top.
|
| C code keeps D2 to D7 and A2 to A6, and gives a result in D0.

	.set	TUBE_STATUS_3, 0xFFFE0004
	.set	TUBE_DATA_3, 0xFFFE0005
	.set	STACK, 0x8000
	.set	INTERRUPTS_ON, 0x2000
	.set	INTERRUPTS_OFF, 0x2700

	.globl	send_page, receive_page, save_context, restart, enter_program, set_transfer, interrupts_on, identify_cpu, new_code, start

	.section .start, "ax"
	.long	STACK
	.long	start

start:
	lea	data_start, %a0		| The data that is to survive a restart
	lea	data_end, %a1
	lea	data_image, %a2
1:
	cmp.l	%a0, %a1
	beq	restart
	move.b	(%a2)+, (%a0)+
	bra	1b

	.text

| Starts, or starts again after a program has ended, with nothing on the stack
restart:
	move.w	#INTERRUPTS_OFF, %sr
	lea	STACK, %sp
	lea	bss_start, %a0
	lea	bss_end, %a1
1:
	cmp.l	%a0, %a1
	beq	2f
	clr.b	(%a0)+
	bra	1b
2:
	lea	bad_vectors, %a1	| Vectors from 2 are for exceptions, the last of these standing for the rest
	lea	8, %a0
	moveq	#LAST_BAD, %d0
3:
	move.l	%a1, (%a0)+
	addq.l	#4, %a1
	dbra	%d0, 3b
	subq.l	#4, %a1
4:
	move.l	%a1, (%a0)+
	cmp.l	#0x400, %a0
	bne	4b
	move.l	#irq_entry, 26 * 4
	move.l	#ignore, 24 * 4		| An interrupt that went away
	move.l	#trap_12, 44 * 4
	moveq	#1, %d0			| Until a transfer says otherwise
	bsr	set_handler
	sub.l	%a6, %a6		| No caller's stack frame
	jmp	rom_main

| For an exception that nothing should cause. Each vector has its own BSR, which tells them apart.
bad_vectors:
	.rept	11
	bsr.w	bad
	.endr
	.set	LAST_BAD, 10
bad:
	move.l	(%sp)+, %d0
	sub.l	#bad_vectors + 4, %d0
	lsr.l	#2, %d0			| 0 for vector 2, a bus error
	move.l	2(%sp), %d1		| Where it happened, or just after
	cmp.l	#68000, exact_cpu
	bne	1f
	cmp.l	#2, %d0			| The 68000 puts four words more before these for a bus or address error
	bhs	1f
	move.l	10(%sp), %d1
1:
	lea	STACK, %sp
	move.w	#INTERRUPTS_ON, %sr
	move.l	%d1, -(%sp)
	move.l	%d0, -(%sp)
	jsr	exception
	bra	restart

ignore:
	rte

| void interrupts_on(void)
interrupts_on:
	move.w	#INTERRUPTS_ON, %sr
	rts

| IRQ: the C handler does the work. If it returns non-zero, the host has reported an error, so the
| operating system call under way will get no answer: go back to where that call began, by the
| context it saved, with interrupts on.
irq_entry:
	movem.l	%d0-%d1/%a0-%a1, -(%sp)
	jsr	irq_handler
	tst.l	%d0
	bne	1f
	movem.l	(%sp)+, %d0-%d1/%a0-%a1
	rte
1:
	lea	call_context, %a0
	movem.l	(%a0)+, %d2-%d7/%a2-%a7
	move.l	(%a0), %a0
	moveq	#1, %d0
	move.w	#INTERRUPTS_ON, %sr
	jmp	(%a0)

| TRAP #12: trap.c does the work, with the caller's registers and the address to go back to, and returns
| the C and V flags
trap_12:
	movem.l	%d0-%d7/%a0-%a6, -(%sp)
	move.l	%sp, %a1
	pea	62(%a1)			| Above them are the status register and that address
	move.l	%a0, -(%sp)
	move.l	%a1, -(%sp)
	jsr	trap
	lea	12(%sp), %sp
	and.w	#0xFFFC, 60(%sp)
	or.w	%d0, 60(%sp)
	movem.l	(%sp)+, %d0-%d7/%a0-%a6
	rte

| int save_context(void) - returns 0, and then 1 if an error ends the call
save_context:
	move.l	(%sp)+, %a1		| The stack as it will be after the return
	lea	call_context, %a0
	movem.l	%d2-%d7/%a2-%a7, (%a0)
	move.l	%a1, 48(%a0)
	moveq	#0, %d0
	jmp	(%a1)

| void enter_program(const mos_api *api, unsigned int address) - the program may use any register
enter_program:
	jsr	new_code		| The program has just come in by the Tube
	move.l	8(%sp), %a0
	move.l	4(%sp), -(%sp)
	jsr	(%a0)
	bra	restart

| void set_transfer(unsigned int address, int type) - called with interrupts for IRQ masked, with the
| type of transfer, 0 to 3. An NMI does the transfer, one interrupt for each byte or pair.
set_transfer:
	move.l	4(%sp), nmi_address
	move.l	8(%sp), %d0
set_handler:
	lsl.l	#3, %d0
	lea	handlers, %a0
	move.l	(%a0, %d0.l), 29 * 4
	move.l	4(%a0, %d0.l), 31 * 4
	rts

| For each type, the routines for level 5 and level 7
handlers:
	.long	write_1, both_write_1	| 0: single bytes to the host
	.long	read_1, both_read_1	| 1: single bytes from the host
	.long	write_2, both_write_2	| 2: pairs to the host
	.long	read_2, both_read_2	| 3: pairs from the host

| Level 7 cannot be masked, so if an IRQ comes during one of these routines, level 7 interrupts it. The
| byte is then left to the routine that was interrupted, which goes on with the mask at 7, as the same
| request does not interrupt that. The mask is 0 or 2 if none was interrupted, and 5 or 7 if one was.
| At 8 MHz there are 192 cycles for a byte. These take 140, or 162 from level 7.
	.macro	at_level_7 routine
	btst	#0, (%sp)
	beq	\routine
	or.w	#0x0700, (%sp)
	rte
	.endm

both_write_1:
	at_level_7 write_1
write_1:
	move.l	%a0, -(%sp)
	move.l	nmi_address.w, %a0
	move.b	(%a0)+, TUBE_DATA_3
	move.l	%a0, nmi_address.w
	move.l	(%sp)+, %a0
	rte

both_read_1:
	at_level_7 read_1
read_1:
	move.l	%a0, -(%sp)
	move.l	nmi_address.w, %a0
	move.b	TUBE_DATA_3, (%a0)+
	move.l	%a0, nmi_address.w
	move.l	(%sp)+, %a0
	rte

both_write_2:
	at_level_7 write_2
write_2:
	move.l	%a0, -(%sp)
	move.l	nmi_address.w, %a0
	move.b	(%a0)+, TUBE_DATA_3
	move.b	(%a0)+, TUBE_DATA_3
	move.l	%a0, nmi_address.w
	move.l	(%sp)+, %a0
	rte

both_read_2:
	at_level_7 read_2
read_2:
	move.l	%a0, -(%sp)
	move.l	nmi_address.w, %a0
	move.b	TUBE_DATA_3, (%a0)+
	move.b	TUBE_DATA_3, (%a0)+
	move.l	%a0, nmi_address.w
	move.l	(%sp)+, %a0
	rte

| void send_page(const unsigned char *page), void receive_page(unsigned char *page) - see tube.h. The host
| allows 10 microseconds a byte, 80 cycles at 8 MHz. These take 42. What the compiler makes of the
| same in C takes 82 or more.
send_page:
	move.l	4(%sp), %a0
	lea	TUBE_STATUS_3, %a1
	move.w	#255, %d0
1:
	tst.b	(%a1)
	bpl	1b
	move.b	(%a0)+, 1(%a1)
	dbra	%d0, 1b
2:
	tst.b	(%a1)
	bpl	2b
	move.b	%d0, 1(%a1)
	rts

receive_page:
	move.l	4(%sp), %a0
	lea	TUBE_STATUS_3, %a1
	move.w	#255, %d0
1:
	tst.b	(%a1)
	bpl	1b
	move.b	1(%a1), (%a0)+
	dbra	%d0, 1b
	rts

| unsigned int identify_cpu(unsigned int *features) - returns 68000, 68010, 68020, 68030 or 68040, and
| sets features as in mosapi.h. It tries instructions that only some have. Those that a CPU does not
| have go to where A2 says. They are given as words because the assembler is told to allow only the 68000's.
| A 68008 cannot be told from a 68000, and nothing needs to. A 68EC030 seems to have an MMU.
	.set	FEATURE_FPU, 1
	.set	FEATURE_MMU, 2
	.set	FEATURE_CACHE, 4

	.macro	otherwise label
	lea	\label, %a2
	.endm

identify_cpu:
	move.l	4(%sp), %a0
	movem.l	%d2-%d3/%a2-%a3, -(%sp)
	move.l	4 * 4, -(%sp)
	move.l	11 * 4, -(%sp)
	move.l	#not_this_cpu, 4 * 4	| Illegal instruction
	move.l	#not_this_cpu, 11 * 4	| Coprocessor instruction
	move.l	%sp, %a3
	moveq	#0, %d2
	move.l	#68000, %d0
	otherwise identified
	.word	0x4E7A, 0x1801		| MOVEC VBR, D1
	move.l	#68010, %d0
	.word	0x4E7A, 0x1002		| MOVEC CACR, D1
	moveq	#FEATURE_CACHE, %d2
	move.l	#68040, %d0
	otherwise 1f
	.word	0x4E7A, 0x1802		| MOVEC CAAR, D1
	move.l	#68020, %d0		| Only the 68030's data cache has a bit to turn it on
	move.l	#0x100, %d1
	.word	0x4E7B, 0x1002		| MOVEC D1, CACR
	.word	0x4E7A, 0x1002		| MOVEC CACR, D1
	move.l	%d1, %d3
	moveq	#0, %d1
	.word	0x4E7B, 0x1002		| MOVEC D1, CACR
	btst	#8, %d3
	beq	2f
	move.l	#68030, %d0
	otherwise 2f
	subq.l	#4, %sp
	.word	0xF017, 0x4200		| PMOVE TC, (SP)
	addq.l	#4, %sp
	or.w	#FEATURE_MMU, %d2
	bra	2f
1:
	otherwise 2f
	.word	0x4E7A, 0x1003		| MOVEC TC, D1
	or.w	#FEATURE_MMU, %d2
2:
	otherwise identified
	.word	0xF280, 0x0000		| FNOP
	or.w	#FEATURE_FPU, %d2
identified:
	move.l	%a3, %sp
	move.l	(%sp)+, 11 * 4
	move.l	(%sp)+, 4 * 4
	move.l	%d2, (%a0)
	move.l	%d0, exact_cpu
	cmp.l	#68020, %d0		| The instruction cache is made ready and turned on. That of the 68040 is not
	blo	1f			| the same, and stays off.
	cmp.l	#68040, %d0
	beq	1f
	moveq	#9, %d1
	.word	0x4E7B, 0x1002		| MOVEC D1, CACR
1:
	movem.l	(%sp)+, %d2-%d3/%a2-%a3
	rts

not_this_cpu:
	move.l	%a3, %sp
	jmp	(%a2)

| void new_code(void *address, unsigned int length) - forgets old instructions, if there is a cache
| that holds them
new_code:
	cmp.l	#68020, exact_cpu
	blo	2f
	cmp.l	#68040, exact_cpu
	beq	1f
	.word	0x4E7A, 0x0002		| MOVEC CACR, D0
	or.w	#8, %d0			| Clear the instruction cache
	.word	0x4E7B, 0x0002		| MOVEC D0, CACR
	rts
1:
	.word	0xF4F8			| CPUSHA BC
2:
	rts

	.bss
	.even
nmi_address:
	.long	0
exact_cpu:
	.long	0
