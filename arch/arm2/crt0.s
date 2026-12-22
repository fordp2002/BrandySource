; crt0.s - the start of a program for the CoPro ROM
;
; Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
; Licence: GPL-3.0
;
; The ROM enters a program at its file's execution address, with r0 pointing at the ROM's calls. The
; first five words are the header the ROM checks (program_header in mosapi.h).

r0	RN	0
r1	RN	1
r2	RN	2
r3	RN	3
r11	RN	11
sp	RN	13
lr	RN	14
pc	RN	15

MEMORY_LIMIT	EQU	8	; Offset of memory_limit in mos_api

	IMPORT	|copro_main|
	IMPORT	|Image$$ZI$$Base|
	IMPORT	|Image$$ZI$$Limit|

	AREA	|A$$Start|, CODE, READONLY
	ENTRY

	B	start
	DCD	&72506F43	; "CoPr"
	DCD	3	; The version of the ROM's interface needed
	DCD	40	; For an ARM
	DCD	1	; with the APCS-26 calling convention

start
	LDR	sp, [r0, #MEMORY_LIMIT]
	LDR	r1, =|Image$$ZI$$Base|
	LDR	r2, =|Image$$ZI$$Limit|
	MOV	r3, #0
clear
	CMP	r1, r2
	STRCC	r3, [r1], #4
	BCC	clear
	MOV	r1, r2	; The program's end
	MOV	r11, #0	; No caller's stack frame
	B	|copro_main|	; Never returns

	LTORG
	END
