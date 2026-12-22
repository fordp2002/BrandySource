/*
 * stdarg.h - variable arguments
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_STDARG_H
#define COPRO_STDARG_H

typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_stdarg_start((ap), last)
#define va_arg(ap, type) __builtin_va_arg((ap), type)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(to, from) __builtin_va_copy((to), (from))

#endif
