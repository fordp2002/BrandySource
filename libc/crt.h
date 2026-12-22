/*
 * crt.h - what the library's own files share
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_CRT_H
#define COPRO_CRT_H

#include "mosapi.h"

extern const mos_api *mos;	/* The ROM's calls, set before main() starts */

extern char *stack_base;	/* The lowest address the stack should reach */

void heap_start(void *start, void *end);

#endif
