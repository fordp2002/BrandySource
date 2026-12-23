| test_rom.s - a small ROM to test the 68000 plug-in with, before there is a CoPro ROM
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
|
| Copyright 2026 Simon Ellwood
|
| This file is part of BrandySource's 68000 co-processor, a plugin for Beebium.
|
| This program is free software: you can redistribute it and/or modify it under the terms of the GNU General
| Public License as published by the Free Software Foundation, either version 3 of the License, or (at your
| option) any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
| without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
| General Public License for more details. You should have received a copy of the GNU General Public License
| along with this program. If not, see <https://www.gnu.org/licenses/>.
|
| It prints a line. If the BBC's first answer is &55 this is test.cpp, not a BBC: it then sends each
| byte that comes through register 2 back with 1 added, while its interrupts store what comes through
| the others. Otherwise it reads the keyboard and prints what is typed, with 1 added to letters. A BBC
| first sends its language, which this stores but does not run.

	.set	TUBE, 0xFFFE0000
	.set	STATUS1, 0
	.set	DATA1, 1
	.set	STATUS2, 2
	.set	DATA2, 3
	.set	STATUS3, 4
	.set	DATA3, 5
	.set	STATUS4, 6
	.set	DATA4, 7

	.set	NMI_NEXT, 0x900		| Where the next byte from register 3 goes
	.set	IRQ_NEXT, 0x904		| And from 1 and 4, each after the register's number
	.set	NMI_BYTES, 0x10000
	.set	IRQ_BYTES, 0x20000

	.text
	.long	0x8000
	.long	start

start:
	move.l	#irq, 0x68		| Level 2. This is the first write to the RAM at 0
	move.l	#nmi, 0x74		| Level 5
	move.l	#both, 0x7C		| Level 7
	move.l	#NMI_BYTES, NMI_NEXT
	move.l	#IRQ_BYTES, IRQ_NEXT
	lea	TUBE, %a5
	move.b	%d0, DATA3(%a5)		| Otherwise the empty register asks for an NMI
	lea	text, %a0
print:
	move.b	(%a0)+, %d0
	bsr	oswrch
	tst.b	%d0
	bne	print
	bsr	listen
	cmp.b	#0x55, %d0
	bne	keyboard
	move.w	#0x2000, %sr
echo:
	bsr	receive
	addq.b	#1, %d0
	bsr	send
	bra	echo

keyboard:
	moveq	#0, %d0			| OSRDCH: gives the carry, then the character
	bsr	send
	bsr	listen
	bsr	listen
	cmp.b	#'A', %d0
	blo	1f
	addq.b	#1, %d0
1:
	bsr	oswrch
	bra	keyboard

oswrch:
	btst	#6, STATUS1(%a5)
	beq	oswrch
	move.b	%d0, DATA1(%a5)
	rts

send:
	btst	#6, STATUS2(%a5)
	beq	send
	move.b	%d0, DATA2(%a5)
	rts

receive:
	tst.b	STATUS2(%a5)
	bpl	receive
	move.b	DATA2(%a5), %d0
	rts

| As receive, for when a BBC may also announce a transfer. Its interrupts are off then.
listen:
	tst.b	STATUS4(%a5)
	bmi	transfer
	tst.b	STATUS2(%a5)
	bpl	listen
	move.b	DATA2(%a5), %d0
	rts

| The type, and unless it is 5 the caller, the address, high byte first, and a byte to say go
transfer:
	bsr	receive4
	move.b	%d0, %d2
	bsr	receive4
	cmp.b	#5, %d2
	beq	listen
	moveq	#3, %d3
1:
	lsl.l	#8, %d1
	bsr	receive4
	move.b	%d0, %d1
	dbra	%d3, 1b
	move.l	%d1, %a0
	tst.b	DATA3(%a5)		| Empty it
	tst.b	DATA3(%a5)
	bsr	receive4
	cmp.b	#7, %d2			| 256 bytes, about 10 microseconds apart
	bne	listen
	move.w	#255, %d3
2:
	tst.b	STATUS3(%a5)
	bpl	2b
	move.b	DATA3(%a5), (%a0)+
	dbra	%d3, 2b
	bra	listen

receive4:
	tst.b	STATUS4(%a5)
	bpl	receive4
	move.b	DATA4(%a5), %d0
	rts

irq:
	movem.l	%d0/%a0, -(%sp)
	move.l	IRQ_NEXT, %a0
	tst.b	STATUS4(%a5)
	bpl	1f
	move.b	#4, (%a0)+
	move.b	DATA4(%a5), (%a0)+
	bra	2f
1:
	move.b	#1, (%a0)+
	move.b	DATA1(%a5), (%a0)+
2:
	move.l	%a0, IRQ_NEXT
	movem.l	(%sp)+, %d0/%a0
	rte

| Level 7 cannot be masked, so it can interrupt the routine for an NMI before that has read its byte.
| Then the byte is left to that routine, which goes on with the mask at 7: the same request does not
| interrupt that.
both:
	btst	#0, (%sp)		| Mask 5 or 7, not 0 or 2
	beq	nmi
	or.w	#0x0700, (%sp)
	rte

nmi:
	move.l	%a0, -(%sp)
	move.l	NMI_NEXT, %a0
	move.b	DATA3(%a5), (%a0)+
	move.l	%a0, NMI_NEXT
	move.l	(%sp)+, %a0
	rte

text:
	.asciz	"\n\r68000 plug-in test\n\n\r"
