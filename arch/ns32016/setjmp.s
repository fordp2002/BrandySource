# setjmp.s - setjmp and longjmp for the 32016, with a 32081 or without
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0

	.globl	_setjmp, _longjmp

	.text
_setjmp:
	movd	4(sp),r0
	movd	tos,r1			# Where to return. The stack is now as it will be after that
	movd	r3,0(r0)
	movd	r4,4(r0)
	movd	r5,8(r0)
	movd	r6,12(r0)
	movd	r7,16(r0)
	sprd	fp,20(r0)
	sprd	sp,24(r0)
	movd	r1,28(r0)
	.if	FPU
	movl	f4,32(r0)
	movl	f6,40(r0)
	.endif
	movqd	0,r0
	jump	0(r1)

_longjmp:
	movd	4(sp),r1
	movd	8(sp),r0
	cmpqd	0,r0
	bne	1f
	movqd	1,r0			# setjmp() must not seem to return for the first time
1:
	movd	0(r1),r3
	movd	4(r1),r4
	movd	8(r1),r5
	movd	12(r1),r6
	movd	16(r1),r7
	lprd	fp,20(r1)
	lprd	sp,24(r1)
	.if	FPU
	movl	32(r1),f4
	movl	40(r1),f6
	.endif
	movd	28(r1),r1
	jump	0(r1)
