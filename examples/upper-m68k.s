| upper-m68k.s - for CALL: changes a string to capitals, as in CALL code%,a$
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
| Licence: GPL-3.0
|
| A3 has the address of the parameter list. Its first word is the address of the string's information
| block: the string's address, then its length in a byte.

	move.l	(%a3), %a0
	move.l	(%a0), %a1		| The string
	moveq	#0, %d1
	move.b	4(%a0), %d1		| Its length
	bra	next
again:
	move.b	(%a1)+, %d0
	cmp.b	#'a', %d0
	blo	next
	cmp.b	#'z', %d0
	bhi	next
	and.b	#0xDF, -1(%a1)
next:
	dbra	%d1, again
	tst.l	%d0			| Clears V: there is no error
	rts
