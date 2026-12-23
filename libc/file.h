/*
 * file.h - what a FILE is, for the library's own files
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_FILE_H
#define COPRO_FILE_H

#include <stdio.h>

struct copro_file
{
	FILE *next;	/* In the list of open files */
	int handle;	/* 0 for the screen and the keyboard */
	int position;	/* Of the next byte in the buffer */
	int length;	/* Of the data in the buffer, when reading */
	unsigned char writing;
	unsigned char at_end;
	unsigned char error;
	unsigned char from_heap;	/* Not so of the library's own, stdin and the others */
	int (*read_more)(FILE *file);	/* Fills the buffer when handle is 0, or is NULL */
	void (*closed)(FILE *file);	/* Called when it has been closed, or is NULL */
	int number;	/* Of a temporary file */
	unsigned char buffer[BUFSIZ];
};

/* Opens a file for this FILE, and gives 0, or EOF if it cannot */
int copro_open(FILE *file, const char *name, const char *mode);

/* Closes the file, but keeps the FILE */
int copro_close(FILE *file);

#endif
