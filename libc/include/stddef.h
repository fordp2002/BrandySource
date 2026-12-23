/*
 * stddef.h - common definitions
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_STDDEF_H
#define COPRO_STDDEF_H

typedef unsigned int size_t;
typedef int ptrdiff_t;
#define NULL 0
#if __GNUC__ < 4
#define offsetof(type, member) ((size_t)&((type *)0)->member)
#else
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif

#endif
