| trap.s - tests the operating system calls by TRAP #12, on the 68000
|
| Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
| Licence: GPL-3.0
|
| A program in machine code only, without the C library or the table of calls. docs/SPEC-PROGRAM-INTERFACE.md,
| section 9, says what each call should do. At the end it runs itself again with another command line.

	.set	WriteC, 0x00
	.set	WriteS, 0x01
	.set	Write0, 0x02
	.set	NewLine, 0x03
	.set	ReadC, 0x04
	.set	CLI, 0x05
	.set	Byte, 0x06
	.set	Word, 0x07
	.set	File, 0x08
	.set	Args, 0x09
	.set	BGet, 0x0A
	.set	BPut, 0x0B
	.set	GBPB, 0x0C
	.set	Find, 0x0D
	.set	ReadLine, 0x0E
	.set	GetEnv, 0x10
	.set	Exit, 0x11
	.set	ReadEscapeState, 0x2C
	.set	SynchroniseCodeAreas, 0x6E
	.set	WriteI, 0x100
	.set	X, 0x20000

| Which registers a call may change, and the flags it should give
	.set	D0, 1
	.set	D1, 2
	.set	D2, 4
	.set	D3, 8
	.set	D4, 16
	.set	D5, 32
	.set	C, 1
	.set	V, 2

	.globl	entry

| Makes a call, and checks the flags and every register that should not change
	.macro	swi name, number, changed=0, flags=0
	move.l	#\number, %a0
	bsr	call
	.word	\changed, \flags
	.asciz	"\name"
	.even
	.endm

| Checks a value in a register or in memory
	.macro	expect name, size, place, value
	cmp.\size	#\value, \place
	beq	expected\@
	bsr	failed
	.asciz	"\name"
	.even
expected\@:
	.endm

	.section .start, "ax"
entry:
	bra.w	start
	.long	0x72506F43		| "CoPr"
	.long	3			| The version of the ROM's interface needed
	.long	4			| For the 68000 family
	.long	0			| with its standard calling convention

start:
	move.l	#GetEnv, %a0
	trap	#12
	move.l	%d1, %sp
	move.l	%d0, %a1
	cmp.b	#' ', 4(%a1)		| After "TRAP"
	beq	second_time

	movem.l	pattern, %d0-%d7/%a0-%a6
	swi	"GetEnv", GetEnv, D0+D1
	cmp.l	#0x400000, %d1		| Of 4 MB. A 68020 has enough addresses to need none of it for the Tube
	bne	1f
	move.l	#0x3E0000, %d1
1:
	expect	"memory limit", l, %d1, 0x3E0000

