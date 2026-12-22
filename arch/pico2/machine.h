/*
 * machine.h - what the CoPro ROM's portable code needs to know about the Raspberry Pi Pico 2
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Every directory in arch has a file of this name. docs/PLAN-PICO2.md has the memory map.
 */

#ifndef MACHINE_H
#define MACHINE_H

#include "mosapi.h"
#include "ula.h"

#define THIS_MACHINE MACHINE_ARM
#define THIS_ABI ABI_THUMB

/* There is no Tube chip, so these are functions in ula.c. Reading a status register is quick, and changes
   nothing. */
#define TUBE_READ(n) (((n) & 1) ? ula_read(n) : ula_status[(n) >> 1])
#define TUBE_WRITE(n, value) ula_write((n), (value))

#define RAM_START 0x20000000
#define MEMORY_START 0x20004000	/* What is below is the ROM's */
#define MEMORY_LIMIT 0x20080000	/* What is above is for the bus */

/* The address in RAM for one that the host gives. A disc that has only 18 bits for a file's addresses cannot hold
   the CPU's own. There is nothing at these low ones that can be written to. */
#define HOST_ADDRESS(address) ((address) < 0x82000 ? (address) + RAM_START : (address))

#define CONTEXT_WORDS 10	/* What save_context() keeps: R4 to R11, R13 and R14 */

/* The exceptions, as fault_kind() in machine.c numbers them */
#define EXCEPTION_NAMES \
	"Undefined instruction", \
	"Division by zero", \
	"Memory fault", \
	"ARM code, not Thumb code", \
	"Bad alignment", \
	"Unexpected exception"
#define EXCEPTION_DIVIDE 1	/* Which of them is division by 0, or -1 if that is not an exception */

/* Returns the first address after the RAM that programs can use */
unsigned int find_memory_limit(void);

/* Returns 33, and sets the features: see mosapi.h */
unsigned int identify_cpu(unsigned int *features);

void new_code(void *address, unsigned int length);

#endif
