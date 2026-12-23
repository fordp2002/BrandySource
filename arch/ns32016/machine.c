/*
 * machine.c - the part of the supervisor's C that is only for Acorn's 32016 board
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include "machine.h"
#include "tube.h"

#define READ_BYTE 5	/* OSWORD */
#define HOST_MEMORY 0xFFFF0000	/* The host's own addresses, as a co-processor has them */
#define LONGEST_NAME 64	/* With a *RUN or the like, and spaces */

extern unsigned int memory_end;	/* In start.s: what Pandora said */

unsigned int find_memory_limit(void)
{
	return memory_end & ~3;
}

unsigned int identify_cpu(unsigned int *features)
{
	*features = FEATURE_FPU;
	return 32016;
}

/* This CPU has no cache. It reads up to eight bytes ahead, but forgets them at a jump. */
void new_code(void *address, unsigned int length)
{
}

static int host_byte(unsigned int address)
{
	unsigned char block[5];
	address |= HOST_MEMORY;
	block[0] = address;
	block[1] = address >> 8;
	block[2] = address >> 16;
	block[3] = address >> 24;
	block[4] = '\r';
	tube_osword(READ_BYTE, block, 4, 5);
	return block[4];
}

/* The host only says where the rest of the command is, after the program's name. But the name is just before that.
   Hosts keep the command at the start of a page: &700 or &DC00. */
void read_command(char *command, int size)
{
	unsigned int address = 0;
	int a = 1;
	int before = 0;
	int n = 0;
	int c;
	if (tube_osargs(&a, 0, &address) == 0)
	{
		while (before < LONGEST_NAME && ((address - before) & 0xFF) != 0
			&& (c = host_byte(address - before - 1)) >= ' ' && c <= '~')
		{
			before++;
		}
		address -= before;
		while (n < size - 1 && (c = host_byte(address + n)) >= ' ')
		{
			command[n++] = c;
		}
	}
	command[n] = '\r';
}
