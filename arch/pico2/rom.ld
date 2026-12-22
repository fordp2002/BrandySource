/*
 * rom.ld - where the parts of the Pico 2's CoPro ROM go
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

OUTPUT_FORMAT("elf32-littlearm")
ENTRY(boot)

/* Where the other core finds what the host is to read, in a bank of RAM of its own */
bus_registers = 0x20080000;

SECTIONS
{
	/* The vectors come first */
	.text 0x20000000 :
	{
		KEEP(*(.start))
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(4);
	}
	data_image = .;
	data_length = SIZEOF(.data);

	.data data_image + data_length : AT(data_image)
	{
		data_start = .;
		*(.data .data.*)
		. = ALIGN(4);
		data_end = .;
	}
	.ula (NOLOAD) :
	{
		ula_start = .;
		*(.ula)
		. = ALIGN(4);
		ula_end = .;
	}
	.bss (NOLOAD) :
	{
		bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(4);
		bss_end = .;
	}
	ASSERT(bss_end < 0x20003000, "No room for the ROM's stack")
	/DISCARD/ :
	{
		*(.comment .note.* .eh_frame .ARM.*)
	}
}
