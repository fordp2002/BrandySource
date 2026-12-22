/*
 * machine.c - the part of the CoPro ROM's C that is only for the PC's machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "tube.h"
#include "machine.h"

#define STATUS_3 TUBE_REGISTER(4)
#define DATA_3 TUBE_REGISTER(5)
#define ACTION_REQUIRED 0x80

/* Doubles the size until there is nothing at an address that much higher */
unsigned int find_memory_limit(void)
{
	static volatile unsigned int probe;
	unsigned int size;
	for (size = 0x100000; size < 0x40000000; size *= 2)
	{
		volatile unsigned int *other = (volatile unsigned int *)((unsigned int)&probe + size);
		unsigned int old = *other;
		probe = 0x55AA1234;
		*other = 0xAA55EDCB;
		if (probe != 0x55AA1234 || *other != 0xAA55EDCB)
		{
			break;
		}
		*other = old;
	}
	return size;
}

/* Every CPU with 64 bits has floating point and an MMU. Its caches need no help with new code. */
unsigned int identify_cpu(unsigned int *features)
{
	*features = FEATURE_FPU | FEATURE_MMU;
	return 64;
}

void send_page(const unsigned char *page)
{
	int n;
	for (n = 0; n <= 256; n++)
	{
		while ((STATUS_3 & ACTION_REQUIRED) == 0)
		{
		}
		DATA_3 = n < 256 ? page[n] : 0;
	}
}

void receive_page(unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		while ((STATUS_3 & ACTION_REQUIRED) == 0)
		{
		}
		page[n] = DATA_3;
	}
}
