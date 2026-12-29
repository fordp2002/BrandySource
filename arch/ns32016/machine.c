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
#define NAMES 0xFFFF2F00	/* The host's memory below its screen, which it does not use when it has a co-processor */
#define READ_TITLE 5	/* OSGBPB */
#define READ_NAMES 8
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

/* Copies a byte that says how many follow, and those. Returns how many that was in all. */
static int get_name(unsigned char *to, unsigned int from)
{
	int length = host_byte(from);
	int n;
	to[0] = length;
	for (n = 1; n <= length; n++)
	{
		to[n] = host_byte(from + n);
	}
	return length + 1;
}

/* ADFS sends the spaces after a name every 16.5 microseconds, 99 clocks, and each comes with an NMI, which takes about 160
   clocks. So names go to the host's own memory, and are fetched from there. */
const mos_error *machine_osgbpb(int a, mos_gbpb *block, int *eof)
{
	unsigned int address = block->address;
	unsigned char *to = (unsigned char *)address;
	unsigned int left = block->count;
	const mos_error *error;
	int length;
	if (a < READ_TITLE || a > READ_NAMES || address >= HOST_MEMORY)
	{
		return tube_osgbpb(a, block, eof);
	}
	block->address = NAMES;
	if (a < READ_NAMES)
	{
		error = tube_osgbpb(a, block, eof);
		if (error == 0)
		{
			/* The title and the boot option, or the drive and the directory */
			length = get_name(to, NAMES);
			if (a == READ_TITLE)
			{
				to[length] = host_byte(NAMES + length);
			}
			else
			{
				get_name(to + length, NAMES + length);
			}
		}
	}
	else
	{
		/* One at a time, so that the space they take there is known */
		error = 0;
		*eof = 0;
		while (left != 0 && *eof == 0 && error == 0)
		{
			block->count = 1;
			error = tube_osgbpb(a, block, eof);
			if (error == 0 && block->count == 0)
			{
				to += get_name(to, NAMES);
				left--;
			}
			block->address = NAMES;
		}
		block->count = left;
	}
	block->address = address;	/* ADFS leaves it alone */
	return error;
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
