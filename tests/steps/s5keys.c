/*
 * s5keys.c - asks for a name and a number
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char line[80];

static const char *ask(const char *question)
{
	printf("%s ", question);
	fflush(stdout);
	if (fgets(line, sizeof(line), stdin) == NULL)
	{
		puts("Nothing more to read");
		exit(1);
	}
	line[strcspn(line, "\n")] = '\0';
	return line;
}

int main(void)
{
	printf("Hello, %s\n", ask("Name?"));
	printf("Twice that is %d\n", 2 * atoi(ask("Number?")));
	return 0;
}
