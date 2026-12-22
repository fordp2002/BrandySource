@ callcode.s - enters machine code for CALL and USR
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0

	.global	enter_code

	.text
@ int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result)
@
@ Calls the code with R0 to R11 as given, and V clear. Sets *result to its R0, and returns 1 if
@ it came back with V set, otherwise 0. The code may change any register but R13.
enter_code:
	push	{r2, r4-r11, lr}
	vpush	{d8-d15}
	mov	r12, r1
	ldmia	r0, {r0-r11}
	cmp	r0, r0	@ Clears V
	blx	r12
	mov	r1, #0
	movvs	r1, #1
	vpop	{d8-d15}
	pop	{r2, r4-r11, lr}
	str	r0, [r2]
	mov	r0, r1
	bx	lr
