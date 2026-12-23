; greet-arm2.s - a whole program in assembler, which the C library's start-up code calls as main()
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
; Licence: GPL-3.0

r0	RN	0
r4	RN	4
r5	RN	5
sp	RN	13
lr	RN	14
pc	RN	15

OSWRCH	EQU	24	; Offset of oswrch in mos_api, in include/mosapi.h

	IMPORT	|mos|
	EXPORT	|main|

	AREA	|C$$code|, CODE, READONLY

|main|
	STMFD	sp!, {r4, r5, lr}
	LDR	r5, =|mos|
	LDR	r5, [r5]	; The table of calls
	ADR	r4, message
next
	LDRB	r0, [r4], #1
	CMP	r0, #0
	LDMEQFD	sp!, {r4, r5, pc}^	; Returns 0
	MOV	lr, pc
	LDR	pc, [r5, #OSWRCH]
	B	next

message
	DCB	"Hello from the ARM2", 10, 13, 0
	ALIGN
	LTORG
	END
