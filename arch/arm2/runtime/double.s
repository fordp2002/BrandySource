; double.s - the usual cases of arithmetic with doubles, for speed
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
; Licence: GPL-3.0
;
; What is not usual (0, infinity, NaN, and numbers too small to have all their bits, whether given or as
; the result) goes on to GCC's routines, in third_party/libgcc, whose names then end in _any. Everything
; rounds to the nearest, and to even if halfway, and returns with the caller's flags.
;
; A double has its sign in bit 31 of the first word, the exponent in bits 30 to 20, and the rest is the
; fraction. The second word is the lower one. The top bit of the fraction, which is not in the number,
; would be bit 20.

r0	RN	0
r1	RN	1
r2	RN	2
r3	RN	3
r4	RN	4
r5	RN	5
r6	RN	6
r7	RN	7
r8	RN	8
r9	RN	9
r10	RN	10
r11	RN	11
ip	RN	12
sp	RN	13
lr	RN	14
pc	RN	15

	IMPORT	|__adddf3_any|
	IMPORT	|__muldf3_any|
	IMPORT	|__divdf3_any|
	IMPORT	|__ieee754_sqrt_any|

	EXPORT	|__adddf3|
	EXPORT	|__subdf3|
	EXPORT	|__muldf3|
	EXPORT	|__divdf3|
	EXPORT	|__ieee754_sqrt|
	EXPORT	|__gtdf2|
	EXPORT	|__gedf2|
	EXPORT	|__ltdf2|
	EXPORT	|__ledf2|
	EXPORT	|__eqdf2|
	EXPORT	|__nedf2|
	EXPORT	|__cmpdf2|

	AREA	|C$$code|, CODE, READONLY

; double __adddf3(double a, double b), double __subdf3(double a, double b)
;
; The sign and exponent of the larger number stay where they are, and the smaller number's fraction, with
; its top bit, is moved right by the difference of the exponents and added to or taken from the larger. If
; that carries into or borrows from the exponent, the fraction has to move by a place.
;
; R4 has the larger exponent, in place, and ip what is below the lowest bit of the result.

; Moves the fraction of $sh:$sl right by R5, which has the difference of the exponents in place. Up to 32
; places leaves the rest of $sh to be moved by R5. More goes to $far.
	MACRO
	align_smaller	$sh, $sl, $far
	BIC	$sh, $sh, ip, LSL #1
	ORR	$sh, $sh, #0x00100000
	MOV	r5, r5, LSR #20
	RSBS	lr, r5, #32
	BMI	$far
	MOV	ip, $sl, LSL lr
	MOV	$sl, $sl, LSR r5
	ORR	$sl, $sl, $sh, LSL lr
	MEND

; The same for 33 places or more, which leaves nothing in $sh. More than 54 changes nothing.
	MACRO
	align_far	$sh, $sl, $nothing
	SUB	r5, r5, #32
	CMP	r5, #54 - 32
	BHI	$nothing
	ADD	lr, lr, #32
	MOV	ip, $sh, LSL lr
	ORR	ip, ip, $sl, LSR r5
	MOVS	$sl, $sl, LSL lr
	ORRNE	ip, ip, #1
	MOV	$sl, $sh, LSR r5
	MEND

|__subdf3|
	EOR	r2, r2, #0x80000000
|__adddf3|
	STMFD	sp!, {r4, r5, lr}
	MOV	ip, #0x7F000000
	ORR	ip, ip, #0x00F00000
	ANDS	r4, ip, r0
	ANDNES	r5, ip, r2
	BEQ	add_any
	TEQ	r0, r2
	BMI	subtract
	SUBS	r5, r4, r5
	BCC	add_b_larger
	CMP	r4, #0x7F000000
	BCS	add_any
	align_smaller	r2, r3, add_a_far
	ADDS	r1, r1, r3
	ADC	r0, r0, r2, LSR r5
add_carry
	EOR	lr, r0, r4
	TST	lr, #0x00300000
	BNE	add_carried
