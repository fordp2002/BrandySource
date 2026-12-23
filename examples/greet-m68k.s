| greet-m68k.s - a whole program in assembler, which the C library's start-up code calls as main()
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
| Licence: GPL-3.0

	.globl	main
main:
	move.l	#message, %d0
	move.w	#2, %a0			| OS_Write0
	trap	#12
	moveq	#0, %d0
	rts

message:
	.asciz	"Hello from the 68000\n\r"
	.even
