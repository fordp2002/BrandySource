/*
 * machine.h - what the CoPro ROM's portable code needs to know about the PC's machine
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Every directory in arch has a file of this name. docs/PLAN-AMD64.md has the memory map.
 */

#ifndef MACHINE_H
#define MACHINE_H

#include "mosapi.h"

#define THIS_MACHINE MACHINE_X86_64
#define THIS_ABI ABI_X32

/* The Tube's eight registers, from 0 to 7 */
#define TUBE_REGISTER(n) (*(volatile unsigned char *)(0xFFFE0000 + (n)))

#define MEMORY_START 0x8000	/* What is below is the ROM's */

#define CONTEXT_WORDS 16	/* What save_context() keeps: RBX, RBP, R12 to R15, RSP and the return address */

/* The names of the exceptions that start.s passes to exception(), by the CPU's numbers for them */
#define EXCEPTION_NAMES \
	"Division by zero", \
	"Debug exception", \
	"NMI", \
	"Breakpoint", \
	"Overflow", \
	"Bounds exceeded", \
	"Illegal instruction", \
	"No coprocessor", \
	"Double fault", \
	"Coprocessor overrun", \
	"Invalid task", \
	"No segment", \
	"Stack fault", \
	"Protection fault", \
	"Page fault", \
	"Exception 15", \
	"Floating point error", \
	"Alignment error", \
	"Machine check", \
	"SSE error", \
	"Virtualisation error", \
	"Control error", \
	"Exception 22", \
	"Exception 23", \
	"Exception 24", \
	"Exception 25", \
	"Exception 26", \
	"Exception 27", \
	"Exception 28", \
	"Exception 29", \
	"Exception 30", \
	"Exception 31"
#define EXCEPTION_DIVIDE 0	/* Which of them is division by 0, or -1 if that is not an exception */

/* Returns the first address after the RAM that programs can use */
unsigned int find_memory_limit(void);

/* Returns 64, and sets the features: see mosapi.h */
unsigned int identify_cpu(unsigned int *features);

void new_code(void *address, unsigned int length);

#endif