add_round
	MOVS	ip, ip, LSL #1
	LDMCCFD	sp!, {r4, r5, pc}^
	BEQ	add_halfway
	ADDS	r1, r1, #1
	ADC	r0, r0, #0
	LDMFD	sp!, {r4, r5, pc}^

add_b_larger
	SUB	r4, r4, r5
	CMP	r4, #0x7F000000
	BCS	add_any
	RSB	r5, r5, #0
	align_smaller	r0, r1, add_b_far
	ADDS	r1, r3, r1
	ADC	r0, r2, r0, LSR r5
	EOR	lr, r0, r4
	TST	lr, #0x00300000
	BEQ	add_round

; The exponent has gone up by 1, which is right, and the fraction has to move right by a place. It has gone
; up by 2 if the exponents were the same and the fractions carried, so R0 is not split as it stands.
add_carried
	SUB	lr, r0, r4
	BIC	lr, lr, #0x80000000
	SUB	lr, lr, #0x00100000
	MOVS	r1, r1, LSR #1
	ORR	r1, r1, r0, LSL #31
	SUB	r0, r0, lr
	ADD	r0, r0, lr, LSR #1
	LDMCCFD	sp!, {r4, r5, pc}^
	TEQ	ip, #0
	MOVNE	ip, #1
	ANDEQ	ip, r1, #1
	ADDS	r1, r1, ip
	ADC	r0, r0, #0
	LDMFD	sp!, {r4, r5, pc}^

add_halfway
	AND	ip, r1, #1
	ADDS	r1, r1, ip
	ADC	r0, r0, #0
return_a
	LDMFD	sp!, {r4, r5, pc}^

return_b
	MOV	r0, r2
	MOV	r1, r3
	LDMFD	sp!, {r4, r5, pc}^

add_a_far
	align_far	r2, r3, return_a
	ADDS	r1, r1, r3
	ADC	r0, r0, #0
	B	add_carry

add_b_far
	align_far	r0, r1, return_b
	ADDS	r1, r3, r1
	ADC	r0, r2, #0
	B	add_carry

add_any
	LDMFD	sp!, {r4, r5, lr}
	B	|__adddf3_any|

; The signs differ. An exponent of less than 64 might become too small, so it is not done here.
subtract
	SUBS	r5, r4, r5
	BCC	subtract_b_larger
	SUB	lr, r4, #0x04000000
	CMP	lr, #0x7F000000 - 0x04000000
	BCS	add_any
	align_smaller	r2, r3, subtract_a_far
	RSBS	ip, ip, #0
	SBCS	r1, r1, r3
	SBC	r0, r0, r2, LSR r5
subtract_borrow
	EOR	lr, r0, r4
	TST	lr, #0x00300000
	BNE	subtract_borrowed
	MOVS	ip, ip, LSL #1
	LDMCCFD	sp!, {r4, r5, pc}^
	BEQ	add_halfway
	ADDS	r1, r1, #1
	ADC	r0, r0, #0
	LDMFD	sp!, {r4, r5, pc}^

subtract_b_larger
	SUB	r4, r4, r5
	SUB	lr, r4, #0x04000000
	CMP	lr, #0x7F000000 - 0x04000000
	BCS	add_any
	RSB	r5, r5, #0
	align_smaller	r0, r1, subtract_b_far
	RSBS	ip, ip, #0
	SBCS	r1, r3, r1
	SBC	r0, r2, r0, LSR r5
	EOR	lr, r0, r4
	TST	lr, #0x00300000
	BEQ	add_round

; The exponent has gone down by 1, which is right if the fraction only has to move left by a place. It has
; gone down by 2 if the exponents were the same and b was the larger.
subtract_borrowed
	TST	lr, #0x00100000
	BEQ	subtract_negative
	TST	r0, #0x00080000
	MOV	lr, r0, LSL #12
	BEQ	subtract_most
	ADDS	ip, ip, ip
	ADCS	r1, r1, r1
	ADC	r0, r0, lr, LSR #12
	SUB	r0, r0, #0x00100000
	B	add_round

