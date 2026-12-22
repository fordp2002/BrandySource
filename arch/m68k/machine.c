/*
 * machine.c - the part of the CoPro ROM's C that is only for the 68000 machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "machine.h"

#define ROM_START 0xFFFF0000
#define ROM_BELOW_TOP 0x10000	/* The ROM is this far below the end of the CPU's addresses, */
#define TUBE_BELOW_TOP 0x20000	/* and the Tube this far */

static volatile unsigned int probe;

static volatile unsigned int *probe_plus(unsigned int size)
{
	return (volatile unsigned int *)((unsigned int)&probe + size);
}

/* The ROM is at the top of a CPU's addresses, however many it has */
static int is_top_of_addresses(unsigned int size)
{
	const volatile unsigned int *top = (const volatile unsigned int *)(size - ROM_BELOW_TOP);
	const unsigned int *rom = (const unsigned int *)ROM_START;
	int n;
	for (n = 0; n < 16; n++)
	{
		if (top[n] != rom[n])
		{
			return 0;
		}
	}
	return 1;
}

/* Doubles the size until an address that much higher is not more RAM, but this RAM again or nothing.
   If the CPU has no more addresses than that, the Tube and the ROM are over the end of the RAM. */
unsigned int find_memory_limit(void)
{
	unsigned int size;
	for (size = 0x100000; size < 0x40000000; size *= 2)
	{
		volatile unsigned int *other = probe_plus(size);
		unsigned int old;
		probe = 0;
		old = *other;
		probe = 0x55AA1234;
		*other = 0xAA55EDCB;
		if (probe != 0x55AA1234 || *other != 0xAA55EDCB)
		{
			break;
		}
		*other = old;
	}
	return is_top_of_addresses(size) ? size - TUBE_BELOW_TOP : size;
}
