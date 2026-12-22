| crt0.s - the start of a program for the CoPro ROM, on a 68020 or 68030 with a floating point unit
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0
|
| As arch/m68k/crt0.s, but it also checks that there is a 68881 or 68882. Until it has, it uses only the
| instructions of the plain 68000.

	.set	MEMORY_LIMIT, 8		| Offsets in mos_api
	.set	EXIT, 20
	.set	OSWRCH, 24
	.set	CPU, 84
	.set	FEATURES, 88
	.set	FEATURE_FPU, 1
	.set	ROUND_TO_DOUBLE, 0x80	| So that arithmetic gives the same as on the other co-processors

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
	move.l	CPU(%a2), %d0
	cmp.l	#68020, %d0
	blo	unsuitable
	cmp.l	#68040, %d0		| Its own floating point unit does not have FSIN and others
	bhs	unsuitable
	moveq	#FEATURE_FPU, %d0
	and.l	FEATURES(%a2), %d0
	beq	unsuitable
	lea	bss_start, %a0
	lea	bss_end, %a1
1:
	cmp.l	%a0, %a1
	beq	2f
	clr.l	(%a0)+
	bra	1b
2:
	fmove.l	#ROUND_TO_DOUBLE, %fpcr
	sub.l	%a6, %a6		| No caller's stack frame
	move.l	%a1, -(%sp)		| The program's end
	move.l	%a2, -(%sp)
	jsr	copro_main		| Never returns

unsuitable:
	lea	message, %a3
	move.l	OSWRCH(%a2), %a4
1:
	moveq	#0, %d0
	move.b	(%a3)+, %d0
	beq	2f
	move.l	%d0, -(%sp)
	jsr	(%a4)
	addq.l	#4, %sp
	bra	1b
2:
	move.l	EXIT(%a2), %a0
	jmp	(%a0)

message:
	.ascii	"Needs a 68020 or 68030 with a 68882\n\r\0"	| Or a 68881
	.even
