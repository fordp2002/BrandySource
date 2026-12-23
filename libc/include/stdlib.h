/*
 * stdlib.h - memory, conversions and leaving the program
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_STDLIB_H
#define COPRO_STDLIB_H

#include <stddef.h>

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767

typedef struct
{
	int quot;
	int rem;
} div_t;

typedef struct
{
	long quot;
	long rem;
} ldiv_t;

void abort(void) __attribute__((noreturn));
int atexit(void (*function)(void));	/* Up to 32 of them */
void exit(int status) __attribute__((noreturn));
void *calloc(size_t count, size_t size);
void free(void *block);
void *malloc(size_t size);
void *realloc(void *block, size_t size);
size_t largest_free_block(void);	/* The largest size malloc() could give now */
int abs(int n);
long labs(long n);
div_t div(int number, int divisor);
ldiv_t ldiv(long number, long divisor);
double atof(const char *s);
int atoi(const char *s);
long atol(const char *s);
double strtod(const char *s, char **end);
long strtol(const char *s, char **end, int base);
unsigned long strtoul(const char *s, char **end, int base);
long long strtoll(const char *s, char **end, int base);
unsigned long long strtoull(const char *s, char **end, int base);
char *getenv(const char *name);	/* Always NULL: the host has no environment */
int system(const char *command);
void *bsearch(const void *key, const void *base, size_t count, size_t size, int (*compare)(const void *, const void *));
void qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *));
int rand(void);
void srand(unsigned int seed);

#endif
