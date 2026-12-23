/*
 * lines.c - prints a text file with line numbers: *LINES FILE
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>
#include "mosapi.h"

#define ACKNOWLEDGE_ESCAPE 126	/* OSBYTE */

extern const mos_api *mos;

int main(int argc, char *argv[])
{
	static char line[256];
	int number = 0;
	FILE *file;

	if (argc != 2)
	{
		puts("LINES FILE");
		return 1;
	}
	file = fopen(argv[1], "r");
	if (file == NULL)
	{
		printf("Cannot open %s\n", argv[1]);
		return 1;
	}
	while (fgets(line, sizeof line, file) != NULL)
	{
		printf("%4d %s", ++number, line);
		if (*mos->escape_flag)
		{
			int x = 0, y = 0, carry = 0;
			mos->osbyte(ACKNOWLEDGE_ESCAPE, &x, &y, &carry);
			puts("\nEscape");
			break;
		}
	}
	fclose(file);
	return 0;
}
