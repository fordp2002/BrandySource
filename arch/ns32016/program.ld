/*
 * program.ld - where the parts of a program for the 32016 go, or those of the supervisor. BASE is the address.
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * This compiler's object files have no other sections. Constants are with the code.
 */

OUTPUT_FORMAT("a.out-ns32k-netbsd")

SECTIONS
{
	.text BASE :
	{
		*(.text)
		. = ALIGN(4);
	}
	.data :
	{
		*(.data)
		. = ALIGN(4);
	}
	.bss :
	{
		bss_start = .;
		*(.bss COMMON)
		. = ALIGN(4);
		bss_end = .;
	}
}
