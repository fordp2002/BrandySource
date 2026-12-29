/*
 * s7panos.c - calls some of Panos's own procedures, but uses no disc
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>
#include <string.h>
#include "panos.h"

#define TEXT(text) (text), (int)strlen(text)

int main(void)
{
	char text[100];
	int length = 0;
	if (!panos_is_here())
	{
		puts("Panos is not here");
		return 1;
	}
	if (StandardTime(text, sizeof(text), &length) >= 0)
	{
		printf("The time is %.*s\n", length, text);
	}
	if (GetWorkingDirectory(text, sizeof(text), &length) >= 0)
	{
		printf("The directory is %.*s\n", length, text);
	}
	if (SetGlobalString(TEXT("step$seven"), TEXT("kept")) >= 0
		&& GetGlobalString(text, sizeof(text), &length, TEXT("step$seven")) >= 0)
	{
		printf("The string is %.*s\n", length, text);
	}
	DeleteGlobalString(TEXT("step$seven"));
	return 0;
}
