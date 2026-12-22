| setjmp.s - setjmp and longjmp for the 68000 family with a floating point unit
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0

	.globl	setjmp, longjmp

	.text
setjmp:
	move.l	4(%sp), %a0
	move.l	(%sp)+, %a1		| The stack as it will be after the return
	movem.l	%d2-%d7/%a2-%a7, (%a0)
	move.l	%a1, 48(%a0)
	fmovem.x %fp2-%fp7, 52(%a0)
	moveq	#0, %d0
	jmp	(%a1)

longjmp:
	move.l	4(%sp), %a0
	move.l	8(%sp), %d0
	bne	1f
	moveq	#1, %d0			| setjmp() must not seem to return for the first time
1:
	fmovem.x 52(%a0), %fp2-%fp7
	movem.l	(%a0)+, %d2-%d7/%a2-%a7
	move.l	(%a0), %a0
	jmp	(%a0)
