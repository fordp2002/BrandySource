@ upper-pinative.s - for CALL: changes a string to capitals, as in CALL code%,a$
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
@ Licence: GPL-3.0
@
@ R9 has the address of the parameter list. Its first word is the address of the string's information
@ block: the string's address, then its length in a byte. The block can be at any address, so its
@ bytes are read one by one.

	.syntax	unified
	.arm
	ldr	r0, [r9]
	ldrb	r1, [r0]
	ldrb	r2, [r0, #1]
	orr	r1, r1, r2, lsl #8
	ldrb	r2, [r0, #2]
	orr	r1, r1, r2, lsl #16
	ldrb	r2, [r0, #3]
	orr	r1, r1, r2, lsl #24	@ The string
	ldrb	r3, [r0, #4]		@ Its length
again:
	subs	r3, r3, #1
	bmi	done
	ldrb	r2, [r1], #1
	cmp	r2, #'a'
	blo	again
	cmp	r2, #'z'
	bicls	r2, r2, #32
	strb	r2, [r1, #-1]
	b	again
done:
	cmp	r0, r0			@ Clears V: there is no error
	bx	lr
