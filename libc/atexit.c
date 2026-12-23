/*
 * atexit.c - functions to call when the program ends
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <stdlib.h>
#include "crt.h"

#define MOST 32

static void (*functions[MOST])(void);
static int count;

/* The last one given is the first to be called. One of them may itself call exit(). */
static void call_all(void)
{
	while (count > 0)
	{
		functions[--count]();
	}
}

int atexit(void (*function)(void))
{
	if (count == MOST)
	{
		return -1;
	}
	functions[count++] = function;
	copro_at_exit = call_all;
	return 0;
}
