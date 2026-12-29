/*
 * main.c - the CoPro ROM's supervisor: start-up, command loop and program entry
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "tube.h"
#include "machine.h"

#define COMMAND_LENGTH 255

#ifndef RAM_START
#define RAM_START 0
#endif

/* These are cleared each time the ROM restarts. What must survive is in initialised data. */
static char command[COMMAND_LENGTH + 1];
#ifndef SUPERVISOR_IN_PROGRAM
static unsigned char banner_shown = 0xFF;	/* 0xFF until the banner has been sent */
#endif

static const mos_error *api_oscli(const char *line);
static const mos_error *api_osbyte(int a, int *x, int *y, int *carry);
static void api_on_exception(void (*handler)(const mos_error *error));

/* A machine can have one of its own */
#ifndef MACHINE_OSGBPB
#define MACHINE_OSGBPB tube_osgbpb
#endif

static void (*exception_handler)(const mos_error *error);	/* The program's */

mos_api api =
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
	api_osbyte,
	tube_osword,
	tube_read_line,
	tube_osfile,
	tube_osargs,
	tube_osbget,
	tube_osbput,
	MACHINE_OSGBPB,
	tube_osfind,
	MEMORY_START,
	THIS_MACHINE,
	THIS_ABI,
	0,
	0,
	new_code,
	api_on_exception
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

#ifndef SUPERVISOR_IN_PROGRAM
/* For numbers below 100,000. The ROM has no division. */
static void print_decimal(unsigned int value)
{
	static const unsigned int units[] =
	{
		10000, 1000, 100, 10, 1
	};
	int started = 0;
	int n;
	for (n = 0; n < 5; n++)
	{
		int digit = '0';
		while (value >= units[n])
		{
			value -= units[n];
			digit++;
		}
		if (digit != '0' || started || n == 4)
		{
			tube_oswrch(digit);
			started = 1;
		}
	}
}

#endif

static void print_error(const mos_error *error)
{
	print("\n");
	print(error->message);
	print("\n");
}

/* Enters the code the host has just sent, where the host said. Returns only if it is not for us. */
static const mos_error *enter_code(void)
{
	const program_header *program = (const program_header *)transfer_address;
	if (transfer_address < MEMORY_START || transfer_address > api.memory_limit - sizeof(program_header)
		|| (transfer_address & 3) != 0 || program->magic != PROGRAM_MAGIC
		|| program->machine != api.machine || program->abi != api.abi)
	{
		return rom_error("Not a program for this co-processor");
	}
	if (program->api_version > MOS_API_VERSION)
	{
		return rom_error("Program needs a newer co-processor ROM");
	}
	enter_program(&api, transfer_address);
	return 0;
}

/* A program's own command can load another program over it, which then runs in its place. That can overwrite
   the command, so it is copied first. The program keeps its own command line if nothing is loaded. */
static const mos_error *api_oscli(const char *line)
{
	static char next[COMMAND_LENGTH + 1];
	int enter;
	int n = 0;
	const mos_error *error;
	while (n < COMMAND_LENGTH && line[n] != '\r' && line[n] != '\0')
	{
		next[n] = line[n];
		n++;
	}
	next[n] = '\r';
	error = tube_oscli(line, &enter);
	if (error == 0 && enter)
	{
		do
		{
			command[n] = next[n];
		}
		while (n-- > 0);
		error = enter_code();
	}
	return error;
}

static const mos_error *api_osbyte(int a, int *x, int *y, int *carry)
{
	int enter;
	const mos_error *error;
	if (a != 142)
	{
		return tube_osbyte(a, x, y, carry);
	}
	error = tube_start_language(*x, &enter);
	if (error == 0 && enter)
	{
		command[0] = '\r';
		error = enter_code();
	}
	return error;
}

static void api_on_exception(void (*handler)(const mos_error *error))
{
	exception_handler = handler;
}

static char *append(char *to, const char *s)
{
	while (*s != '\0')
	{
		*to++ = *s++;
	}
	return to;
}

/* Called by start.s, with nothing else on the ROM's stack. If this returns, the ROM starts again. */
void exception(int kind, unsigned int address)
{
	static const char *const names[] =
	{
		EXCEPTION_NAMES
	};
	static mos_error error;
	void (*handler)(const mos_error *error) = exception_handler;
	char *message = append(append(error.message, names[kind]), " near &");
	int shift;
	for (shift = 28; shift >= 0; shift -= 4)
	{
		*message++ = "0123456789ABCDEF"[(address >> shift) & 15];
	}
	*message = '\0';
	error.number = kind == EXCEPTION_DIVIDE ? DIVISION_BY_ZERO : CPU_EXCEPTION;
	exception_handler = 0;	/* It may cause another */
	if (handler != 0)
	{
		handler(&error);
	}
	print_error(&error);
}

#ifdef SUPERVISOR_IN_PROGRAM
/* There is only the program that brought this. If it returns, start.s ends it. */
void rom_main(void)
{
	api.memory_limit = find_memory_limit();
	api.cpu = identify_cpu(&api.features);
	interrupts_on();
	read_command(command, sizeof(command));
	enter_program(&api, program_address);
}
#else
void rom_main(void)
{
	int enter;
	api.memory_limit = find_memory_limit();
	api.cpu = identify_cpu(&api.features);
	interrupts_on();
	if (banner_shown == 0xFF)
	{
		banner_shown = 0;
		command[0] = '\r';
		print("\nUniversal CoPro ");
		if (api.abi == ABI_THUMB)
		{
			print("Cortex-M33");
		}
		else if (api.machine == MACHINE_ARM)
		{
			print("ARM");
		}
		else if (api.machine == MACHINE_X86_64)
		{
			print("AMD64");
		}
		else
		{
			print_decimal(api.cpu);
		}
		print(" ");
		print_decimal((api.memory_limit - RAM_START) / 1024);
		tube_start("K\n\n\r", &enter);
		if (enter)
		{
			enter_code();	/* The host's own language, so that it does not suit us is no surprise */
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
				error = enter_code();
			}
		}
		if (error != 0)
		{
			print_error(error);
		}
	}
}
#endif
