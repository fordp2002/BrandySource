| crt0.s - the start of a program for the CoPro ROM, on the 68000
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0
|
| The ROM enters a program at its file's execution address, as a C function with a pointer to the ROM's
| calls. The first five long words are the header the ROM checks (program_header in mosapi.h).

	.set	MEMORY_LIMIT, 8		| Offset of memory_limit in mos_api

	.globl	entry

	.section .start, "ax"
entry:
	bra.w	start
	.long	0x72506F43		| "CoPr"
	.long	3			| The version of the ROM's interface needed
	.long	4			| For the 68000 family
	.long	0			| with its standard calling convention

start:
	move.l	4(%sp), %a2
	move.l	MEMORY_LIMIT(%a2), %sp
	lea	bss_start, %a0
	lea	bss_end, %a1
1:
	cmp.l	%a0, %a1
	beq	2f
	clr.l	(%a0)+
	bra	1b
2:
	sub.l	%a6, %a6		| No caller's stack frame
	move.l	%a1, -(%sp)		| The program's end
	move.l	%a2, -(%sp)
	jsr	copro_main		| Never returns
