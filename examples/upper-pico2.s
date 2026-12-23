@ upper-pico2.s - for CALL: changes a string to capitals, as in CALL code%,a$
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
@ Licence: GPL-3.0
@
@ R9 has the address of the parameter list. Its first word is the address of the string's information
@ block: the string's address, then its length in a byte.

	.syntax	unified
	.thumb
	ldr	r0, [r9]
	ldr	r1, [r0]		@ The string
	ldrb	r3, [r0, #4]		@ Its length
again:
	subs	r3, r3, #1
	bmi	done
	ldrb	r2, [r1], #1
	cmp	r2, #'a'
	blo	again
	cmp	r2, #'z'
	bhi	again
	bic	r2, r2, #32
	strb	r2, [r1, #-1]
	b	again
done:
	cmp	r0, r0			@ Clears V: there is no error
	bx	lr
