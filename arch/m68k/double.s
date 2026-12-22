| double.s - the usual cases of arithmetic with doubles, for speed
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0
|
| GCC's routines, in third_party/libgcc, multiply and divide a bit at a time. These use the CPU's own
| multiply and divide. What is not usual (0, infinity, NaN, and numbers too small to have all their bits,
| whether given or as the result) goes on to GCC's, whose names then end in _any. Everything rounds to the
| nearest, and to even if halfway.
|
| A double has its sign in bit 31 of the first long, the exponent in bits 30 to 20, and the rest is the
| fraction. The top bit of the fraction, which is not in the number, would be bit 20. Most of these keep
| the exponent, less 1, in bits 14 to 4 of a word, as the number has it. Then adding that word to the
| fraction with its top bit in place makes the number, and rounding up can carry into the exponent.

	.globl	__muldf3, __divdf3, __adddf3, __subdf3
	.globl	__eqdf2, __nedf2, __gtdf2, __gedf2, __ltdf2, __ledf2
	.globl	__floatsidf, __floatunsidf, __floatdidf, __fixdfsi, __fixdfdi

	.equ	LARGEST, 0x7FD0		| The largest exponent less 1, in place

	.text

| Adds the product of two words to %d7:%d6. The second is best if it has few bits set.
	.macro	add_product first, second
	move.w	\first, %d4
	mulu.w	\second, %d4
	add.l	%d4, %d6
	addx.w	%d5, %d7
	.endm

| Goes on to the next 16 bits
	.macro	next_word
	move.w	%d7, %d6
	swap	%d6
	clr.w	%d7
	.endm

| double __muldf3(double a, double b)
|
| a is the words a3 to a0, with its top bit at bit 4 of a3. b is b3 to b0, with its top bit at bit 15 of b3.
| The products are added up in columns, lowest first. The three lowest, a0 b0, a0 b1 and a1 b0, are left
| out. They can add at most 2 to the word below the result, which matters only if that is about halfway, and
| they are added then.
__muldf3:
	movem.l	%d2-%d7, -(%sp)
	movem.l	28(%sp), %d0-%d3
	move.l	%d0, %d4
	swap	%d4
	move.l	%d2, %d5
	swap	%d5
	move.w	%d4, %d6
	eor.w	%d5, %d6
	move.w	#0x7FF0, %d7
	and.w	%d7, %d4
	jeq	multiply_any
	cmp.w	%d7, %d4
	jeq	multiply_any
	and.w	%d7, %d5
	jeq	multiply_any
	cmp.w	%d7, %d5
	jeq	multiply_any
	add.w	%d5, %d4
	add.w	%d6, %d6		| The sign goes in bit 0 of the exponent
	moveq	#0, %d5
	addx.w	%d5, %d4
	move.w	%d4, -(%sp)
	swap	%d0
	and.w	#0x000F, %d0
	or.w	#0x0010, %d0
	swap	%d0
	ror.l	#5, %d2			| Left 11 places
	swap	%d2
	and.w	#0xF800, %d2
	bset	#31, %d2
	ror.l	#5, %d3
	swap	%d3
	move.w	%d3, %d6
	and.w	#0x07FF, %d6
	or.w	%d6, %d2
	and.w	#0xF800, %d3

	moveq	#0, %d7
	moveq	#0, %d5
	move.w	%d0, %d6
	mulu.w	%d3, %d6		| a2 b0
	add_product %d1, %d2		| a0 b2
	swap	%d1
	swap	%d3
	add_product %d1, %d3		| a1 b1
	swap	%d1
	move.w	%d6, %a0
	next_word
	add_product %d0, %d3		| a2 b1
	swap	%d2
	add_product %d1, %d2		| a0 b3
	swap	%d2
	swap	%d1
	add_product %d1, %d2		| a1 b2
	swap	%d0
	swap	%d3
	add_product %d0, %d3		| a3 b0
	move.w	%d6, %a1		| The word below the result
	next_word
	swap	%d3
	add_product %d3, %d0		| a3 b1
	swap	%d2
	add_product %d1, %d2		| a1 b3
	swap	%d2
	swap	%d0
	add_product %d0, %d2		| a2 b2
	move.w	%d6, %d1
	next_word
	swap	%d0
	add_product %d2, %d0		| a3 b2
	swap	%d0
	swap	%d2
	add_product %d0, %d2		| a2 b3
	swap	%d1
	move.w	%d6, %d1
	swap	%d1
	next_word
	swap	%d0
	move.w	%d2, %d4
	mulu.w	%d0, %d4		| a3 b3
	add.l	%d4, %d6

	| The result is %d6:%d1, with its top bit at bit 20 or 19 of D6
	move.w	(%sp)+, %d4
	move.w	%a1, %d0		| Its top bit is half of the lowest bit of the result
	btst	#20, %d6
	jne	1f
	add.w	%d0, %d0
	addx.l	%d1, %d1
	addx.l	%d6, %d6
	sub.w	#0x10, %d4
