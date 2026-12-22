/*
 * kernel.h - the part of RISC OS's C library kernel that Brandy uses, for the CoPro ROM
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef KERNEL_H
#define KERNEL_H

typedef struct
{
	int errnum;
	char errmess[252];
} _kernel_oserror;

typedef struct
{
	int r[10];
} _kernel_swi_regs;

#define _kernel_ERROR (-2)

_kernel_oserror *_kernel_swi(int number, _kernel_swi_regs *in, _kernel_swi_regs *out);
_kernel_oserror *_kernel_swi_c(int number, _kernel_swi_regs *in, _kernel_swi_regs *out, int *carry);
_kernel_oserror *_kernel_last_oserror(void);
int _kernel_osbyte(int a, int x, int y);	/* Gives X, with Y in bits 8 to 15 and carry in bit 16 */
int _kernel_osword(int a, int *block);
int _kernel_oscli(const char *command);
int _kernel_oswrch(int c);
int _kernel_osrdch(void);
int _kernel_osbget(unsigned int handle);	/* Gives -1 at the end of the file */
int _kernel_osargs(int a, unsigned int handle, int value);
int _kernel_osfind(int mode, const char *name);

/* For Brandy's few changes that go beyond RISC OS */
void tube_poll_escape(void);
void tube_acknowledge_escape(void);
void tube_catch_exceptions(void);	/* Makes a division by 0 BASIC's error */
int tube_read_clock(char *text);	/* Gives the length of TIME$, or 0 if the host has no clock */

#endif
