/*
 * program.ld - where the parts of a program for the 68000 go. BASE is its address.
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

OUTPUT_FORMAT("elf32-m68k")
ENTRY(entry)

SECTIONS
{
	.text BASE :
	{
		KEEP(*(.start))
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(4);
	}
	.data :
	{
		*(.data .data.*)
		. = ALIGN(4);
	}
	.bss :
	{
		bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(4);
		bss_end = .;
	}
}
