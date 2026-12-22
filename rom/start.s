; start.s - the CoPro ROM's start-up, exception and context code for the ARM2 (26-bit)
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
; Licence: GPL-3.0
;
; The ROM is at &3000000 and, after reset, also answers at 0. It copies itself to RAM at &1000,
; where it is linked to run, because RAM is up to ten times as fast.
;
; Everything runs in SVC mode, with interrupts on. FIQ code uses only R10 to R14, because the
; ARM1 that AESulator emulates has no FIQ copies of R8 and R9.
;
; C code expects a function to return with the flags as they were (APCS-26), so these end in MOVS
; pc, lr or its equal, which also puts back the interrupt bits and the mode.

r0	RN	0
r1	RN	1
r2	RN	2
r3	RN	3
r4	RN	4
r5	RN	5
r6	RN	6
r7	RN	7
r8	RN	8
r9	RN	9
r10	RN	10
r11	RN	11
r12	RN	12
sp	RN	13
lr	RN	14
pc	RN	15

ROM_BASE	EQU	&3000000
ROM_SIZE	EQU	&4000
RAM_BASE	EQU	&1000
TUBE_BASE	EQU	&1000000
SVC_STACK	EQU	&8000
IRQ_STACK	EQU	&7400
FIQ_VECTOR	EQU	&3C

	IMPORT	|rom_main|
	IMPORT	|irq_handler|
	IMPORT	|call_context|
	IMPORT	|Image$$ZI$$Base|
	IMPORT	|Image$$ZI$$Limit|
	EXPORT	|save_context|
	EXPORT	|restart|
	EXPORT	|enter_program|
	EXPORT	|set_transfer|
	EXPORT	|interrupts_on|

	AREA	|A$$Start|, CODE, READONLY
	ENTRY

	ADD	pc, pc, #ROM_BASE	; Running at 0: go on at the same place in the ROM proper
	MOV	r0, r0
	MOV	r0, #ROM_BASE
	MOV	r1, #RAM_BASE
	MOV	r2, #ROM_SIZE
copy
	LDMIA	r0!, {r3, r4, r5, r6}
	STMIA	r1!, {r3, r4, r5, r6}
	SUBS	r2, r2, #16
	BNE	copy
	LDR	pc, =restart

; Starts, or starts again after a program has ended, with nothing on the stacks.
|restart|
	TEQP	pc, #&0C000003	; SVC mode, interrupts off
	MOV	r0, r0
	LDR	sp, =SVC_STACK
	LDR	r0, =|Image$$ZI$$Base|
	LDR	r1, =|Image$$ZI$$Limit|
	MOV	r2, #0
clear
	CMP	r0, r1
	STRCC	r2, [r0], #4
	BCC	clear
	ADR	r0, vectors
	MOV	r1, #0
	LDMIA	r0!, {r2, r3, r4, r5, r6, r7, r8, r9}
	STMIA	r1!, {r2, r3, r4, r5, r6, r7, r8, r9}
	LDMIA	r0!, {r2, r3, r4, r5, r6, r7, r8, r9}
	STMIA	r1!, {r2, r3, r4, r5, r6, r7, r8, r9}
	TEQP	pc, #&0C000002	; IRQ mode, to set its stack
	MOV	r0, r0
	LDR	sp, =IRQ_STACK
	TEQP	pc, #&0C000003
	MOV	r0, r0
	MOV	r11, #0	; No caller's stack frame
	B	|rom_main|

