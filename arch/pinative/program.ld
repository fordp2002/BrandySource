/*
 * program.ld - where the parts of a program for PiTubeDirect's Native ARM go. BASE is its address.
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

OUTPUT_FORMAT("elf32-littlearm")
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
		*(.comment .note.* .eh_frame .ARM.*)
	}
}
