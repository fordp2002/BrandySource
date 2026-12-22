| callcode.s - enters machine code for CALL and USR, with a floating point unit
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0

	.globl	enter_code

	.text
| int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result)
|
| As in arch/m68k/callcode.s. The code may also change any of the floating point unit's registers. It is
| entered with them as they are, and rounding to double.
enter_code:
	fmovem.x %fp2-%fp7, -(%sp)
	movem.l	%d2-%d7/%a2-%a6, -(%sp)
	move.l	120(%sp), %a6
	move.l	124(%sp), %a0
	cmp.l	%a0, %a0		| Clears V, and nothing below changes it
	movem.l	(%a6), %d0-%d7/%a2-%a5
	jsr	(%a0)
	svs	%d1
	fmove.l	#0x80, %fpcr		| As crt0.s has it
	move.l	128(%sp), %a0
	move.l	%d0, (%a0)
	moveq	#1, %d0
	and.b	%d1, %d0
	movem.l	(%sp)+, %d2-%d7/%a2-%a6
	fmovem.x (%sp)+, %fp2-%fp7
	rts
