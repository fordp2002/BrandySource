/*
 * machine.c - the part of the supervisor's C that is only for Acorn's 32016 board
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include "machine.h"
#include "tube.h"

#define READ_BYTE 5	/* OSWORD */
#define READ_SHEILA 150	/* OSBYTE */
#define WRITE_SHEILA 151
#define HOST_TUBE_FLAGS 0xE0	/* The host's side of the Tube, in SHEILA */
#define HOST_TUBE_DATA_3 0xE5
#define NMI_AND_PAIRS 0x18	/* The flags M and V. Without the top bit, this clears them */
#define HOST_MEMORY 0xFFFF0000	/* The host's own addresses, as a co-processor has them */
#define NAMES 0xFFFF2F00	/* The host's memory below its screen, which it does not use when it has a co-processor */
#define READ_TITLE 5	/* OSGBPB */
#define READ_NAMES 8
#define LONGEST_NAME 64	/* With a *RUN or the like, and spaces */

extern unsigned int memory_end;	/* In start.s: what Pandora said */
extern void (*nmi_handlers[])(void);	/* And these: by type of transfer */
extern void nmi_write_1(void);

unsigned int room_for_one = 0;	/* Not 0 if register 3 holds only one byte for the host. For send_page() */

unsigned int find_memory_limit(void)
{
	return memory_end & ~3;
}

#ifdef __ns32081__
/* The FPGA co-processor's 32016 obeys these instructions, but the answers are all 0. Only moves work. */
static int has_fpu(void)
{
	static volatile float two = 2;
	static volatile float three = 3;
	union
	{
		float value;
		unsigned int word;
	} product;
	product.value = two * three;
	return product.word == 0x40C00000;
}
#endif

unsigned int identify_cpu(unsigned int *features)
{
#ifdef __ns32081__
	*features = has_fpu() ? FEATURE_FPU : 0;
#else
	*features = 0;
#endif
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

static int read_register_3(void)
{
	int x = HOST_TUBE_DATA_3;
	int y = 0;
	int carry = 0;
	tube_osbyte(READ_SHEILA, &x, &y, &carry);
	return y;
}

/* Acorn's Tube holds two bytes for the host in register 3, and start.s needs that at 6 MHz. In an FPGA with a CoPro6502 from
   before 2019 the second takes the place of the first, unless they are a pair. Nothing in the status tells the two apart.
   But such a CPU is much faster, and has the time to send one byte for each NMI. The host clears these flags too before
   each transfer. */
static void check_register_3(void)
{
	int x = HOST_TUBE_FLAGS;
	int y = NMI_AND_PAIRS;
	int carry = 0;
	tube_osbyte(WRITE_SHEILA, &x, &y, &carry);
	read_register_3();	/* Empty it */
	read_register_3();
	TUBE_REGISTER(5) = 1;
	TUBE_REGISTER(5) = 2;
	if (read_register_3() != 1)
	{
		room_for_one = 1;
		nmi_handlers[0] = nmi_write_1;
	}
	read_register_3();
	TUBE_REGISTER(5) = 0;	/* As after a reset, so that it does not ask for data */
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
	check_register_3();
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
