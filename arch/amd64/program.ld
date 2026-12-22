/*
 * program.ld - where the parts of a program for the PC's CPU go. BASE is its address.
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

OUTPUT_FORMAT("elf32-x86-64")
ENTRY(entry)

SECTIONS
{
	.text BASE :
	{
		KEEP(*(.start))
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(16);
	}
	.data :
	{
		*(.data .data.*)
		. = ALIGN(16);
	}
	.bss :
	{
		bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(16);
		bss_end = .;
	}
	/DISCARD/ :
	{
		*(.comment .note.* .eh_frame)
	}
}
