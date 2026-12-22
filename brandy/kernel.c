/*
 * kernel.c - RISC OS system calls, turned into the CoPro ROM's calls to the BBC Micro
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * This lets Matrix Brandy's own RISC OS screen, keyboard, file and sound code run almost
 * unchanged. A call the BBC Micro has no match for gives an error.
 */

#include <string.h>
#include "crt.h"
#include "common.h"
#include "target.h"
#include "basicdefs.h"
#include "errors.h"
#include "kernel.h"
#include "swis.h"

#define CARRY 0x10000
#define VDU_PLOT 25
#define VDU_GCOL 18
#define VDU_COLOUR 17
#define VDU_VARIABLES 160		/* OSBYTE: read a VDU variable */
#define COLOURS_LESS_ONE 0x60	/* The VDU variable with the number of colours, less one */
#define READ_PALETTE 11			/* OSWORD */
#define BACKGROUND 128			/* In R3 for ColourTrans, and in a colour number for the VDU */
#define TEXT 512				/* In R3 for ColourTrans_SetColour */
#define LONGEST_LINE 254	/* What the host's line buffer holds */
#define NOT_AVAILABLE 254	/* "Bad command" */

/* The bytes that OSWORD calls 0 to 20 send to and receive from the host */
static const unsigned char send_lengths[] =
{
	0, 0, 5, 0, 5, 4, 5, 8, 14, 4, 1, 1, 5, 0, 8, 25, 16, 13, 0, 8, 128
};

static const unsigned char receive_lengths[] =
{
	0, 5, 0, 5, 0, 5, 0, 0, 0, 5, 9, 5, 0, 8, 25, 1, 13, 13, 128, 8, 128
};

typedef struct
{
	const char *name;
	int number;
} call_name;

/* What a program can name in SYS */
static const call_name call_names[] =
{
	{"OS_WriteC", OS_WriteC},
	{"OS_Write0", OS_Write0},
	{"OS_NewLine", OS_NewLine},
	{"OS_ReadC", OS_ReadC},
	{"OS_CLI", OS_CLI},
	{"OS_Byte", OS_Byte},
	{"OS_Word", OS_Word},
	{"OS_File", OS_File},
	{"OS_Args", OS_Args},
	{"OS_BGet", OS_BGet},
	{"OS_BPut", OS_BPut},
	{"OS_GBPB", OS_GBPB},
	{"OS_Find", OS_Find},
	{"OS_ReadLine", OS_ReadLine},
	{"OS_GetEnv", OS_GetEnv},
	{"OS_ReadPoint", OS_ReadPoint},
	{"OS_SWINumberFromString", OS_SWINumberFromString},
	{"OS_ReadMonotonicTime", OS_ReadMonotonicTime},
	{"OS_Plot", OS_Plot},
	{"OS_WriteN", OS_WriteN},
	{"OS_WriteI", OS_WriteI}
};

static _kernel_oserror last_error;

static _kernel_oserror *keep_error(int number, const char *message)
{
	last_error.errnum = number;
	strncpy(last_error.errmess, message, sizeof(last_error.errmess) - 1);
	return &last_error;
}

static _kernel_oserror *host_error(const mos_error *error)
{
	return error == NULL ? NULL : keep_error(error->number, error->message);
}

_kernel_oserror *_kernel_last_oserror(void)
{
	return &last_error;
}

static const mos_error *do_osword(int a, unsigned char *block)
{
	int send;
	int receive;
	if (a >= 0x80)
	{
		send = block[0];
		receive = block[1];
	}
	else if (a < (int)sizeof(send_lengths))
	{
		send = send_lengths[a];
		receive = receive_lengths[a];
	}
	else
	{
		send = 16;
		receive = 16;
	}
	return mos->osword(a, block, send, receive);
}

static const mos_error *do_osargs(int a, int handle, int *value, int *result)
{
	const mos_error *error;
	if (a == 5)
	{
		/* Whether the file is at its end: OSBYTE &7F */
		int x = handle;
		int y = 0;
		int carry;
		error = mos->osbyte(0x7F, &x, &y, &carry);
		*value = x;
		return error;
	}
	*result = a;
	return mos->osargs(result, handle, (unsigned int *)value);
}

