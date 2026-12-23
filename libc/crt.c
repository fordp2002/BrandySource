/*
 * crt.c - starting and ending a program, and the host's clock
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include "crt.h"

#define MAX_ARGUMENTS 32
#define READ_CLOCK 1	/* OSWORD */
#define LEAST_STACK 0xC000

const mos_api *mos;

/* The stack's lowest address. Nothing checks it but programs that ask. */
char *stack_base;

void (*copro_at_exit)(void);
void (*copro_signal)(int number);

static char *arguments[MAX_ARGUMENTS + 1];

int main(int argc, char *argv[]);
void close_files(void);

/* Splits the command at spaces, except in double quotes. A *RUN before the name is left out. */
static int split_command(const char *command)
{
	size_t length = 0;
	int count = 0;
	char *text;
	while (command[length] != '\r' && command[length] != '\0')
	{
		length++;
	}
	text = malloc(length + 1);
	if (text == NULL)
	{
		return 0;
	}
	memcpy(text, command, length);
	text[length] = '\0';
	while (count < MAX_ARGUMENTS)
	{
		int end = ' ';
		while (*text == ' ' || (count == 0 && (*text == '*' || *text == '/')))
		{
			text++;
		}
		if (*text == '\0')
		{
			break;
		}
		if (*text == '"')
		{
			text++;
			end = '"';
		}
		arguments[count++] = text;
		while (*text != end && *text != '\0')
		{
			text++;
		}
		if (*text != '\0')
		{
			*text++ = '\0';
		}
		if (count == 1 && (strcasecmp(arguments[0], "RUN") == 0 || strcasecmp(arguments[0], "R.") == 0))
		{
			count = 0;
		}
	}
	return count;
}

/* Called by crt0.s. A sixteenth of memory is for the stack, but at least 48 KB. program_end is where the
   program and its data end. */
void copro_main(const mos_api *api, char *program_end)
{
	char *limit = (char *)api->memory_limit;
	unsigned int stack_size = (api->memory_limit - api->memory_start) / 16;
	int count;
	mos = api;
	stack_base = limit - (stack_size < LEAST_STACK ? LEAST_STACK : stack_size);
	heap_start(program_end, stack_base);
	count = split_command(api->command_line);
	if (count == 0)
	{
		arguments[count++] = "";
	}
	exit(main(count, arguments));
}

/* GCC calls these at the start of main(), to run C++ constructors. There are none. */
void __main(void)
{
}

void __gccmain(void)
{
}

void exit(int status)
{
	if (copro_at_exit != NULL)
	{
		copro_at_exit();
	}
	close_files();
	mos->exit();
	for (;;)
	{
	}
}

void abort(void)
{
	if (copro_signal != NULL)
	{
		copro_signal(SIGABRT);
	}
	fputs("\nProgram stopped: abort()\n", stderr);
	exit(EXIT_FAILURE);
}

char *getenv(const char *name)
{
	return NULL;
}

int system(const char *command)
{
	return command == NULL || mos->oscli(command) != NULL;
}

clock_t clock(void)
{
	unsigned char block[5];
	mos->osword(READ_CLOCK, block, 5, 5);
	return block[0] | (block[1] << 8) | (block[2] << 16) | (block[3] << 24);
}

int usleep(unsigned int microseconds)
{
	clock_t start = clock();
	clock_t delay = (microseconds + 9999) / 10000;
	while (clock() - start < delay)
	{
	}
	return 0;
}

unsigned int sleep(unsigned int seconds)
{
	clock_t start = clock();
	while (clock() - start < (clock_t)(seconds * CLOCKS_PER_SEC))
	{
	}
	return 0;
}

int getpid(void)
{
	return 1;
}
