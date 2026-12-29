/*
 * machine.h - what portable code needs to know about Acorn's 32016 board
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * Every directory in arch has a file of this name. start.s has the memory map.
 */

#ifndef MACHINE_H
#define MACHINE_H

#include "mosapi.h"

#define THIS_MACHINE MACHINE_32000
#define THIS_ABI ABI_STANDARD

/* The Tube's eight registers, from 0 to 7, are at even addresses */
#define TUBE_REGISTER(n) (*(volatile unsigned char *)(0xFFFFF0 + 2 * (n)))

#define MEMORY_START 0x8000	/* What is below is the supervisor's, and Pandora's */

#define CONTEXT_WORDS 8	/* What save_context() keeps: R3 to R7, FP, SP and the return address */

/* The names of the exceptions that start.s passes to exception() */
#define EXCEPTION_NAMES \
	"Memory fault", \
	"Floating point instruction", \
	"Privileged instruction", \
	"SVC instruction", \
	"Division by zero", \
	"FLAG instruction", \
	"Breakpoint instruction", \
	"Trace", \
	"Undefined instruction"
#define EXCEPTION_DIVIDE 4	/* Which of them is division by 0 */

/* There is no ROM of ours, so every program brings the supervisor. It starts that program and has no prompt. */
#define SUPERVISOR_IN_PROGRAM

extern unsigned int program_address;	/* In start.s */

/* Gets the command that started the program from the host, ended by CR */
void read_command(char *command, int size);

/* Returns the first address after the RAM that programs can use */
unsigned int find_memory_limit(void);

/* Returns the exact CPU, and sets the features: see mosapi.h */
unsigned int identify_cpu(unsigned int *features);

/* OSGBPB, but for its calls that give names, whose bytes come too fast */
const mos_error *machine_osgbpb(int a, mos_gbpb *block, int *eof);
#define MACHINE_OSGBPB machine_osgbpb

void new_code(void *address, unsigned int length);

/* There is no time to spare between the last byte that the host sends before a transfer and the first of the transfer
   itself. So set_transfer(), send_page() and receive_page() read that last byte. */
#define TRANSFERS_START_THEMSELVES

#endif
