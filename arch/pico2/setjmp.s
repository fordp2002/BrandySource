@ setjmp.s - setjmp and longjmp for Thumb code
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0

	.syntax	unified
	.thumb

	.global	setjmp, longjmp

	.text
	.thumb_func
setjmp:
	stmia	r0!, {r4-r11}
	str	sp, [r0]
	str	lr, [r0, #4]
	movs	r0, #0
	bx	lr

	.thumb_func
longjmp:
	ldmia	r0!, {r4-r11}
	ldr	r2, [r0]
	mov	sp, r2
	ldr	lr, [r0, #4]
	movs	r0, r1
	it	eq
	moveq	r0, #1		@ setjmp() must not seem to return for the first time
	bx	lr
