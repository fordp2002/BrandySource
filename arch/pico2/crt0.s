@ crt0.s - the start of a program for the CoPro ROM, on the Raspberry Pi Pico 2
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0
@
@ The ROM enters a program at its file's execution address, as a C function with a pointer to the ROM's
@ calls. The first five words are the header the ROM checks (program_header in mosapi.h).

	.syntax	unified
	.thumb

	.set	MEMORY_LIMIT, 8		@ Offset of memory_limit in mos_api

	.global	entry

	.section .start, "ax"
	.thumb_func
entry:
	b.w	start
	.word	0x72506F43		@ "CoPr"
	.word	3			@ The version of the ROM's interface needed
	.word	40			@ For an ARM
	.word	3			@ with only Thumb code

	.thumb_func
start:
	ldr	r1, [r0, #MEMORY_LIMIT]
	mov	sp, r1
	ldr	r2, =bss_start
	ldr	r1, =bss_end
	movs	r3, #0
1:
	cmp	r2, r1
	beq	2f
	str	r3, [r2], #4
	b	1b
2:
	bl	copro_main		@ Never returns
	.ltorg
