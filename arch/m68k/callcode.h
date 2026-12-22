/*
 * callcode.h - what CALL and USR need to know about machine code on the 68000 family
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef CALLCODE_H
#define CALLCODE_H

#define CODE_ALIGNMENT 2	/* Every address of code is a multiple of this */
#define LOWEST_ERROR 0x400	/* Where an error that code returns can be. Those of TRAP #12 are in the ROM's memory */

typedef unsigned short code_error_number;	/* What comes before the text of an error that code returns */

/* Enters code with the twelve values, in registers D0 to D7 and A2 to A5.
   Returns whether V was set at the end, and *result is what was in D0. */
int enter_code(const unsigned int registers[12], unsigned int address, unsigned int *result);

#endif
