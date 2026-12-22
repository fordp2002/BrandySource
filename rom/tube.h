/*
 * tube.h - the Tube client's internal interface
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef TUBE_H
#define TUBE_H

#include "mosapi.h"

/* What the host answers to OSCLI, and at the end of start-up */
#define TUBE_NOTHING_TO_ENTER 0
#define TUBE_ENTER_CODE 1

/* The number of the ROM's own errors: the host's "Bad command" */
#define BAD_COMMAND 254

const mos_error *rom_error(const char *message);

extern volatile unsigned char escape_flag;
extern volatile unsigned int transfer_address;

void tube_start(const char *banner, int *enter);
void tube_oswrch(int c);
const mos_error *tube_osrdch(int *c, int *escape);
const mos_error *tube_oscli(const char *command, int *enter);
const mos_error *tube_start_language(int rom, int *enter);
const mos_error *tube_osbyte(int a, int *x, int *y, int *carry);
const mos_error *tube_osword(int a, void *block, int send_length, int receive_length);
const mos_error *tube_read_line(char *buffer, int max_length, int min_char, int max_char, int *length, int *escape);
const mos_error *tube_osfile(int *a, const char *name, mos_file *block);
const mos_error *tube_osargs(int *a, int handle, unsigned int *value);
const mos_error *tube_osbget(int handle, int *byte, int *eof);
const mos_error *tube_osbput(int handle, int byte);
const mos_error *tube_osgbpb(int a, mos_gbpb *block, int *eof);
const mos_error *tube_osfind(int mode, const char *name, int *handle);

extern mos_api api;	/* In main.c */

/* In start.s */
int save_context(void);
void restart(void);
void enter_program(const mos_api *api, unsigned int address);
void set_transfer(unsigned int address, int type);
void interrupts_on(void);

/* In start.s or machine.c. They move 256 bytes through R3, which says that it has data when it is time to
   read a byte or, in the other direction, to write one. The host keeps its own time, about 10
   microseconds a byte. After the last, send_page() must send one more, which the host throws away, so
   that R3 is not left asking for data. */
void send_page(const unsigned char *page);
void receive_page(unsigned char *page);

#endif
