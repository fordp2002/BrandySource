/*
 * signal.c - signals: Escape, failures and raise()
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crt.h"

#define HIGHEST SIGTERM

static copro_signal_handler handlers[HIGHEST + 1];

static const char *signal_name(int number)
{
	switch (number)
	{
		case SIGINT:
			{
				return "SIGINT";
			}
		case SIGILL:
			{
				return "SIGILL";
			}
		case SIGABRT:
			{
				return "SIGABRT";
			}
		case SIGFPE:
			{
				return "SIGFPE";
			}
		case SIGSEGV:
			{
				return "SIGSEGV";
			}
		case SIGTERM:
			{
				return "SIGTERM";
			}
		default:
			{
				return NULL;
			}
	}
}

/* Calls the program's own handler, if there is one. As is usual, it has to be set again for the next time. */
static void call_handler(int number)
{
	copro_signal_handler handler = handlers[number];
	if (handler != SIG_DFL && handler != SIG_IGN)
	{
		handlers[number] = SIG_DFL;
		handler(number);
	}
}

/* The CPU cannot go on after an exception, so a handler has to leave by longjmp() or exit(). If it returns, or there is
   none, the ROM says what happened and ends the program. */
static void handle_exception(const mos_error *error)
{
	mos->on_exception(handle_exception);	/* The next one too */
	if (error->number == DIVISION_BY_ZERO)
	{
		call_handler(SIGFPE);
	}
	else if (error->number == CPU_EXCEPTION)
	{
		call_handler(strstr(error->message, "nstruction") != NULL ? SIGILL : SIGSEGV);
	}
}

copro_signal_handler signal(int number, copro_signal_handler handler)
{
	copro_signal_handler old;
	if (number < 0 || number > HIGHEST || signal_name(number) == NULL)
	{
		errno = EINVAL;
		return SIG_ERR;
	}
	old = handlers[number];
	handlers[number] = handler;
	copro_signal = call_handler;
	if (number == SIGFPE || number == SIGILL || number == SIGSEGV)
	{
		mos->on_exception(handle_exception);
	}
	return old;
}

int raise(int number)
{
	if (number < 0 || number > HIGHEST || signal_name(number) == NULL)
	{
		errno = EINVAL;
		return -1;
	}
	if (handlers[number] != SIG_DFL)
	{
		call_handler(number);
		return 0;
	}
	if (number == SIGABRT)
	{
		abort();
	}
	fprintf(stderr, "\nProgram stopped: %s\n", signal_name(number));
	exit(EXIT_FAILURE);
}