| Together these print ABCDEFGHI
	move.l	#'A', %d0
	swi	"WriteC", WriteC
	swi	"WriteI", WriteI+'B'
	move.l	#WriteS, %a0
	trap	#12
	.asciz	"C"
	trap	#12			| A0 is still WriteS
	.asciz	"DE"
	.even
	move.l	#text, %d0
	swi	"Write0", Write0, D0
	expect	"Write0's end", l, %d0, text_end
	move.l	#'I', %d0
	swi	"WriteC with X", X+WriteC
	swi	"NewLine", NewLine

	swi	"unknown", 0x999, D0, V
	move.l	%d0, %a1
	expect	"its number", w, (%a1), 0x1E6
	expect	"its message", l, 2(%a1), 0x4E6F2073	| "No s"
	swi	"unknown with X", X+0x7F, D0, V
	move.l	#nosuch, %d0
	swi	"CLI error", CLI, D0, V
	move.l	%d0, %a1
	expect	"its number", w, (%a1), 254
	expect	"its message", l, 2(%a1), 0x42616420	| "Bad "
	move.l	#flush, %d0
	swi	"CLI", CLI
	moveq	#0, %d0
	move.l	#block, %d1
	swi	"Word 0", Word, D0, V

	move.l	#130, %d0
	moveq	#1, %d1
	moveq	#1, %d2
	swi	"Byte 130", Byte, D1+D2
	expect	"Byte 130's X", l, %d1, 0
	expect	"Byte 130's Y", l, %d2, 0
	moveq	#0, %d0
	moveq	#1, %d1
	swi	"Byte 0", Byte, D1
	move.b	#0xFF, block + 4
	moveq	#1, %d0
	move.l	#block, %d1
	swi	"Word 1", Word
	expect	"clock's top byte", b, block + 4, 0

	moveq	#'x', %d2
	bsr	insert
	swi	"ReadC", ReadC, D0
	expect	"its character", l, %d0, 'x'
	moveq	#'H', %d2
	bsr	insert
	moveq	#'i', %d2
	bsr	insert
	moveq	#13, %d2
	bsr	insert
	move.l	#block, %d0
	moveq	#20, %d1
	moveq	#' ', %d2
	moveq	#126, %d3
	swi	"ReadLine", ReadLine, D1
	expect	"its length", l, %d1, 2
	expect	"its line", w, block, 0x4869	| "Hi"
	expect	"its end", b, block + 2, 13

	swi	"no Escape", ReadEscapeState
	moveq	#125, %d0
	swi	"Byte 125", Byte, D1
	swi	"Escape", ReadEscapeState, 0, C
	swi	"ReadC with Escape", ReadC, D0, C
	moveq	#126, %d0
	swi	"Byte 126", Byte, D1
	swi	"Escape gone", ReadEscapeState

	moveq	#0, %d0
	move.l	#name, %d1
	move.l	#0x1234, %d2
	move.l	#0x5678, %d3
	move.l	#data, %d4
	move.l	#data + 5, %d5
	swi	"save", File, D0+D2+D3+D4+D5
	moveq	#5, %d0
	swi	"details", File, D0+D2+D3+D4+D5
	expect	"a file", l, %d0, 1
	expect	"load address", l, %d2, 0x1234
	expect	"execution address", l, %d3, 0x5678
	expect	"length", l, %d4, 5
	move.l	#255, %d0
	move.l	#nosuch, %d1
	swi	"load missing", File, D0, V
	move.l	%d0, %a1
	expect	"its number", w, (%a1), 214

	move.l	#0x40, %d0
	swi	"open missing", Find, D0
	expect	"no handle", l, %d0, 0
	move.l	#0xC0, %d0
	move.l	#name, %d1
	swi	"open", Find, D0
	move.l	%d0, %d1		| The handle, from here on
	moveq	#'Z', %d0
	swi	"BPut", BPut
	moveq	#0, %d0
	swi	"Args 0", Args, D2
	expect	"position", l, %d2, 1
	moveq	#0, %d2
	moveq	#1, %d0
	swi	"Args 1", Args, D2
	swi	"BGet", BGet, D0
	expect	"its byte", l, %d0, 'Z'
	moveq	#4, %d0
	move.l	#block, %d2
	moveq	#9, %d3
	swi	"GBPB", GBPB, D2+D3+D4, C
	expect	"its address", l, %d2, block + 4
	expect	"not read", l, %d3, 5
	expect	"its data", l, block, 0x62636465	| "bcde"
	swi	"BGet at the end", BGet, D0, C
	swi	"BGet past the end", BGet, D0, V
	moveq	#0, %d0
	swi	"close", Find
	swi	"BGet when closed", BGet, D0, V
	moveq	#0, %d0
	moveq	#0, %d1
	swi	"Args 0 of 0", Args, D0+D2
	expect	"ADFS", l, %d0, 8
	moveq	#6, %d0
	move.l	#name, %d1
	swi	"delete", File, D0+D2+D3+D4+D5

	move.w	#0x702A, block		| MOVEQ #42, D0
	move.w	#0x4E75, block + 2	| RTS
	moveq	#1, %d0
	move.l	#block, %d1
	move.l	%d1, %d2
	swi	"new code", SynchroniseCodeAreas
	jsr	block
	expect	"its result", l, %d0, 42
	moveq	#0, %d0
	swi	"new code anywhere", SynchroniseCodeAreas

	move.l	#WriteS, %a0
	trap	#12
	.asciz	"\n\rBAD "
	.even
	moveq	#'0', %d0
	add.b	bad, %d0
	move.l	#WriteC, %a0
	trap	#12
	move.l	#NewLine, %a0
	trap	#12
	move.l	#again, %d0
	move.l	#CLI, %a0
	trap	#12
	bra	end			| Not reached