1:
	sub.w	#0x3FF0, %d4
	jcs	multiply_any
	cmp.w	#LARGEST + 1, %d4
	jhi	multiply_any
	cmp.w	#0x7FFC, %d0
	jcs	multiply_end
	cmp.w	#0x8000, %d0
	jls	multiply_halfway
multiply_up:
	addq.l	#1, %d1
	jcc	multiply_end
	addq.l	#1, %d6
multiply_end:
	btst	#0, %d4
	jeq	4f
	add.w	#0x7FFF, %d4		| Moves the sign to bit 15
4:
	swap	%d4
	clr.w	%d4
	add.l	%d6, %d4
	move.l	%d4, %d0
	movem.l	(%sp)+, %d2-%d7
	rts

| D3 has b0 in its top half and b1 in the other. a1 is at 32(%sp), and a0 at 34(%sp).
multiply_halfway:
	cmp.w	%a1, %d0
	sne	%d2			| Whether the result was moved left
	move.w	34(%sp), %d5
	mulu.w	%d3, %d5		| a0 b1
	swap	%d3
	move.w	34(%sp), %d7
	mulu.w	%d3, %d7		| a0 b0
	move.w	32(%sp), %d0
	mulu.w	%d3, %d0		| a1 b0
	move.w	%d7, %d3
	clr.w	%d7
	swap	%d7
	add.l	%d7, %d5
	add.l	%d0, %d5
	moveq	#0, %d0
	addx.w	%d0, %d0
	or.w	%d5, %d3		| Not 0 if there is anything in the lowest 32 bits
	move.w	%d0, %d5
	swap	%d5
	move.w	%a1, %d0		| The two words below the result, as they were
	swap	%d0
	move.w	%a0, %d0
	add.l	%d0, %d5
	tst.b	%d2
	jeq	1f
	add.l	%d5, %d5
1:
	cmp.l	#0x80000000, %d5
	jcs	multiply_end
	jhi	multiply_up
	tst.w	%d3
	jne	multiply_up
	btst	#0, %d1
	jne	multiply_up
	jra	multiply_end

multiply_any:
	movem.l	(%sp)+, %d2-%d7
	jra	__muldf3_any

| Divides %d0:%d1, which is less than the divisor %d2:%d3, with 16 bits more to come, by the divisor.
| That gives the next 16 bits of the quotient, in D4, and leaves the remainder. The divisor's four words
| are b3 to b0, and its top bit is set. D7 has b3 and A1 has b1.
|
| b3 alone gives a digit that is right or up to 2 too much. b2 finds almost all of that, and it is at most 1
| too much for the rest.
	.macro	divide_digit n, result
	divu.w	%d7, %d0
	jvs	digit_full\n
	move.w	%d0, %d4
	swap	%d1
	move.w	%d1, %d0
	clr.w	%d1
	move.w	%d2, %d5
	mulu.w	%d4, %d5
	sub.l	%d5, %d0
	jcc	digit_right\n
digit_less\n:
	subq.w	#1, %d4
	add.l	%d2, %d0
	jcc	digit_less\n
digit_right\n:
	move.w	%d4, %d5
	mulu.w	%d3, %d5
	move.w	%a1, %d6
	mulu.w	%d4, %d6
	swap	%d5
	add.w	%d6, %d5
	jcc	3f
	add.l	#0x10000, %d6
3:
	clr.w	%d6
	swap	%d6
	swap	%d5
	sub.l	%d5, %d1
	subx.l	%d6, %d0
	jcc	4f
	subq.w	#1, %d4
	add.l	%d3, %d1
	addx.l	%d2, %d0
