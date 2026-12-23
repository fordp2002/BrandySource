/*
 * streams.c - the less usual functions for files
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "file.h"

#define READ_INFORMATION 5	/* OSFILE */

/* At least one character, which need not be the one that was read */
int ungetc(int c, FILE *file)
{
	if (c == EOF || file->writing || (file->position == 0 && file->length != 0))
	{
		return EOF;
	}
	if (file->position == 0)
	{
		file->length = 1;
	}
	else
	{
		file->position--;
	}
	file->buffer[file->position] = c;
	file->at_end = 0;
	return c & 0xFF;
}

void clearerr(FILE *file)
{
	file->at_end = 0;
	file->error = 0;
}

void perror(const char *s)
{
	const char *message = strerror(errno);
	if (s != NULL && *s != '\0')
	{
		fprintf(stderr, "%s: ", s);
	}
	fprintf(stderr, "%s\n", message);
}

int fgetpos(FILE *file, fpos_t *position)
{
	*position = ftell(file);
	return *position == -1 ? -1 : 0;
}

int fsetpos(FILE *file, const fpos_t *position)
{
	return fseek(file, *position, SEEK_SET);
}

/* Files always have a buffer, and the screen never has: another choice is refused */
int setvbuf(FILE *file, char *buffer, int how, size_t size)
{
	return how == (file->handle != 0 ? _IOFBF : _IONBF) ? 0 : -1;
}

void setbuf(FILE *file, char *buffer)
{
}

/* Another file, by way of the same FILE. The library's own can be used, so that what is printed goes to a file. */
FILE *freopen(const char *name, const char *mode, FILE *file)
{
	copro_close(file);
	if (copro_open(file, name, mode) == 0)
	{
		return file;
	}
	if (file->from_heap)
	{
		free(file);
	}
	return NULL;
}

int rename(const char *old, const char *new)
{
	mos_file block;
	int a = READ_INFORMATION;
	const mos_error *error;
	char *command;
	memset(&block, 0, sizeof(block));
	error = mos->osfile(&a, old, &block);
	if (error != NULL || a == 0)
	{
		errno = error != NULL ? EIO : ENOENT;
		return -1;
	}
	command = malloc(strlen(old) + strlen(new) + 9);
	if (command == NULL)
	{
		return -1;
	}
	sprintf(command, "RENAME %s %s", old, new);
	error = mos->oscli(command);
	free(command);
	if (error != NULL)
	{
		errno = EIO;
		return -1;
	}
	return 0;
}
