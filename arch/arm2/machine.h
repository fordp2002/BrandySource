/*
 * machine.h - what the CoPro ROM's portable code needs to know about the ARM2 machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Every directory in arch has a file of this name.
 */

#ifndef MACHINE_H
#define MACHINE_H

#include "mosapi.h"

#define THIS_MACHINE MACHINE_ARM
#define THIS_ABI ABI_APCS_26

/* The Tube's eight registers, from 0 to 7 */
#define TUBE_REGISTER(n) (*(volatile unsigned char *)(0x01000000 + 4 * (n)))

#define MEMORY_START 0x8000	/* What is below is the ROM's */

#define CONTEXT_WORDS 10	/* What save_context() keeps: R4 to R11, R13 and R14 */

/* The names of the exceptions that start.s passes to exception() */
#define EXCEPTION_NAMES \
	"Undefined instruction", \
	"Unknown SWI", \
	"Prefetch abort", \
	"Data abort", \
	"Address exception"
#define EXCEPTION_DIVIDE -1	/* Which of them is division by 0, or -1 if that is not an exception */

/* Returns the first address after the RAM */
unsigned int find_memory_limit(void);

/* Returns the exact CPU, and sets the features: see mosapi.h */
unsigned int identify_cpu(unsigned int *features);

void new_code(void *address, unsigned int length);

#endif