4:
digit_end\n:
	move.w	%d4, \result
	.endm

| b3 goes 65536 times into what it divides, so the digit is at most 65535
	.macro	full_digit n
digit_full\n:
	move.w	#0xFFFF, %d4
	add.w	%d7, %d0		| The remainder
	scs	%d6
	swap	%d0
	swap	%d1
	move.w	%d1, %d0
	clr.w	%d1
	move.w	%d2, %d5
	mulu.w	%d4, %d5
	sub.l	%d5, %d0
	jcs	1f
	tst.b	%d6
	jeq	digit_right\n
	jsr	digit_rest		| More than 32 bits remain, so the digit is right
	jra	digit_end\n
1:
	tst.b	%d6
	jne	digit_right\n
	jra	digit_less\n
	.endm

| double __divdf3(double a, double b)
|
| The quotient has 54 or 55 bits. The lowest one or two, and whether there is a remainder, decide the
| rounding.
__divdf3:
	movem.l	%d2-%d7, -(%sp)
	lea	-10(%sp), %sp		| The four words of the quotient, and the exponent
	movem.l	38(%sp), %d0-%d3
	move.l	%d0, %d4
	swap	%d4
	move.l	%d2, %d5
	swap	%d5
	move.w	%d4, %d6
	eor.w	%d5, %d6
	move.w	#0x7FF0, %d7
	and.w	%d7, %d4
	jeq	divide_any
	cmp.w	%d7, %d4
	jeq	divide_any
	and.w	%d7, %d5
	jeq	divide_any
	cmp.w	%d7, %d5
	jeq	divide_any
	sub.w	%d5, %d4
	add.w	#0x3FD0, %d4
	add.w	%d6, %d6		| The sign goes in bit 0 of the exponent
	moveq	#0, %d5
	addx.w	%d5, %d4
	move.w	%d4, 8(%sp)
	ror.l	#5, %d2			| Left 11 places
	swap	%d2
	and.w	#0xF800, %d2
	bset	#31, %d2
	ror.l	#5, %d3
	swap	%d3
	move.w	%d3, %d6
	and.w	#0x07FF, %d6
	or.w	%d6, %d2
	and.w	#0xF800, %d3
	move.l	%d3, %d6
	swap	%d6
	move.w	%d6, %a1
	move.l	%d2, %d7
	swap	%d7
	and.l	#0x000FFFFF, %d0
	bset	#20, %d0
	add.l	%d1, %d1
	addx.l	%d0, %d0
	divide_digit 0, (%sp)
	divide_digit 1, 2(%sp)
	divide_digit 2, 4(%sp)
	divide_digit 3, 6(%sp)
	or.l	%d1, %d0		| Not 0 if there is a remainder
	movem.l	(%sp), %d2-%d3
	move.w	8(%sp), %d4
	btst	#22, %d2
	jeq	2f
	add.w	#0x10, %d4
	lsr.l	#1, %d2
	roxr.l	#1, %d3
	jcc	2f
	moveq	#1, %d0
2:
	cmp.w	#LARGEST + 1, %d4
	jhi	divide_any
	lsr.l	#1, %d2
	roxr.l	#1, %d3
	jcc	4f
	tst.l	%d0
	jne	3f
	btst	#0, %d3
	jeq	4f
3:
	addq.l	#1, %d3
	jcc	4f
	addq.l	#1, %d2
4:
	btst	#0, %d4
	jeq	5f
	add.w	#0x7FFF, %d4		| Moves the sign to bit 15
5:
	swap	%d4
	clr.w	%d4
	add.l	%d2, %d4
	move.l	%d4, %d0
	move.l	%d3, %d1
	lea	10(%sp), %sp
	movem.l	(%sp)+, %d2-%d7
	rts

	full_digit 0
	full_digit 1
	full_digit 2
	full_digit 3

| Takes b1 and b0 times the digit from what remains
digit_rest:
	move.w	%d4, %d5
	mulu.w	%d3, %d5
	move.w	%a1, %d6
	mulu.w	%d4, %d6
	swap	%d5
	add.w	%d6, %d5
	jcc	1f
	add.l	#0x10000, %d6
