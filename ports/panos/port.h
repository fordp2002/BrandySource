/*
 * port.h - what the files that join Panos to the CoPro ROM share
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * Panos is Acorn's operating system for the 32016 Second Processor, written again in C by drdpj. Its source is
 * compiled as it is. The files here take the place of its own imitation of a BBC Micro, its disc drivers and its
 * interpreter of 32016 code: we have a real BBC, and programs are to be compiled for the co-processor.
 */

#ifndef PORT_H
#define PORT_H

#include "mosapi.h"
#include "panos/machine.h"

extern const mos_api *mos;

/* The lowest address of the stack, which start.c sets. The heap stays below it. */
extern address_t stack_bottom;

/* machine.c */

/* Keeps the host's error, for Panos to show, and returns its number with a minus sign, as Panos's filing systems do */
result_t keep_error(const mos_error *error);

/* Tells Panos if Escape has been pressed */
void look_for_escape(void);

/* Sets the BBC's clock from the date and time that a Master keeps, if nobody has set it yet */
void start_clock(void);

/* The CPU's exceptions, for the ROM's on_exception */
void handle_exception(const mos_error *error);

/* programs.c */

/* Gives an exception to the program that is running, which may not return. If there is none, this does nothing. */
void tell_program(const mos_error *error);

/* Changes an address inside the program that is running to the one it was linked for. Others stay as they are. */
address_t address_in_program(address_t address);

/* filing.c: gives Panos the BBC's ADFS as its device "adfs:" */
result_t start_filing(void);

#endif
