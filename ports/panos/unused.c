/*
 * unused.c - for a linker that keeps procedures which are never called: what those call
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * Nothing here is ever used. If it were, malloc says that there is no memory, and the rest do nothing.
 */

#include <stddef.h>
#include <stdint.h>

void *malloc(size_t size)
{
	(void)size;
	return NULL;
}

long strtol(const char *text, char **end, int base)
{
	(void)text;
	(void)end;
	(void)base;
	return 0;
}

double __ieee754_sqrt_any(double x)
{
	return x;
}

void io_sound_tick(void)
{
}

void io_ports_tick(void)
{
}

void io_vdu_refresh(void)
{
}

uintptr_t native_interrupted(uintptr_t place)
{
	return place;
}
