/*
 * machine.c - the part of the CoPro ROM's C that is only for the ARM2 machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "machine.h"

/* Finds the end of RAM, 2 or 4 MB, by whether the third megabyte remembers what it is told. */
unsigned int find_memory_limit(void)
{
	volatile unsigned int *third = (volatile unsigned int *)0x200000;
	unsigned int old = *third;
	int present;
	*third = 0x55AA1234;
	present = *third == 0x55AA1234;
	*third = 0xAA55EDCB;
	present = present && *third == 0xAA55EDCB;
	*third = old;
	return present ? 0x400000 : 0x200000;
}
