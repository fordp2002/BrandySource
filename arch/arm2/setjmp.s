; setjmp.s - setjmp and longjmp for 26-bit APCS
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
; Licence: GPL-3.0

r0	RN	0
r1	RN	1
r4	RN	4
r5	RN	5
r6	RN	6
r7	RN	7
r8	RN	8
r9	RN	9
r10	RN	10
r11	RN	11
sp	RN	13
lr	RN	14
pc	RN	15

	EXPORT	|setjmp|
	EXPORT	|longjmp|

	AREA	|C$$code|, CODE, READONLY

|setjmp|
	STMIA	r0, {r4, r5, r6, r7, r8, r9, r10, r11, sp, lr}
	MOV	r0, #0
	MOVS	pc, lr

|longjmp|
	LDMIA	r0, {r4, r5, r6, r7, r8, r9, r10, r11, sp, lr}
	MOVS	r0, r1
	MOVEQ	r0, #1	; setjmp() must not seem to return for the first time
	MOVS	pc, lr

	END
