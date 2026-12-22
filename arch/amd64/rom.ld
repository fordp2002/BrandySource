/*
 * rom.ld - where the parts of the PC's CoPro ROM go
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The ROM is 16 KB and repeats up to the top of the first 4 GB, where the CPU starts. Only the code that
 * leaves the CPU's 16-bit and 32-bit modes runs there. It copies the rest to low memory.
 */

OUTPUT_FORMAT("elf32-x86-64")
ENTRY(reset)

SECTIONS
{
	.boot 0xFFFF0000 :
	{
		KEEP(*(.boot))
		. = ALIGN(16);
		image_start = .;
	}

	/* The page tables are below this, from &1000, and the stack above, down from &8000 */
	.text 0x3000 : AT(image_start)
	{
		copy_start = .;
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(16);
		*(.data .data.*)
		. = ALIGN(16);
		copy_end = .;
	}
	.bss :
	{
		bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(16);
		bss_end = .;
	}
	.reset 0xFFFF3FF0 : AT(0xFFFF3FF0)
	{
		KEEP(*(.reset))
	}
	ASSERT(bss_end < 0x7400, "No room for the ROM's stack")
	/DISCARD/ :
	{
		*(.comment .note.* .eh_frame)
	}
}
