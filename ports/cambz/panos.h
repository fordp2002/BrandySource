/*
 * panos.h - included before each of CambZ's files, to stand in for Panos's own C library
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * CambZ writes the BBC's VDU codes to a file called "rawvdu:", which Panos sends on as they are. Our stdio
 * has no such file: it puts a carriage return before each line feed. So the functions that CambZ uses on
 * it go through panos.c.
 */

#ifndef PANOS_H
#define PANOS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CambZ's own way to leave out the word "asm" that Acorn's compiler wants on each of Panos's procedures */
#define PANOS_CHECK

/* Our library has a variable of this name too */
#define stack_base cz_stack_base

FILE *vdu_fopen(const char *name, const char *mode);
int vdu_fclose(FILE *file);
int vdu_fflush(FILE *file);
int vdu_putc(int c, FILE *file);
int vdu_fputs(const char *text, FILE *file);
size_t vdu_fwrite(const void *data, size_t size, size_t count, FILE *file);
int getchar(void);
int ungetc(int c, FILE *file);

#undef putc
#define fopen vdu_fopen
#define fclose vdu_fclose
#define fflush vdu_fflush
#define putc vdu_putc
#define fputs vdu_fputs
#define fwrite vdu_fwrite

#endif
