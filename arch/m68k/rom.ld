/*
 * rom.ld - where the parts of the 68000's CoPro ROM go
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

OUTPUT_FORMAT("elf32-m68k")
ENTRY(start)

SECTIONS
{
	.text 0xFFFF0000 :
	{
		KEEP(*(.start))
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(4);
	}
	data_image = .;

	/* The exception vectors are below this, and the stack above, down from &8000 */
	.data 0x400 : AT(data_image)
	{
		data_start = .;
		*(.data .data.*)
		. = ALIGN(4);
		data_end = .;
	}
	.bss :
	{
		bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(4);
		bss_end = .;
	}
	ASSERT(bss_end < 0x7000, "No room for the ROM's stack")
}
