/*
 * assert.c - what a failed assert() does
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void copro_assert_failed(const char *expression, const char *file, int line)
{
	fprintf(stderr, "\n%s, line %d: not so: %s", file, line, expression);
	abort();
}