subtract_a_far
	align_far	r2, r3, return_a
	RSBS	ip, ip, #0
	SBCS	r1, r1, r3
	SBC	r0, r0, #0
	B	subtract_borrow

subtract_b_far
	align_far	r0, r1, return_b
	RSBS	ip, ip, #0
	SBCS	r1, r3, r1
	SBC	r0, r2, #0
	B	subtract_borrow

; Several of the top bits have gone. That is only possible if the exponents were the same or 1 apart, so
; there is at most one bit in ip, and the result is exact.
subtract_most
	AND	r5, r0, #0x80000000
	SUB	r4, r4, #0x00100000
	MOV	r0, lr, LSR #12
	ADDS	ip, ip, ip
	ADCS	r1, r1, r1
	ADC	r0, r0, r0
	B	normalise

subtract_negative
	AND	r5, r0, #0x80000000
	EOR	r0, r0, r5
	EOR	r5, r5, #0x80000000
	SUB	r0, r0, r4
	ADD	r0, r0, #0x00100000
	RSBS	r1, r1, #0
	RSC	r0, r0, #0

; Moves r0:r1 left until its top bit is bit 20 of R0. R5 has the sign.
normalise
	TEQ	r0, #0
	BNE	%F02
	TEQ	r1, #0
	LDMEQFD	sp!, {r4, r5, pc}^
	MOV	r0, r1, LSR #11
	MOV	r1, r1, LSL #21
	SUB	r4, r4, #21 :SHL: 20
	B	normalise
01
	MOV	r0, r0, LSL #8
	ORR	r0, r0, r1, LSR #24
	MOV	r1, r1, LSL #8
	SUB	r4, r4, #8 :SHL: 20
02
	CMP	r0, #0x00002000
	BCC	%B01
	CMP	r0, #0x00020000
	MOVCC	r0, r0, LSL #4
	ORRCC	r0, r0, r1, LSR #28
	MOVCC	r1, r1, LSL #4
	SUBCC	r4, r4, #4 :SHL: 20
	TST	r0, #0x00100000
	BNE	%F04
03
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	SUB	r4, r4, #1 :SHL: 20
	TST	r0, #0x00100000
	BEQ	%B03
04
	SUB	r4, r4, #0x00100000
	ADD	r0, r0, r4
	ORR	r0, r0, r5
	LDMFD	sp!, {r4, r5, pc}^