second_time:
	move.l	#WriteS, %a0
	trap	#12
	.asciz	"AGAIN"
	.even
end:
	move.l	#Exit, %a0
	trap	#12
	move.l	#WriteS, %a0
	trap	#12
	.asciz	"NOT ENDED"
	.even
	bra	end

| Puts the character in D2 in the keyboard buffer
insert:
	move.l	#138, %d0
	moveq	#0, %d1
	swi	"insert", Byte, D1+D2
	rts

| The macro swi has its parameters after its call to this
call:
	movem.l	%d0-%d7/%a0-%a6, before
	move.l	%sp, stack
	trap	#12
	movem.l	%d0-%d7/%a0-%a6, after	| This and the next two leave the flags alone
	scs	carry
	svs	overflow
	cmp.l	stack, %sp
	bne	stack_wrong
	move.l	(%sp), %a2
	move.w	(%a2)+, %d3		| What may change
	lea	before, %a3
	lea	after, %a4
	moveq	#14, %d2
1:
	lsr.w	#1, %d3
	bcs	2f
	cmpm.l	(%a3)+, (%a4)+
	beq	3f
	lea	2(%a2), %a1
	bsr	report
	lea	registers, %a1
	bsr	report
	bra	4f
2:
	addq.l	#4, %a3
	addq.l	#4, %a4
3:
	dbra	%d2, 1b
4:
	moveq	#C, %d0
	and.b	carry, %d0
	moveq	#V, %d1
	and.b	overflow, %d1
	or.b	%d1, %d0
	cmp.w	(%a2)+, %d0
	beq	5f
	move.l	%a2, %a1
	bsr	report
	lea	flags, %a1
	bsr	report
5:
	move.l	%a2, %a1
	bsr	after_string
	move.l	%a1, (%sp)
	movem.l	after, %d0-%d7/%a0-%a6
	rts

stack_wrong:
	move.l	stack, %sp
	bsr	failed
	.asciz	"stack"
	.even
	bra	end

| The macro expect has its name after its call to this, which keeps every register
failed:
	movem.l	%d0-%d7/%a0-%a6, kept
	move.l	(%sp), %a1
	bsr	report
	move.l	(%sp), %a1
	bsr	after_string
	move.l	%a1, (%sp)
	movem.l	kept, %d0-%d7/%a0-%a6
	rts

| Prints the string at A1 on a line, and counts a failure
report:
	addq.b	#1, bad
	move.l	%a1, %d0
	move.l	#Write0, %a0
	trap	#12
	move.l	#NewLine, %a0
	trap	#12
	rts

| Moves A1 to the instruction after the string there
after_string:
	tst.b	(%a1)+
	bne	after_string
	move.l	%a1, %d0
	addq.l	#1, %d0
	and.w	#0xFFFE, %d0
	move.l	%d0, %a1
	rts

	.data
	.even
pattern:
	.long	0xD0D0D0D0, 0xD1D1D1D1, 0xD2D2D2D2, 0xD3D3D3D3, 0xD4D4D4D4, 0xD5D5D5D5, 0xD6D6D6D6, 0xD7D7D7D7
	.long	0xA0A0A0A0, 0xA1A1A1A1, 0xA2A2A2A2, 0xA3A3A3A3, 0xA4A4A4A4, 0xA5A5A5A5, 0xA6A6A6A6
before:
	.space	15 * 4
after:
	.space	15 * 4
kept:
	.space	15 * 4
stack:
	.long	0
block:
	.space	256
bad:
	.byte	0
carry:
	.byte	0
overflow:
	.byte	0
text:
	.asciz	"FGH"
text_end:
data:
	.ascii	"abcde"
name:
	.asciz	"TRAPFILE\r"
nosuch:
	.asciz	"NOSUCH\r"
flush:
	.asciz	"FX 21\r"
again:
	.asciz	"TRAP END\r"
registers:
	.asciz	"  registers"
flags:
	.asciz	"  flags"
	.even
