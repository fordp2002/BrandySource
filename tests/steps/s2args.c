/*
 * s2args.c - prints its arguments, one on a line: S2ARGS [ARGUMENT ...]
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>

int main(int argc, char *argv[])
{
	int n;
	for (n = 1; n < argc; n++)
	{
		printf("%d is %s\n", n, argv[n]);
	}
	printf("%d in all\n", argc - 1);
	return 0;
}
