@ calls.s - calls PiTubeDirect's supervisor, and is called by it
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0

	.set	OS_WriteC, 0x00
	.set	OS_Exit, 0x11
	.set	OS_EnterOS, 0x16
	.set	OS_CallASWI, 0x6F
	.set	USER_MODE, 0x10
	.set	FIQ_MODE, 0x11

	.global	native_call
	.global	native_write
	.global	native_exit
	.global	error_handler
	.global	escape_handler
	.global	supervisor_stacks

	.text
@ int native_call(int number, unsigned int registers[6])
@
@ Calls the SWI with R0 to R5 as given, and sets them to what it gives. Returns the carry flag.
native_call:
	push	{r1, r4-r11, lr}
	mov	r10, r0
	ldmia	r1, {r0-r5}
	svc	OS_CallASWI
	ldr	r12, [sp]
	stmia	r12, {r0-r5}
	mov	r0, #0
	adc	r0, r0, #0
	pop	{r1, r4-r11, pc}

@ void native_write(int c)
native_write:
	push	{r4, lr}
	svc	OS_WriteC
	pop	{r4, pc}

@ void native_exit(void)
native_exit:
	svc	OS_Exit

@ The supervisor comes here in user mode when the BBC sends an error, or a call of its own fails, and does not
@ go back to what it interrupted. That is still on its stacks. Without this they would fill up after some
@ thousands of errors.
error_handler:
	svc	OS_EnterOS
	cpsid	if
	ldr	r1, =supervisor_stacks
	ldmia	r1, {r2, r3}
	mov	sp, r2
	cpsid	if, #FIQ_MODE
	mov	sp, r3
	cpsie	if, #USER_MODE
	bic	sp, sp, #7	@ It may have come from anywhere
	bl	native_error	@ Never returns

@ In the supervisor's interrupt, with the state of Escape in R11: &40, or 0 when it has been acknowledged. R11
@ and R12 may be changed.
escape_handler:
	ldr	r12, =escape_flag
	strb	r11, [r12]
	bx	lr
	.ltorg

	.bss
	.balign	4
supervisor_stacks:
	.space	8