1:
	clr.w	%d6
	swap	%d6
	swap	%d5
	sub.l	%d5, %d1
	subx.l	%d6, %d0
	rts

divide_any:
	lea	10(%sp), %sp
	movem.l	(%sp)+, %d2-%d7
	jra	__divdf3_any

| double __ieee754_sqrt(double x)
|
| x, moved left so that its top bit is bit 63 or 62, is x1:x0. The root of x1 gives 16 bits of the root, and
| dividing what remains by twice that gives 16 more. S is those 32. Dividing again gives F, the 32 bits below
| S, which can be 2 too small or 4 too large. If F is too near to halfway to say which way to round, it is
| left to fdlibm's.
	.globl	__ieee754_sqrt
__ieee754_sqrt:
	movem.l	%d2-%d7, -(%sp)
	movem.l	28(%sp), %d0-%d1
	move.l	%d0, %d7
	swap	%d7
	sub.w	#0x10, %d7
	cmp.w	#0x7FE0, %d7
	jcc	root_any		| Negative, infinity, NaN, 0 or very small
	ror.l	#5, %d0			| Left 11 places
	swap	%d0
	and.w	#0xF800, %d0
	bset	#31, %d0
	ror.l	#5, %d1
	swap	%d1
	move.w	%d1, %d2
	and.w	#0x07FF, %d2
	or.w	%d2, %d0
	and.w	#0xF800, %d1
	btst	#4, %d7
	jne	1f
	lsr.l	#1, %d0
	roxr.l	#1, %d1
1:
	| Newton's method, (x1 / r + r) / 2, from a table of roots that are right to 8 bits. It is never too small.
	move.l	%d0, %d3
	swap	%d3
	lsr.w	#8, %d3
	add.w	%d3, %d3
	lea	roots - 128(%pc), %a0
	move.w	(%a0, %d3.w), %d2
	move.l	%d0, %d3
	divu.w	%d2, %d3
	jvs	root_any
	add.w	%d2, %d3
	roxr.w	#1, %d3
	move.w	%d3, %d4
	mulu.w	%d4, %d4
	sub.l	%d4, %d0
	jcc	3f
2:
	subq.w	#1, %d3
	moveq	#0, %d4
	move.w	%d3, %d4
	add.l	%d4, %d0
	add.l	%d4, %d0
	addq.l	#1, %d0
	jmi	2b
3:
	| D3 has the root of x1, and D0 has what remains, of up to 17 bits. Half of that and the next word is
	| divided, so that it fits.
	move.l	%d1, %d2
	swap	%d2
	lsr.l	#1, %d0
	roxr.w	#1, %d2
	swap	%d0
	move.w	%d2, %d0
	divu.w	%d3, %d0
	jvs	root_any
	roxr.w	#1, %d1			| X still has the bit that came out of D2
	move.w	%d0, %d4
	move.w	%d1, %d0
	swap	%d3
	move.w	%d4, %d3		| S
	move.w	%d4, %d5
	mulu.w	%d5, %d5
	lsr.l	#1, %d5
	sub.l	%d5, %d0		| Half of x - S * S
	jcc	5f
4:
	subq.l	#1, %d3
	add.l	%d3, %d0
	jcc	4b
	jra	6f
5:
	jne	6f
	moveq	#0, %d6
	jra	root_end		| S is the root, or so near that it rounds to it
6:
	move.l	%d3, %d5
	swap	%d5
	divu.w	%d5, %d0
	jvs	root_any
	move.w	%d0, %d6
	clr.w	%d0
	move.w	%d3, %d4
	mulu.w	%d6, %d4
	sub.l	%d4, %d0
	jcc	8f
7:
	subq.w	#1, %d6
	add.l	%d3, %d0
	jcc	7b
8:
	divu.w	%d5, %d0
	jvs	root_any
	swap	%d6
	move.w	%d0, %d6		| F
	sub.w	#0x0400 - 8, %d0
	and.w	#0x07FF, %d0
	cmp.w	#16, %d0
	jcs	root_any
	add.l	#0x0400, %d6
	jcc	root_end
	addq.l	#1, %d3