static const mos_error *do_read_line(_kernel_swi_regs *r, int *carry)
{
	int max = r->r[1] > LONGEST_LINE ? LONGEST_LINE : r->r[1];
	int min_char = r->r[2] < ' ' ? ' ' : r->r[2];
	return mos->read_line((char *)r->r[0], max, min_char, r->r[3], &r->r[1], carry);
}

static const mos_error *do_osfile(_kernel_swi_regs *r)
{
	mos_file file;
	const mos_error *error;
	file.load = r->r[2];
	file.exec = r->r[3];
	file.start = r->r[4];
	file.end = r->r[5];
	error = mos->osfile(&r->r[0], (const char *)r->r[1], &file);
	r->r[2] = file.load;
	r->r[3] = file.exec;
	r->r[4] = file.start;
	r->r[5] = file.end;
	return error;
}

static const mos_error *do_osgbpb(_kernel_swi_regs *r, int *carry)
{
	mos_gbpb block;
	const mos_error *error;
	block.handle = r->r[1];
	block.address = r->r[2];
	block.count = r->r[3];
	block.pointer = r->r[4];
	error = mos->osgbpb(r->r[0], &block, carry);
	r->r[2] = block.address;
	r->r[3] = block.count;
	r->r[4] = block.pointer;
	return error;
}

static const mos_error *do_read_point(_kernel_swi_regs *r)
{
	unsigned char block[5];
	const mos_error *error;
	block[0] = r->r[0];
	block[1] = r->r[0] >> 8;
	block[2] = r->r[1];
	block[3] = r->r[1] >> 8;
	error = do_osword(9, block);
	r->r[2] = block[4] == 0xFF ? -1 : block[4];
	r->r[3] = 0;	/* Tint */
	r->r[4] = block[4] == 0xFF ? -1 : 0;	/* Off the screen */
	return error;
}

static void do_plot(const _kernel_swi_regs *r)
{
	mos->oswrch(VDU_PLOT);
	mos->oswrch(r->r[0] & 0xFF);
	mos->oswrch(r->r[1] & 0xFF);
	mos->oswrch((r->r[1] >> 8) & 0xFF);
	mos->oswrch(r->r[2] & 0xFF);
	mos->oswrch((r->r[2] >> 8) & 0xFF);
}

/* The colour number whose colour now is nearest to a RISC OS palette entry, &BBGGRR00 */
static int nearest_colour(unsigned int entry)
{
	int wanted = 0;
	int best = 0;
	int best_distance = 4;
	int last = COLOURS_LESS_ONE;
	int unused = 0;
	int carry;
	int n;
	for (n = 0; n < 3; n++)
	{
		if (((entry >> (8 * n + 8)) & 0xFF) >= 128)
		{
			wanted |= 1 << n;
		}
	}
	mos->osbyte(VDU_VARIABLES, &last, &unused, &carry);
	for (n = 0; n <= last; n++)
	{
		unsigned char block[5];
		int differ;
		int distance;
		block[0] = n;
		do_osword(READ_PALETTE, block);
		if (block[1] >= 8)	/* It flashes */
		{
			continue;
		}
		differ = block[1] ^ wanted;
		distance = (differ & 1) + ((differ >> 1) & 1) + ((differ >> 2) & 1);
		if (distance < best_distance)
		{
			best = n;
			best_distance = distance;
		}
	}
	return best;
}

static void set_colour(int colour, int flags, int action)
{
	if ((flags & TEXT) != 0)
	{
		mos->oswrch(VDU_COLOUR);
	}
	else
	{
		mos->oswrch(VDU_GCOL);
		mos->oswrch(action & 0xFF);
	}
	mos->oswrch((colour & 0x7F) | (flags & BACKGROUND));
}

static _kernel_oserror *find_call(_kernel_swi_regs *r)
{
	const char *name = (const char *)r->r[1];
	int x_bit = 0;
	unsigned int n;
	if (*name == 'X')
	{
		name++;
		x_bit = 0x20000;
	}
	for (n = 0; n < sizeof(call_names) / sizeof(call_names[0]); n++)
	{
		if (strcmp(name, call_names[n].name) == 0)
		{
			r->r[0] = call_names[n].number | x_bit;
			return NULL;
		}
	}
	return keep_error(NOT_AVAILABLE, "SWI name not known");
}

