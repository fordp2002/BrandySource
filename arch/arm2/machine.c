/*
 * machine.c - the part of the CoPro ROM's C that is only for the ARM2 machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "machine.h"
#include "tube.h"

#define R3_STATUS TUBE_REGISTER(4)
#define R3_DATA TUBE_REGISTER(5)
#define DATA_AVAILABLE 0x80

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

/* A program that uses MUL cannot be run without it, so the ROM need not tell an ARM1 from an ARM2 */
unsigned int identify_cpu(unsigned int *features)
{
	*features = 0;
	return 2;
}

/* There is no cache */
void new_code(void *address, unsigned int length)
{
}

static void wait_for_turn(void)
{
	while ((R3_STATUS & DATA_AVAILABLE) == 0)
	{
	}
}

void send_page(const unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		wait_for_turn();
		R3_DATA = page[n];
	}
	wait_for_turn();
	R3_DATA = 0;
}

void receive_page(unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		wait_for_turn();
		page[n] = R3_DATA;
	}
}