; double __muldf3(double a, double b)
;
; Each number is split into four parts of 14 bits, a3 to a0 and b3 to b0. The products of parts then have
; 28 bits, and the seven columns of the result can be added up without any carries:
;
;	c0 = a0 b0
;	c1 = a0 b1 + a1 b0
;	c2 = a0 b2 + a1 b1 + a2 b0
;	c3 = a0 b3 + a1 b2 + a2 b1 + a3 b0
;	c4 = a1 b3 + a2 b2 + a3 b1
;	c5 = a2 b3 + a3 b2
;	c6 = a3 b3
;
; Karatsuba's method, a0 b1 + a1 b0 = (a0 + a1) (b0 + b1) - a0 b0 - a1 b1, used for the halves of the numbers
; and for the parts of each half, makes that 9 multiplications rather than 16.
|__muldf3|
	STMFD	sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	MOV	ip, #0x7F000000
	ORR	ip, ip, #0x00F00000
	ANDS	r4, ip, r0
	ANDNES	r5, ip, r2
	TEQNE	r4, ip
	TEQNE	r5, ip
	BEQ	multiply_any
	SUB	r4, r4, #0x40000000	; The exponent, less 1 for the top bit that will be added to it
	ADD	r4, r4, r5
	CMP	r4, #0x7F000000		; Also finds those below 0
	BCS	multiply_any
	TEQ	r0, r2
	ORRMI	r4, r4, #0x80000000

	MOV	ip, #0x4000
	SUB	ip, ip, #1
	AND	r5, ip, r1		; a0
	AND	r6, ip, r1, LSR #14	; a1
	AND	r7, ip, r0, LSL #4
	ORR	r7, r7, r1, LSR #28	; a2
	AND	r8, ip, r0, LSR #10
	BIC	r8, r8, #0x3C00
	ORR	r8, r8, #0x0400		; a3
	AND	r9, ip, r3		; b0
	AND	r10, ip, r3, LSR #14	; b1
	AND	r11, ip, r2, LSL #4
	ORR	r11, r11, r3, LSR #28	; b2
	AND	lr, ip, r2, LSR #10
	BIC	lr, lr, #0x3C00
	ORR	lr, lr, #0x0400		; b3

	MUL	r0, r5, r9		; c0
	MUL	r1, r6, r10		; a1 b1
	ADD	r2, r5, r6
	ADD	r3, r9, r10
	MUL	ip, r2, r3
	SUB	ip, ip, r0
	SUB	ip, ip, r1		; c1
	MUL	r2, r7, r11		; a2 b2
	MUL	r3, r8, lr		; c6
	ADD	r5, r5, r7		; a0 + a2
	ADD	r9, r9, r11
	ADD	r6, r6, r8		; a1 + a3
	ADD	r10, r10, lr
	ADD	r7, r7, r8		; a2 + a3
	ADD	r11, r11, lr
	MUL	r8, r7, r11
	SUB	r8, r8, r2
	SUB	r8, r8, r3		; c5
	MUL	r7, r5, r9		; (a0 + a2) (b0 + b2)
	MUL	r11, r6, r10		; (a1 + a3) (b1 + b3)
	ADD	r5, r5, r6
	ADD	r9, r9, r10
	MUL	r6, r5, r9
	SUB	r6, r6, r7
	SUB	r6, r6, r11
	SUB	r6, r6, ip
	SUB	r6, r6, r8		; c3
	SUB	r1, r1, r2
	ADD	r7, r7, r1
	SUB	r7, r7, r0		; c2
	SUB	r11, r11, r1
	SUB	r11, r11, r3		; c4

	; The result, without its lowest 42 bits, goes in r2:r1. Its top bit is bit 63 or 62.
	ADD	ip, ip, r0, LSR #14
	ADD	r7, r7, ip, LSR #14
	ADD	r6, r6, r7, LSR #14
	MOV	r2, r3, LSL #10
	ADDS	r1, r6, r11, LSL #14
	ADC	r2, r2, r11, LSR #18
	ADDS	r1, r1, r8, LSL #28
	ADCS	r2, r2, r8, LSR #4
	BMI	multiply_top
	ADDS	r1, r1, #0x0200		; Half of the lowest bit
	ADC	r2, r2, #0
	MOVS	r3, r1, LSL #22
	BEQ	multiply_halfway
multiply_end
	ADD	r0, r4, r2, LSR #10
	MOV	r1, r1, LSR #10
	ORR	r1, r1, r2, LSL #22
	LDMFD	sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}^

; It has another bit
multiply_top
	ADDS	r1, r1, #0x0400
	ADCS	r2, r2, #0
	ADDCS	r4, r4, #0x00200000
	MOVS	r3, r1, LSL #21
	BEQ	multiply_top_halfway
multiply_top_end
	ADD	r4, r4, #0x00100000
	ADD	r0, r4, r2, LSR #11
	MOV	r1, r1, LSR #11
	ORR	r1, r1, r2, LSL #21
	LDMFD	sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}^

; It was halfway only if the bits that were left out are all 0
multiply_halfway
	ORR	r3, r0, ip
	ORR	r3, r3, r7
	MOVS	r3, r3, LSL #18
	BICEQ	r1, r1, #0x0400
	B	multiply_end

multiply_top_halfway
	ORR	r3, r0, ip
	ORR	r3, r3, r7
	MOVS	r3, r3, LSL #18
	BICEQ	r1, r1, #0x0800
	B	multiply_top_end

multiply_any
	LDMFD	sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	B	|__muldf3_any|