_kernel_oserror *_kernel_swi_c(int number, _kernel_swi_regs *in, _kernel_swi_regs *out, int *carry)
{
	_kernel_swi_regs r = *in;
	const mos_error *error = NULL;
	_kernel_oserror *result;
	int n;
	*carry = 0;
	number &= ~0x20000;	/* The X bit: errors are always returned here */
	switch (number)
	{
		case OS_WriteC:
			{
				mos->oswrch(r.r[0] & 0xFF);
			}
			break;
		case OS_Write0:
			{
				const char *s = (const char *)r.r[0];
				while (*s != '\0')
				{
					mos->oswrch(*s++);
				}
				r.r[0] = (int)(s + 1);
			}
			break;
		case OS_WriteN:
			{
				for (n = 0; n < r.r[1]; n++)
				{
					mos->oswrch(((const char *)r.r[0])[n]);
				}
			}
			break;
		case OS_NewLine:
			{
				mos->oswrch('\n');
				mos->oswrch('\r');
			}
			break;
		case OS_ReadC:
			{
				error = mos->osrdch(&r.r[0], carry);
			}
			break;
		case OS_CLI:
			{
				error = mos->oscli((const char *)r.r[0]);
			}
			break;
		case OS_Byte:
			{
				r.r[1] &= 0xFF;
				r.r[2] &= 0xFF;
				error = mos->osbyte(r.r[0] & 0xFF, &r.r[1], &r.r[2], carry);
			}
			break;
		case OS_Word:
			{
				error = do_osword(r.r[0] & 0xFF, (unsigned char *)r.r[1]);
			}
			break;
		case OS_File:
			{
				error = do_osfile(&r);
			}
			break;
		case OS_Args:
			{
				error = do_osargs(r.r[0], r.r[1], &r.r[2], &r.r[0]);
			}
			break;
		case OS_BGet:
			{
				error = mos->osbget(r.r[1], &r.r[0], carry);
			}
			break;
		case OS_BPut:
			{
				error = mos->osbput(r.r[1], r.r[0] & 0xFF);
			}
			break;
		case OS_GBPB:
			{
				error = do_osgbpb(&r, carry);
			}
			break;
		case OS_Find:
			{
				if (r.r[0] == 0)
				{
					error = mos->osfind(0, NULL, &r.r[1]);
				}
				else
				{
					error = mos->osfind(r.r[0], (const char *)r.r[1], &r.r[0]);
				}
			}
			break;
		case OS_ReadLine:
		case OS_ReadLine32:
			{
				error = do_read_line(&r, carry);
			}
			break;
		case OS_GetEnv:
			{
				r.r[0] = (int)mos->command_line;
				r.r[1] = mos->memory_limit;
			}
			break;
		case OS_ReadPoint:
			{
				error = do_read_point(&r);
			}
			break;
		case OS_ReadMonotonicTime:
			{
				unsigned char block[5];
				error = do_osword(1, block);
				r.r[0] = block[0] | (block[1] << 8) | (block[2] << 16) | (block[3] << 24);
			}
			break;
		case OS_Plot:
			{
				do_plot(&r);
			}
			break;
		case ColourTrans_ReturnGCOL:
			{
				r.r[0] = nearest_colour(r.r[0]);
			}
			break;
		case ColourTrans_SetGCOL:
			{
				r.r[0] = nearest_colour(r.r[0]);
				set_colour(r.r[0], r.r[3] & BACKGROUND, r.r[4]);
			}
			break;
		case ColourTrans_SetTextColour:
			{
				r.r[0] = nearest_colour(r.r[0]);
				set_colour(r.r[0], (r.r[3] & BACKGROUND) | TEXT, 0);
			}
			break;
		case ColourTrans_SetColour:
			{
				set_colour(r.r[0], r.r[3], r.r[4]);
			}
			break;
		case OS_SWINumberFromString:
			{
				result = find_call(&r);
				if (result != NULL)
				{
					return result;
				}
			}
			break;
		default:
			{
				if (number < OS_WriteI || number > OS_WriteI + 0xFF)
				{
					return keep_error(NOT_AVAILABLE, "Not available on this computer");
				}
				mos->oswrch(number & 0xFF);
			}
			break;
	}
	*out = r;
	return host_error(error);
}

