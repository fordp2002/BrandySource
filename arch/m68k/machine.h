/*
 * machine.h - what the CoPro ROM's portable code needs to know about the 68000 machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Every directory in arch has a file of this name. docs/PLAN-68000.md has the memory map.
 */

#ifndef MACHINE_H
#define MACHINE_H

#include "mosapi.h"

#define THIS_MACHINE MACHINE_68000
#define THIS_ABI ABI_STANDARD

/* The Tube's eight registers, from 0 to 7. CPUs with fewer address lines ignore the top bits. */
#define TUBE_REGISTER(n) (*(volatile unsigned char *)(0xFFFE0000 + (n)))

#define MEMORY_START 0x8000	/* What is below is the ROM's */

#define CONTEXT_WORDS 13	/* What save_context() keeps: D2 to D7, A2 to A7 and the return address */

/* The names of the exceptions that start.s passes to exception(), from vector 2 */
#define EXCEPTION_NAMES \
	"Bus error", \
	"Address error", \
	"Illegal instruction", \
	"Division by zero", \
	"CHK instruction", \
	"TRAPV instruction", \
	"Privilege violation", \
	"Trace", \
	"Line A instruction", \
	"Line F instruction", \
	"Unexpected exception"
#define EXCEPTION_DIVIDE 3	/* Which of them is division by 0, or -1 if that is not an exception */

/* Returns the first address after the RAM that programs can use */
unsigned int find_memory_limit(void);

/* Returns the exact CPU, and sets the features: see mosapi.h */
unsigned int identify_cpu(unsigned int *features);

void new_code(void *address, unsigned int length);

#endif
