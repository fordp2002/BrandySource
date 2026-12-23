; upper-arm2.s - for CALL: changes a string to capitals, as in CALL code%,a$
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
; Licence: GPL-3.0
;
; R9 has the address of the parameter list. Its first word is the address of the string's information
; block: the string's address, then its length in a byte. The block can be at any address, so its
; bytes are read one by one.

r0	RN	0
r1	RN	1
r2	RN	2
r3	RN	3
r9	RN	9
lr	RN	14
pc	RN	15

	AREA	|C$$code|, CODE, READONLY

	LDR	r0, [r9]
	LDRB	r1, [r0]
	LDRB	r2, [r0, #1]
	ORR	r1, r1, r2, LSL #8
	LDRB	r2, [r0, #2]
	ORR	r1, r1, r2, LSL #16
	LDRB	r2, [r0, #3]
	ORR	r1, r1, r2, LSL #24	; The string
	LDRB	r3, [r0, #4]	; Its length
again
	SUBS	r3, r3, #1
	MOVMIS	pc, lr	; Returns with the caller's flags, so V is clear: there is no error
	LDRB	r2, [r1], #1
	CMP	r2, #97	; "a"
	BCC	again
	CMP	r2, #122	; "z"
	BICLS	r2, r2, #32
	STRB	r2, [r1, #-1]
	B	again

	END