root_end:
	ror.l	#8, %d3			| S:F right 11 places
	ror.l	#3, %d3
	move.l	%d3, %d0
	and.l	#0x001FFFFF, %d0
	move.l	%d3, %d1
	eor.l	%d0, %d1
	lsr.l	#8, %d6
	lsr.l	#3, %d6
	or.l	%d6, %d1
	add.w	#0x3FE0, %d7
	lsr.w	#1, %d7
	and.w	#0x7FF0, %d7
	swap	%d7
	clr.w	%d7
	add.l	%d7, %d0
	movem.l	(%sp)+, %d2-%d7
	rts

root_any:
	movem.l	(%sp)+, %d2-%d7
	jra	__ieee754_sqrt_any

| 256 times the roots of 64.5 * 256 to 255.5 * 256
roots:
	.word	32896, 33150, 33402, 33652, 33900, 34147, 34392, 34635, 34876, 35116, 35354, 35590
	.word	35825, 36059, 36291, 36521, 36750, 36978, 37204, 37429, 37652, 37874, 38095, 38315
	.word	38533, 38750, 38966, 39181, 39394, 39606, 39818, 40028, 40237, 40445, 40652, 40857
	.word	41062, 41266, 41469, 41671, 41871, 42071, 42270, 42468, 42665, 42861, 43057, 43251
	.word	43445, 43637, 43829, 44020, 44210, 44400, 44588, 44776, 44963, 45149, 45334, 45519
	.word	45703, 45886, 46069, 46250, 46431, 46612, 46791, 46970, 47149, 47326, 47503, 47679
	.word	47855, 48030, 48204, 48378, 48551, 48723, 48895, 49067, 49237, 49407, 49577, 49746
	.word	49914, 50082, 50249, 50416, 50582, 50747, 50912, 51077, 51241, 51404, 51567, 51730
	.word	51892, 52053, 52214, 52374, 52534, 52694, 52853, 53011, 53169, 53327, 53484, 53640
	.word	53797, 53952, 54108, 54262, 54417, 54571, 54724, 54877, 55030, 55182, 55334, 55485
	.word	55636, 55787, 55937, 56087, 56236, 56385, 56534, 56682, 56830, 56977, 57124, 57271
	.word	57417, 57563, 57709, 57854, 57999, 58143, 58287, 58431, 58574, 58717, 58860, 59002
	.word	59144, 59286, 59427, 59568, 59709, 59849, 59989, 60129, 60268, 60407, 60546, 60684
	.word	60822, 60960, 61098, 61235, 61372, 61508, 61644, 61780, 61916, 62051, 62186, 62321
	.word	62456, 62590, 62724, 62857, 62991, 63124, 63256, 63389, 63521, 63653, 63785, 63916
	.word	64047, 64178, 64309, 64439, 64569, 64699, 64828, 64957, 65086, 65215, 65344, 65472

| double __subdf3(double a, double b), double __adddf3(double a, double b)
__subdf3:
	bchg	#7, 12(%sp)
__adddf3:
	movem.l	%d2-%d7, -(%sp)
	movem.l	28(%sp), %d0-%d3
	move.l	%d0, %d6
	move.l	%d2, %d7
	bclr	#31, %d0
	bclr	#31, %d2
	cmp.l	%d2, %d0
	jhi	2f
	jcs	1f
	cmp.l	%d3, %d1
	jcc	2f
1:
	exg	%d0, %d2
	exg	%d1, %d3
	exg	%d6, %d7
2:
	| %d0:%d1 is now the larger. A0 has its sign, and A1 is negative if the signs differ.
	move.l	%d6, %a0
	eor.l	%d6, %d7
	move.l	%d7, %a1
	move.l	%d0, %d4
	swap	%d4
	and.w	#0x7FF0, %d4
	cmp.w	#0x7FF0, %d4
	jeq	add_any
	move.l	%d2, %d5
	swap	%d5
	and.w	#0x7FF0, %d5
	jeq	add_nothing
	sub.w	%d4, %d5
	neg.w	%d5
	lsr.w	#4, %d5
	sub.w	#0x10, %d4
	and.l	#0x000FFFFF, %d0
	bset	#20, %d0
	and.l	#0x000FFFFF, %d2
	bset	#20, %d2

	| Shifts %d2:%d3 right by the difference of the exponents, D5. What comes out goes into D6, and
	| if anything comes out of that, its lowest bit is set.
	moveq	#0, %d6
	cmp.w	#16, %d5
	jcs	5f
	cmp.w	#55, %d5
	jcc	add_done
	cmp.w	#32, %d5
	jcs	3f
	move.l	%d3, %d6
	move.l	%d2, %d3
	moveq	#0, %d2
	sub.w	#32, %d5
	cmp.w	#16, %d5
	jcs	5f
