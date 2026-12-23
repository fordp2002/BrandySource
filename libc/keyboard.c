/*
 * keyboard.c - stdin, which is the keyboard
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * A line at a time, with the BBC's own editing. Escape is the end of the file, but the program can go on to
 * read more.
 */

#include <errno.h>
#include <signal.h>
#include "crt.h"
#include "file.h"

#define ACKNOWLEDGE_ESCAPE 126	/* OSBYTE */
#define LONGEST_LINE 238	/* As in BASIC */

static int read_line(FILE *file)
{
	int length = 0;
	int escape = 0;
	if (mos->read_line((char *)file->buffer, LONGEST_LINE, ' ', 255, &length, &escape) != NULL)
	{
		errno = EIO;
		file->error = 1;
		return EOF;
	}
	file->position = 0;
	file->length = 0;
	if (escape)
	{
		int x = 0;
		int y = 0;
		int carry = 0;
		mos->osbyte(ACKNOWLEDGE_ESCAPE, &x, &y, &carry);
		file->at_end = 1;
		if (copro_signal != NULL)
		{
			copro_signal(SIGINT);
		}
		return EOF;
	}
	file->buffer[length] = '\n';
	file->length = length + 1;
	return 0;
}

FILE copro_keyboard = {NULL, 0, 0, 0, 0, 0, 0, 0, read_line};

int getchar(void)
{
	return fgetc(stdin);
}
