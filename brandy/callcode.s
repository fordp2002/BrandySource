; callcode.s - enters machine code for CALL and USR
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
; Licence: GPL-3.0

r0	RN	0
r1	RN	1
r2	RN	2
r4	RN	4
r11	RN	11
r12	RN	12
sp	RN	13
lr	RN	14
pc	RN	15

	EXPORT	|enter_code|

	AREA	|C$$code|, CODE, READONLY

; int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result)
;
; Calls the code with R0 to R11 as given, and V clear. Sets *result to its R0, and returns 1 if
; it came back with V set, otherwise 0. The code may change any register but R13.
|enter_code|
	STMFD	sp!, {r2, r4-r11, lr}
	MOV	r12, r1
	LDMIA	r0, {r0-r11}
	CMP	r0, r0	; Clears V
	MOV	lr, pc	; The address after the next instruction, and the flags
	MOV	pc, r12
	MOV	r1, #0
	MOVVS	r1, #1
	LDMFD	sp!, {r2, r4-r11, lr}
	STR	r0, [r2]
	MOV	r0, r1
	MOVS	pc, lr

	END