_kernel_oserror *_kernel_swi(int number, _kernel_swi_regs *in, _kernel_swi_regs *out)
{
	int carry;
	return _kernel_swi_c(number, in, out, &carry);
}

int _kernel_osbyte(int a, int x, int y)
{
	int carry = 0;
	x &= 0xFF;
	y &= 0xFF;
	if (host_error(mos->osbyte(a, &x, &y, &carry)) != NULL)
	{
		return _kernel_ERROR;
	}
	return x | (y << 8) | (carry != 0 ? CARRY : 0);
}

int _kernel_osword(int a, int *block)
{
	return host_error(do_osword(a, (unsigned char *)block)) != NULL ? _kernel_ERROR : 0;
}

int _kernel_oscli(const char *command)
{
	return host_error(mos->oscli(command)) != NULL ? _kernel_ERROR : 0;
}

int _kernel_oswrch(int c)
{
	mos->oswrch(c & 0xFF);
	return 0;
}

int _kernel_osrdch(void)
{
	int c;
	int escape;
	return host_error(mos->osrdch(&c, &escape)) != NULL ? _kernel_ERROR : c;
}

int _kernel_osbget(unsigned int handle)
{
	int c;
	int eof;
	if (host_error(mos->osbget(handle, &c, &eof)) != NULL)
	{
		return _kernel_ERROR;
	}
	return eof ? -1 : c;
}

int _kernel_osargs(int a, unsigned int handle, int value)
{
	int result;
	return host_error(do_osargs(a, handle, &value, &result)) != NULL ? _kernel_ERROR : value;
}

int _kernel_osfind(int mode, const char *name)
{
	int handle = 0;
	return host_error(mos->osfind(mode, name, &handle)) != NULL ? _kernel_ERROR : handle;
}

/* The ROM keeps the host's Escape flag up to date, so this costs little. */
/* Brandy looks at this before every statement, so it does not call a function to do it */
static unsigned char no_escape;
volatile unsigned char *tube_escape_flag = &no_escape;

void tube_acknowledge_escape(void)
{
	(void) _kernel_osbyte(126, 0, 0);
}

/* OSWORD 14 gives the time as text on a Master, or whatever clock ROM a Model B has. */
int tube_read_clock(char *text)
{
	unsigned char block[25];
	int length = 0;
	memset(block, 0, sizeof(block));
	if (host_error(do_osword(14, block)) != NULL || block[0] < ' ')
	{
		return 0;
	}
	while (length < 24 && block[length] >= ' ')
	{
		text[length] = block[length];
		length++;
	}
	return length;
}

/* Calls of functions stop when less than this is left, as the last of them needs some: 32 KB, or 16 KB of a
   small stack. A call takes from under 200 bytes to 500 or so, if it is inside many brackets. */
int tube_stack_is_low(void)
{
	unsigned int here = (unsigned int)&here;
	unsigned int size = mos->memory_limit - (unsigned int)stack_base;
	return here < (unsigned int)stack_base + (size < 0x10000 ? 0x4000 : 0x8000);
}

/* Less than 1 MB, of which the ROM can have up to 64 KB */
static int memory_is_small(void)
{
	return mos->memory_limit - mos->memory_start < 0xF0000;
}

int tube_max_string(void)
{
	return memory_is_small() ? 0x4000 : 0x10000;
}

unsigned int tube_heap_reserve(void)
{
	return memory_is_small() ? 0x6000 : 0x10000;
}

/* Brandy does not test for integer division by 0 everywhere, as most processors stop the program.
   The ARM has no instruction to divide, and all such divisions go here. */
int __div0(void)
{
	error(ERR_DIVZERO);
	return 0;
}

/* On the 68000 a division by zero is an exception. On PiTubeDirect so is an error from the BBC which came too late
   to be the result of a call. The program cannot go on after any other. */
static void handle_exception(const mos_error *exception)
{
	if (exception->number == CPU_EXCEPTION)
	{
		return;
	}
	tube_catch_exceptions();	/* The next one too */
	if (exception->number == DIVISION_BY_ZERO)
	{
		error(ERR_DIVZERO);
	}
	else
	{
		error(ERR_CMDFAIL, host_error(exception)->errmess);
	}
}

void tube_catch_exceptions(void)
{
	tube_escape_flag = mos->escape_flag;
	mos->on_exception(handle_exception);
}
