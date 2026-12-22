/*
 * callcode.h - what CALL and USR need to know about machine code on a PC's CPU
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef CALLCODE_H
#define CALLCODE_H

#define CODE_ALIGNMENT 1	/* Every address of code is a multiple of this */
#define LOWEST_ERROR 0x8000	/* Where an error that code returns can be */

typedef int code_error_number;	/* What comes before the text of an error that code returns */

/* Enters code with the twelve values, in registers EAX, EBX, ECX, EDX, ESI, EDI and R8 to R13.
   Returns whether the overflow flag was set at the end, and *result is what was in EAX. */
int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result);

#endif
