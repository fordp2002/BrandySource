| callcode.s - enters machine code for CALL and USR
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0

	.globl	enter_code

	.text
| int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result)
|
| Calls the code with D0 to D7 and A2 to A5 as given, and V clear. Sets *result to its D0, and returns 1
| if it came back with V set, otherwise 0. The code may change any register but A7.
enter_code:
	movem.l	%d2-%d7/%a2-%a6, -(%sp)
	move.l	48(%sp), %a6
	move.l	52(%sp), %a0
	cmp.l	%a0, %a0		| Clears V, and nothing below changes it
	movem.l	(%a6), %d0-%d7/%a2-%a5
	jsr	(%a0)
	svs	%d1
	move.l	56(%sp), %a0
	move.l	%d0, (%a0)
	moveq	#1, %d0
	and.b	%d1, %d0
	movem.l	(%sp)+, %d2-%d7/%a2-%a6
	rts
