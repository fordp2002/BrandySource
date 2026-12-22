@ setjmp.s - setjmp and longjmp for 32-bit ARM code with a VFP
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0

	.global	setjmp
	.global	longjmp

	.text
setjmp:
	mov	r12, sp
	stmia	r0!, {r4-r12, lr}
	vstmia	r0, {d8-d15}
	mov	r0, #0
	bx	lr

longjmp:
	ldmia	r0!, {r4-r12, lr}
	mov	sp, r12
	vldmia	r0, {d8-d15}
	movs	r0, r1
	moveq	r0, #1	@ setjmp() must not seem to return for the first time
	bx	lr