3:
	move.w	%d6, %d7
	move.w	%d3, %d6
	swap	%d6
	tst.w	%d7
	jeq	4f
	bset	#0, %d6
4:
	move.w	%d2, %d3
	swap	%d3
	clr.w	%d2
	swap	%d2
	sub.w	#16, %d5
5:
	tst.w	%d5
	jeq	7f
	ror.l	%d5, %d2
	ror.l	%d5, %d3
	moveq	#-1, %d7
	lsr.l	%d5, %d7
	not.l	%d7			| The bits that have come round to the top
	tst.l	%d6
	jeq	6f
	ror.l	%d5, %d6
	move.l	%d6, %d5
	and.l	%d7, %d5
	jeq	6f
	eor.l	%d5, %d6
	bset	#0, %d6
6:
	move.l	%d3, %d5
	and.l	%d7, %d5
	eor.l	%d5, %d3
	or.l	%d5, %d6
	move.l	%d2, %d5
	and.l	%d7, %d5
	eor.l	%d5, %d2
	or.l	%d5, %d3
7:
	move.l	%a1, %d7
	jmi	subtract
	add.l	%d3, %d1
	addx.l	%d2, %d0
	btst	#21, %d0
	jeq	add_round
	add.w	#0x10, %d4
	lsr.l	#1, %d0
	roxr.l	#1, %d1
	roxr.l	#1, %d6
	jcc	add_round
	bset	#0, %d6

add_round:
	cmp.w	#LARGEST, %d4
	jhi	add_any
	add.l	%d6, %d6
	jcc	add_done
	jne	1f
	btst	#0, %d1
	jeq	add_done
1:
	addq.l	#1, %d1
	jcc	add_done
	addq.l	#1, %d0
add_done:
	swap	%d4
	clr.w	%d4
	add.l	%d4, %d0
	move.l	%a0, %d7
	jpl	1f
	bset	#31, %d0
1:
	movem.l	(%sp)+, %d2-%d7
	rts

subtract:
	neg.l	%d6
	subx.l	%d3, %d1
	subx.l	%d2, %d0
	btst	#20, %d0
	jne	add_round
	tst.l	%d0
	jne	2f
	move.l	%d1, %d7
	or.l	%d6, %d7
	jne	3f
	movem.l	(%sp)+, %d2-%d7		| 0, and %d0:%d1 is that
	rts
3:
	swap	%d0
	swap	%d1
	move.w	%d1, %d0
	swap	%d6
	move.w	%d6, %d1
	clr.w	%d6
	sub.w	#0x100, %d4
2:
	cmp.l	#0x10, %d0
	jcs	3b
	jra	2f
1:
	lsl.l	#8, %d0
	rol.l	#8, %d1
	move.b	%d1, %d0
	rol.l	#8, %d6
	move.b	%d6, %d1
	clr.b	%d6
	sub.w	#0x80, %d4
2:
	cmp.l	#0x1000, %d0
	jcs	1b
	btst	#20, %d0
	jne	add_round
3:
	add.l	%d6, %d6
	addx.l	%d1, %d1
	addx.l	%d0, %d0
	sub.w	#0x10, %d4
	btst	#20, %d0
	jeq	3b
	jra	add_round

| The smaller number has the smallest exponent. If it is 0, and the other is not, that is the result.
add_nothing:
	or.l	%d3, %d2
	jne	add_any
	tst.w	%d4
	jeq	add_any
	move.l	%a0, %d7
	jpl	1f
	bset	#31, %d0
1:
	movem.l	(%sp)+, %d2-%d7
	rts

add_any:
	movem.l	(%sp)+, %d2-%d7
	jra	__adddf3_any

| int __gtdf2(double a, double b), and so on. They return -1, 0 or 1 for less, equal or greater, and if
| either is NaN, whichever of 1 and -1 makes that comparison false. This does every case.
__gtdf2:
__gedf2:
	move.w	#-1, %a0
	jra	compare