; double __divdf3(double a, double b)
;
; r0:r1 has what remains of a, and r2:r3 has b. Each step moves the remainder left by a place, and if b goes
; into it, takes b from it and gives a bit of 1 to the quotient. The quotient's register starts with a bit
; that comes out of its top when it has all its bits.
	MACRO
	divide_step	$quotient
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	SUBS	ip, r1, r3
	SBCS	lr, r0, r2
	MOVCS	r1, ip
	MOVCS	r0, lr
	ADCS	$quotient, $quotient, $quotient
	MEND

; The same if the lower word of b is 0, as it is for any whole number of up to 21 bits
	MACRO
	divide_short_step	$quotient
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	CMP	r0, r2
	SUBCS	r0, r0, r2
	ADCS	$quotient, $quotient, $quotient
	MEND

|__divdf3|
	STMFD	sp!, {r4, r5, r6, lr}
	MOV	ip, #0x7F000000
	ORR	ip, ip, #0x00F00000
	ANDS	r4, ip, r0
	ANDNES	r5, ip, r2
	TEQNE	r4, ip
	TEQNE	r5, ip
	ORRNES	lr, r3, r2, LSL #12	; It divides by powers of 2 quickly
	BEQ	divide_any
	SUB	r4, r4, r5
	ADD	r4, r4, #0x3FC00000	; The exponent, less 1 for the top bit that will be added to it, and
	ADD	r4, r4, #0x00100000	; less 1 again as it is if a's fraction is the smaller
	CMP	r4, #0x7F000000		; Also finds those below 0
	BCS	divide_any
	TEQ	r0, r2
	ORRMI	r4, r4, #0x80000000
	BIC	r0, r0, ip, LSL #1
	ORR	r0, r0, #0x00100000
	BIC	r2, r2, ip, LSL #1
	ORR	r2, r2, #0x00100000
	SUBS	ip, r1, r3		; The top bit of the quotient is 1
	SBCS	lr, r0, r2
	ADDCS	r4, r4, #0x00100000
	BCS	%F01
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	SUBS	ip, r1, r3
	SBC	lr, r0, r2
01
	MOV	r1, ip
	MOV	r0, lr
	MOV	r5, #0x1000		; It needs 20 more bits
	ORR	r5, r5, #1
	MOV	r6, #1			; and 32
	TEQ	r3, #0
	BEQ	divide_short
02
	divide_step	r5
	divide_step	r5
	divide_step	r5
	divide_step	r5
	BCC	%B02
03
	divide_step	r6
	divide_step	r6
	divide_step	r6
	divide_step	r6
	BCC	%B03
divide_end
	ADDS	r1, r1, r1		; The next bit decides the rounding, as it is never exactly halfway
	ADC	r0, r0, r0
	SUBS	ip, r1, r3
	SBCS	lr, r0, r2
	ADCS	r1, r6, #0
	ADC	r0, r4, r5
	LDMFD	sp!, {r4, r5, r6, pc}^

divide_short
	divide_short_step	r5
	divide_short_step	r5
	divide_short_step	r5
	divide_short_step	r5
	BCC	divide_short
04
	divide_short_step	r6
	divide_short_step	r6
	divide_short_step	r6
	divide_short_step	r6
	BCC	%B04
	B	divide_end

divide_any
	LDMFD	sp!, {r4, r5, r6, lr}
	B	|__divdf3_any|

; double __ieee754_sqrt(double x)
;
; This finds a bit at a time, as fdlibm's does. r0:r1 has what remains of x, and r2:r3 has twice the root so
; far. ip has the bit to try, and if twice the root with that added goes into the remainder, the root has
; that bit. The remainder moves left by a place each time. 1 is bit 29 of R0, so for the first 30 bits of the
; root, R3 is not needed.
	MACRO
	root_step	$bit
	ADD	lr, r2, ip, LSR #$bit
	CMP	r0, lr
	SUBCS	r0, r0, lr
	ADDCS	r2, lr, ip, LSR #$bit
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	MEND

	MACRO
	root_low_step	$bit
	ADD	lr, r3, ip, LSR #$bit
	SUBS	r5, r1, lr
	SBCS	r6, r0, r2
	MOVCS	r1, r5
	MOVCS	r0, r6
	ADDCS	r3, lr, ip, LSR #$bit
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	MEND