vectors
	LDR	pc, [pc, #&18]	; Each loads the address 8 words further on
	LDR	pc, [pc, #&18]
	LDR	pc, [pc, #&18]
	LDR	pc, [pc, #&18]
	LDR	pc, [pc, #&18]
	LDR	pc, [pc, #&18]
	LDR	pc, [pc, #&18]
	LDR	pc, [pc, #&18]
	DCD	|restart|	; Reset
	DCD	bad_undefined
	DCD	bad_swi
	DCD	bad_prefetch
	DCD	bad_data
	DCD	bad_address
	DCD	irq_entry
	DCD	fiq_read_1

	IMPORT	|exception|
bad_undefined
	MOV	r0, #0
	B	bad
bad_swi
	MOV	r0, #1
	B	bad
bad_prefetch
	MOV	r0, #2
	B	bad
bad_data
	MOV	r0, #3
	B	bad
bad_address
	MOV	r0, #4
bad
	BIC	r1, lr, #&FC000003	; Where it happened, or just after
	LDR	sp, =SVC_STACK
	TEQP	pc, #3	; Interrupts on
	MOV	r0, r0
	BL	|exception|
	B	|restart|

; void interrupts_on(void)
|interrupts_on|
	BIC	lr, lr, #&0C000000
	MOVS	pc, lr

; IRQ: the C handler does the work. If it returns non-zero, the host has reported an error, so
; the operating system call under way will get no answer: go back to where that call began, by
; the context it saved, with interrupts on.
irq_entry
	SUB	lr, lr, #4
	STMFD	sp!, {r0, r1, r2, r3, r12, lr}
	BL	|irq_handler|
	CMP	r0, #0
	LDMEQFD	sp!, {r0, r1, r2, r3, r12, pc}^
	LDR	sp, =IRQ_STACK
	TEQP	pc, #3
	MOV	r0, r0
	LDR	r1, =|call_context|
	MOV	r0, #1
	LDMIA	r1, {r4, r5, r6, r7, r8, r9, r10, r11, sp, pc}^

; int save_context(void) - returns 0, and then 1 if an error ends the call
|save_context|
	LDR	r0, =|call_context|
	STMIA	r0, {r4, r5, r6, r7, r8, r9, r10, r11, sp, lr}
	MOV	r0, #0
	MOVS	pc, lr

; void enter_program(const mos_api *api) - the program may use any register
|enter_program|
	MOV	r1, #&8000
	MOV	lr, pc
	MOV	pc, r1
	B	|restart|

; void set_transfer(unsigned int address, int type) - called in IRQ mode, with the type of
; transfer, 0 to 7. FIQ does the transfer, one interrupt for each byte or pair. The 256-byte types
; go the same way as single bytes, as the host counts them.
|set_transfer|
	ADR	r2, handlers
	LDR	r2, [r2, r1, LSL #2]
	MOV	r3, #FIQ_VECTOR
	TEQP	pc, #&0C000001	; FIQ mode, to set its registers
	MOV	r0, r0
	MOV	r10, #TUBE_BASE
	MOV	r11, r0
	STR	r2, [r3]
	TEQP	pc, #&0C000002	; Back to IRQ mode, still with FIQ off
	MOV	r0, r0
	ORR	lr, lr, #&04000000
	MOVS	pc, lr

handlers
	DCD	fiq_write_1	; 0: single bytes to the host
	DCD	fiq_read_1	; 1: single bytes from the host
	DCD	fiq_write_2	; 2: pairs to the host
	DCD	fiq_read_2	; 3: pairs from the host
	DCD	fiq_read_1	; 4 and 5: no data
	DCD	fiq_read_1
	DCD	fiq_write_1	; 6: 256 bytes to the host
	DCD	fiq_read_1	; 7: 256 bytes from the host

fiq_write_1
	LDRB	r12, [r11], #1
	STRB	r12, [r10, #&14]
	SUBS	pc, lr, #4
fiq_read_1
	LDRB	r12, [r10, #&14]
	STRB	r12, [r11], #1
	SUBS	pc, lr, #4
fiq_write_2
	LDRB	r12, [r11], #1
	STRB	r12, [r10, #&14]
	LDRB	r12, [r11], #1
	STRB	r12, [r10, #&14]
	SUBS	pc, lr, #4
fiq_read_2
	LDRB	r12, [r10, #&14]
	STRB	r12, [r11], #1
	LDRB	r12, [r10, #&14]
	STRB	r12, [r11], #1
	SUBS	pc, lr, #4

	LTORG
	END
