/*
 * hello.c - a first C program for the co-processor: *HELLO [NAME]
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <math.h>
#include <stdio.h>
#include "mosapi.h"

extern const mos_api *mos;	/* The calls to the BBC's operating system */

int main(int argc, char *argv[])
{
	const mos_error *error;

	mos->oswrch(22);	/* As VDU 22,3 does: MODE 3 */
	mos->oswrch(3);
	printf("Hello, %s\n", argc > 1 ? argv[1] : "world");
	printf("The square root of 2 is %.10f\n", sqrt(2));
	printf("There are %u KB for programs\n", (mos->memory_limit - mos->memory_start) / 1024);

	error = mos->oscli("NOSUCH");
	if (error != NULL)
	{
		printf("Error %d: %s\n", error->number, error->message);
	}
	return 0;
}
