/*
 * scankeys.c - formatted input from the keyboard
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <stdarg.h>
#include <stdio.h>

int vscanf(const char *format, va_list arguments)
{
	return vfscanf(stdin, format, arguments);
}

int scanf(const char *format, ...)
{
	va_list arguments;
	int result;
	va_start(arguments, format);
	result = vscanf(format, arguments);
	va_end(arguments);
	return result;
}
