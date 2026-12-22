/*
 * main.c - the CoPro ROM's supervisor: start-up, command loop and program entry
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "tube.h"

#define COMMAND_LENGTH 255

/* These are cleared each time the ROM restarts. What must survive is in initialised data. */
static char command[COMMAND_LENGTH + 1];
static unsigned char banner_shown = 0xFF;	/* 0xFF until the banner has been sent */

static const mos_error *api_oscli(const char *line);

static mos_api api =
{
	MOS_API_VERSION,
	sizeof(mos_api),
	0,
	command,
	&escape_flag,
	restart,
	tube_oswrch,
	tube_osrdch,
	api_oscli,
	tube_osbyte,
	tube_osword,
	tube_read_line,
	tube_osfile,
	tube_osargs,
	tube_osbget,
	tube_osbput,
	tube_osgbpb,
	tube_osfind
};

static void print(const char *s)
{
	while (*s != '\0')
	{
		if (*s == '\n')
		{
			tube_oswrch('\r');
		}
		tube_oswrch(*s++);
	}
}

static void print_hex(unsigned int value)
{
	int shift;
	for (shift = 28; shift >= 0; shift -= 4)
	{
		tube_oswrch("0123456789ABCDEF"[(value >> shift) & 15]);
	}
}

static void print_error(const mos_error *error)
{
	print("\n");
	print(error->message);
	print("\n");
}

/* Finds the end of RAM, 2 or 4 MB, by whether the third megabyte remembers what it is told. */
static unsigned int find_memory_limit(void)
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

/* Enters the code the host has just sent, if it is for us. */
static void enter_code(int quiet)
{
	const program_header *program = (const program_header *)PROGRAM_BASE;
	if (transfer_address == PROGRAM_BASE && program->magic == PROGRAM_MAGIC && program->api_version <= MOS_API_VERSION)
	{
		enter_program(&api);
	}
	else if (!quiet)
	{
		print("\nNot a program for this co-processor\n");
	}
}

/* A program's own command can load another program over it, which then runs in its place. */
static const mos_error *api_oscli(const char *line)
{
	int enter;
	const mos_error *error = tube_oscli(line, &enter);
	if (error == 0 && enter)
	{
		int n = 0;
		while (n < COMMAND_LENGTH && line[n] != '\r' && line[n] != '\0')
		{
			command[n] = line[n];
			n++;
		}
		command[n] = '\r';
		enter_code(0);
	}
	return error;
}

/* Called by start.s for an exception nothing should cause */
void exception(int kind, unsigned int address)
{
	static const char *const names[] =
	{
		"Undefined instruction",
		"Unknown SWI",
		"Prefetch abort",
		"Data abort",
		"Address exception"
	};
	print("\n");
	print(names[kind]);
	print(" near &");
	print_hex(address);
	print("\n");
}

void rom_main(void)
{
	int enter;
	api.memory_limit = find_memory_limit();
	interrupts_on();
	if (banner_shown == 0xFF)
	{
		banner_shown = 0;
		command[0] = '\r';
		tube_start(api.memory_limit == 0x400000 ? "\n\rUniversal CoPro ARM 4096K\n\n\r" : "\n\rUniversal CoPro ARM 2048K\n\n\r", &enter);
		if (enter)
		{
			enter_code(1);
		}
	}
	for (;;)
	{
		const mos_error *error;
		int length;
		int escape;
		print("*");
		error = tube_read_line(command, COMMAND_LENGTH - 1, 32, 255, &length, &escape);
		if (error == 0 && escape)
		{
			int x = 0;
			int y = 0;
			int carry;
			error = tube_osbyte(126, &x, &y, &carry);
			print("\nEscape\n");
		}
		else if (error == 0)
		{
			error = tube_oscli(command, &enter);
			if (error == 0 && enter)
			{
				enter_code(0);
			}
		}
		if (error != 0)
		{
			print_error(error);
		}
	}
}