|__ieee754_sqrt|
	MOV	ip, r0, LSR #20
	SUB	ip, ip, #1
	CMP	ip, #0x7E0		; Positive, and neither very small nor very large
	BCS	|__ieee754_sqrt_any|
	STMFD	sp!, {r4, r5, r6, lr}
	ADD	r4, ip, #0x3FC
	ADD	r4, r4, #2
	MOVS	r4, r4, LSR #1		; The exponent, less 1 for the top bit that will be added to it
	MOV	r4, r4, LSL #20
	MOV	r0, r0, LSL #12
	MOV	r0, r0, LSR #3
	ORR	r0, r0, #0x20000000
	ORR	r0, r0, r1, LSR #23
	MOV	r1, r1, LSL #9
	BCC	%F01
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
01
	MOV	r2, #0
	MOV	ip, #0x20000000
02
	root_step	0
	root_step	1
	root_step	2
	root_step	3
	root_step	4
	MOVS	ip, ip, LSR #5
	BNE	%B02

	SUBS	r5, r1, #0x80000000
	SBCS	r6, r0, r2
	MOVCS	r1, r5
	MOVCS	r0, r6
	ADDCS	r2, r2, #1
	ADDS	r1, r1, r1
	ADC	r0, r0, r0
	MOV	r3, #0
	MOV	ip, #0x40000000
03
	root_low_step	0
	root_low_step	1
	root_low_step	2
	root_low_step	3
	MOV	ip, ip, LSR #4
	CMP	ip, #0x40
	BHI	%B03

	; The root has one more bit than it needs, and it is never exactly halfway
	MOVS	r1, r3, LSR #10
	ORR	r1, r1, r2, LSL #22
	ADCS	r1, r1, #0
	ADC	r0, r4, r2, LSR #10
	LDMFD	sp!, {r4, r5, r6, pc}^

; int __gtdf2(double a, double b), and so on. They return -1, 0 or 1 for less, equal or greater, and if
; either is NaN, whichever of 1 and -1 makes that comparison false. This does every case.
	MACRO
	compare	$unordered
	MOV	ip, r0, LSL #1
	CMN	ip, #0x00200000		; Carries if it is infinity or NaN
	MOVCC	ip, r2, LSL #1
	CMNCC	ip, #0x00200000
	BCS	$unordered
	MEND

|__gtdf2|
|__gedf2|
	compare	compare_large_gt
compare_ordered
	TEQ	r0, r2
	BMI	compare_signs
	CMP	r0, r2
	CMPEQ	r1, r3
	MOV	r0, r0, ASR #31
	MVNCC	r0, r0
	ORRNE	r0, r0, #1
	MOVEQ	r0, #0
	MOVS	pc, lr

|__cmpdf2|
|__eqdf2|
|__nedf2|
|__ltdf2|
|__ledf2|
	compare	compare_large_lt
	B	compare_ordered

compare_signs
	ORRS	ip, r1, r0, LSL #1	; 0 and -0 are equal
	ORREQS	ip, r3, r2, LSL #1
	MOV	r0, r0, ASR #31
	ORRNE	r0, r0, #1
	MOVEQ	r0, #0
	MOVS	pc, lr

compare_large_gt
	STMFD	sp!, {r4, lr}
	MVN	r4, #0
	B	compare_large
compare_large_lt
	STMFD	sp!, {r4, lr}
	MOV	r4, #1
compare_large
	MOV	ip, #0xFF000000
	ORR	ip, ip, #0x00E00000	; Infinity, without its sign. NaN is more.
	CMP	r1, #1			; Carries if it is not 0
	MOV	lr, r0, LSL #1
	ADC	lr, lr, #0
	CMP	lr, ip
	BHI	compare_nan
	CMP	r3, #1
	MOV	lr, r2, LSL #1
	ADC	lr, lr, #0
	CMP	lr, ip
	BHI	compare_nan
	LDMFD	sp!, {r4, lr}
	B	compare_ordered
compare_nan
	MOV	r0, r4
	LDMFD	sp!, {r4, pc}^

	END
