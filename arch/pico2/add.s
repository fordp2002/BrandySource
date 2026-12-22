@ add.s - addition and subtraction of doubles on the Raspberry Pi Pico 2
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0
@
@ GCC's own library does these, but it can round the last bit the wrong way when the exponents are 33 apart and the
@ signs differ. The linker sends every use here (--wrap), and those that could be such go to apart.c.

	.syntax	unified
	.thumb

	.global	__wrap___aeabi_dadd
	.global	__wrap___aeabi_dsub
	.global	__wrap___aeabi_drsub

	.equ	EXPONENT, 1 << 21	@ The high words have it here, without their signs

	.text
	.thumb_func
__wrap___aeabi_drsub:
	eor	r1, r1, #0x80000000
	b	__wrap___aeabi_dadd

	.balign	4
	.thumb_func
__wrap___aeabi_dsub:
	eor	r3, r3, #0x80000000

@ The difference of the high words is from 32 to 34 exponents, either way, for all that are 33 apart
	.thumb_func
__wrap___aeabi_dadd:
	lsl	r12, r1, #1
	sub	r12, r12, r3, lsl #1
	sub	r12, r12, #32 * EXPONENT
	cmp	r12, #3 * EXPONENT
	blo	add_apart
	add	r12, r12, #(32 + 35) * EXPONENT
	cmp	r12, #3 * EXPONENT
	blo	add_apart
	b	__real___aeabi_dadd