__eqdf2:
__nedf2:
__ltdf2:
__ledf2:
	move.w	#1, %a0
compare:
	move.l	4(%sp), %d0
	move.l	%d0, %a1
	add.l	%d0, %d0
	cmp.l	#0xFFE00000, %d0
	jcc	compare_large_a
1:
	move.l	12(%sp), %d1
	move.l	%d1, %d0
	add.l	%d0, %d0
	cmp.l	#0xFFE00000, %d0
	jcc	compare_large_b
2:
	move.l	%a1, %d0
	eor.l	%d1, %d0
	jmi	compare_signs
	jeq	compare_low
	moveq	#1, %d0
	cmp.l	%a1, %d1
	jlt	3f
	moveq	#-1, %d0
3:
	tst.l	%d1			| If they are negative, it is the other way round
	jpl	4f
	neg.l	%d0
4:
	rts
compare_low:
	move.l	8(%sp), %d0
	sub.l	16(%sp), %d0
	jeq	4b
	jcs	5f
	moveq	#1, %d0
	jra	3b
5:
	moveq	#-1, %d0
	jra	3b
compare_signs:
	move.l	%a1, %d0		| 0 and -0 are equal
	or.l	%d1, %d0
	add.l	%d0, %d0
	or.l	8(%sp), %d0
	or.l	16(%sp), %d0
	jeq	4b
	moveq	#1, %d0
	tst.l	%d1
	jmi	4b
	moveq	#-1, %d0
	rts
compare_large_a:
	jne	compare_nan
	tst.l	8(%sp)
	jeq	1b
compare_nan:
	move.l	%a0, %d0
	rts
compare_large_b:
	jne	compare_nan
	tst.l	16(%sp)
	jeq	2b
	jra	compare_nan

| double __floatsidf(int), double __floatunsidf(unsigned int)
__floatunsidf:
	move.l	4(%sp), %d0
	jeq	float_zero
	move.l	%d2, -(%sp)
	jra	float_positive
__floatsidf:
	move.l	4(%sp), %d0
	jeq	float_zero
	move.l	%d2, -(%sp)
	tst.l	%d0
	jpl	float_positive
	neg.l	%d0
	move.w	#0x8000 + (1022 + 31) * 16, %d2
	jra	float_long
float_positive:
	move.w	#(1022 + 31) * 16, %d2
| The number is in D0, and not 0. D2 has its sign, and what the exponent is if bit 31 is set.
float_long:
	cmp.l	#0x10000, %d0
	jcc	1f
	swap	%d0
	sub.w	#0x100, %d2
1:
	cmp.l	#0x1000000, %d0
	jcc	2f
	lsl.l	#8, %d0
	sub.w	#0x80, %d2
2:
	tst.l	%d0
	jmi	4f
3:
	sub.w	#0x10, %d2
	add.l	%d0, %d0
	jpl	3b
4:
	swap	%d2
	clr.w	%d2
	move.w	%d0, %d1		| %d0:%d1 = D0, 11 places right
	swap	%d1
	clr.w	%d1
	lsl.l	#5, %d1
	lsr.l	#8, %d0
	lsr.l	#3, %d0
	add.l	%d2, %d0
	move.l	(%sp)+, %d2
	rts
float_zero:
	moveq	#0, %d1
	rts

| double __floatdidf(long long)
__floatdidf:
	move.l	8(%sp), %d0
	move.l	%d2, -(%sp)
	move.l	8(%sp), %d1
	jne	1f
	tst.l	%d0
	jne	float_positive
	move.l	(%sp)+, %d2
	rts
1:
	move.w	#(1022 + 63) * 16, %d2
	tst.l	%d1
	jpl	2f
	move.w	#0x8000 + (1022 + 63) * 16, %d2
	neg.l	%d0
	negx.l	%d1
	jne	2f
	sub.w	#0x200, %d2		| It fits in a long
	jra	float_long
2:
	exg	%d0, %d1
	tst.l	%d0
	jmi	4f
3:
	sub.w	#0x10, %d2
	add.l	%d1, %d1
	addx.l	%d0, %d0
	jpl	3b
4:
	swap	%d2
	clr.w	%d2
	move.l	%d3, -(%sp)
	move.w	%d1, %d3
	and.w	#0x07FF, %d3		| The 11 bits that will not fit
	lsr.l	#8, %d1			| %d0:%d1 11 places right
	lsr.l	#3, %d1
	ror.l	#8, %d0
	ror.l	#3, %d0
	add.l	%d0, %d2
	and.l	#0xFFE00000, %d0
	sub.l	%d0, %d2
	or.l	%d0, %d1
	cmp.w	#0x0400, %d3
	jcs	6f
	jhi	5f
	btst	#0, %d1
	jeq	6f
5:
	addq.l	#1, %d1
	jcc	6f
	addq.l	#1, %d2
6:
	move.l	%d2, %d0
	move.l	(%sp)+, %d3
	move.l	(%sp)+, %d2
	rts

| int __fixdfsi(double), long long __fixdfdi(double). They drop the fraction. A number that is too big
| gives the largest there is of its sign.
__fixdfsi:
	move.l	4(%sp), %d1
	move.l	%d2, -(%sp)
	move.l	%d1, %d0
	swap	%d0
	and.w	#0x7FF0, %d0
	lsr.w	#4, %d0
	move.w	#1023 + 31, %d2
	sub.w	%d0, %d2
	jle	fix_big
	moveq	#0, %d0
	cmp.w	#31, %d2
	jhi	2f
	ror.l	#5, %d1			| Left 11 places
	swap	%d1
	and.w	#0xF800, %d1
	bset	#31, %d1
	move.w	12(%sp), %d0
	lsr.w	#5, %d0
	or.w	%d1, %d0
	move.w	%d0, %d1
	btst	#4, %d2
	jeq	1f
	clr.w	%d1
	swap	%d1
	bclr	#4, %d2
1:
	lsr.l	%d2, %d1
	move.l	%d1, %d0
	tst.b	8(%sp)
	jpl	2f
	neg.l	%d0
2:
	move.l	(%sp)+, %d2
	rts
fix_big:
	move.l	(%sp)+, %d2
	move.l	#0x7FFFFFFF, %d0
	tst.l	%d1
	jpl	3f
	not.l	%d0
3:
	rts

__fixdfdi:
	move.w	4(%sp), %d0
	and.w	#0x7FF0, %d0
	cmp.w	#(1023 + 31) * 16, %d0
	jcc	1f
	move.l	8(%sp), -(%sp)
	move.l	8(%sp), -(%sp)
	jsr	__fixdfsi
	addq.l	#8, %sp
	move.l	%d0, %d1
	smi	%d0
	ext.w	%d0
	ext.l	%d0
	rts
1:
	movem.l	%d2-%d3, -(%sp)
	lsr.w	#4, %d0
	move.w	#1023 + 63, %d2
	sub.w	%d0, %d2
	jle	3f
	move.l	12(%sp), %d0
	move.l	16(%sp), %d1
	ror.l	#5, %d0			| %d0:%d1 left 11 places
	swap	%d0
	and.w	#0xF800, %d0
	bset	#31, %d0
	ror.l	#5, %d1
	swap	%d1
	move.w	%d1, %d3
	and.w	#0x07FF, %d3
	or.w	%d3, %d0
	and.w	#0xF800, %d1
	ror.l	%d2, %d0		| and right 1 to 32
	lsr.l	%d2, %d1
	moveq	#-1, %d3
	lsr.l	%d2, %d3
	move.l	%d0, %d2
	and.l	%d3, %d0
	eor.l	%d0, %d2
	or.l	%d2, %d1
	tst.b	12(%sp)
	jpl	2f
	neg.l	%d1
	negx.l	%d0
2:
	movem.l	(%sp)+, %d2-%d3
	rts
3:
	move.l	12(%sp), %d0
	moveq	#0, %d1
	add.l	%d0, %d0
	cmp.l	#0xFFE00000, %d0
	jcs	4f
	jne	5f
	tst.l	16(%sp)
	jne	5f
4:
	moveq	#-1, %d1
	move.l	#0x7FFFFFFF, %d0
	tst.b	12(%sp)
	jpl	2b
	not.l	%d0
	not.l	%d1
	jra	2b
5:
	moveq	#0, %d0			| NaN
	jra	2b
