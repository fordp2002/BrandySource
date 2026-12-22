/*
 * trap.c - the operating system calls by TRAP #12, for machine code
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The numbers and registers are those of Acorn's SWIs, with D0 to D7 for R0 to R7 and the number in A0.
 * Each is the ROM's call of the same purpose. docs/SPEC-PROGRAM-INTERFACE.md, section 9, lists them.
 */

#include "tube.h"
#include "machine.h"

#define OS_WriteC 0x00
#define OS_WriteS 0x01
#define OS_Write0 0x02
#define OS_NewLine 0x03
#define OS_ReadC 0x04
#define OS_CLI 0x05
#define OS_Byte 0x06
#define OS_Word 0x07
#define OS_File 0x08
#define OS_Args 0x09
#define OS_BGet 0x0A
#define OS_BPut 0x0B
#define OS_GBPB 0x0C
#define OS_Find 0x0D
#define OS_ReadLine 0x0E
#define OS_GetEnv 0x10
#define OS_Exit 0x11
#define OS_ReadEscapeState 0x2C
#define OS_SynchroniseCodeAreas 0x6E
#define OS_WriteI 0x100	/* Plus the character */

#define X_BIT 0x20000
#define NO_SUCH_SWI 0x1E6
#define LONGEST_LINE 254

/* What trap() returns, as the CPU's condition codes have them */
#define CARRY 1
#define OVERFLOW 2

/* The form that errors have here: a longer number than the host's */
typedef struct
{
	unsigned short number;
	char message[256];
} trap_error;

/* The bytes that OSWORD calls 0 to 20 send to and receive from the host */
static const unsigned char send_lengths[] =
{
	0, 0, 5, 0, 5, 4, 5, 8, 14, 4, 1, 1, 5, 0, 8, 25, 16, 13, 0, 8, 128
};

static const unsigned char receive_lengths[] =
{
	0, 5, 0, 5, 0, 5, 0, 0, 0, 5, 9, 5, 0, 8, 25, 1, 13, 13, 128, 8, 128
};

static const char *write_string(const char *s)
{
	while (*s != '\0')
	{
		api.oswrch(*s++);
	}
	return s + 1;
}

static const mos_error *word(int a, unsigned char *block)
{
	int send = 16;
	int receive = 16;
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
	return api.osword(a, block, send, receive);
}

static int give_error(int *d, int number, const char *message)
{
	static trap_error error;
	unsigned int n = 0;
	error.number = number;
	while (message[n] != '\0' && n < sizeof(error.message) - 1)
	{
		error.message[n] = message[n];
		n++;
	}
	error.message[n] = '\0';
	d[0] = (int)&error;
	return OVERFLOW;
}

/* Called by start.s. d is D0 to D7, which it changes, and *next the address of the instruction after the TRAP. */
int trap(int *d, unsigned int number, const char **next)
{
	const mos_error *error = 0;
	int carry = 0;
	number &= ~X_BIT;	/* Errors always come back to the program, so this makes no difference */
	switch (number)
	{
		case OS_WriteC:
			{
				api.oswrch(d[0]);
			}
			break;
		case OS_WriteS:
			{
				/* The next instruction is at an even address */
				*next = (const char *)(((unsigned int)write_string(*next) + 1) & ~1);
			}
			break;
		case OS_Write0:
			{
				d[0] = (int)write_string((const char *)d[0]);
			}
			break;
		case OS_NewLine:
			{
				api.oswrch('\n');
				api.oswrch('\r');
			}
			break;
		case OS_ReadC:
			{
				error = api.osrdch(&d[0], &carry);
			}
			break;
		case OS_CLI:
			{
				error = api.oscli((const char *)d[0]);
			}
			break;
		case OS_Byte:
			{
				error = api.osbyte(d[0] & 0xFF, &d[1], &d[2], &carry);
			}
			break;
		case OS_Word:
			{
				error = word(d[0] & 0xFF, (unsigned char *)d[1]);
			}
			break;
		case OS_File:
			{
				/* D2 to D5 are in the order of the control block */
				error = api.osfile(&d[0], (const char *)d[1], (mos_file *)&d[2]);
			}
			break;
		case OS_Args:
			{
				int a = d[0];
				error = api.osargs(&a, d[1], (unsigned int *)&d[2]);
				if (error == 0 && d[1] == 0)
				{
					d[0] = a;	/* The filing system's number */
				}
			}
			break;
		case OS_BGet:
			{
				error = api.osbget(d[1], &d[0], &carry);
			}
			break;
		case OS_BPut:
			{
				error = api.osbput(d[1], d[0]);
			}
			break;
		case OS_GBPB:
			{
				mos_gbpb block;
				block.handle = d[1];
				block.address = d[2];
				block.count = d[3];
				block.pointer = d[4];
				error = api.osgbpb(d[0], &block, &carry);
				if (error == 0)
				{
					d[2] = block.address;
					d[3] = block.count;
					d[4] = block.pointer;
				}
			}
			break;
		case OS_Find:
			{
				if (d[0] == 0)
				{
					error = api.osfind(0, 0, &d[1]);
				}
				else
				{
					error = api.osfind(d[0], (const char *)d[1], &d[0]);
				}
			}
			break;
		case OS_ReadLine:
			{
				int longest = d[1] > LONGEST_LINE ? LONGEST_LINE : d[1];
				error = api.read_line((char *)d[0], longest, d[2], d[3], &d[1], &carry);
			}
			break;
		case OS_GetEnv:
			{
				d[0] = (int)api.command_line;
				d[1] = api.memory_limit;
			}
			break;
		case OS_Exit:
			{
				api.exit();
			}
			break;
		case OS_ReadEscapeState:
			{
				carry = *api.escape_flag != 0;
			}
			break;
		case OS_SynchroniseCodeAreas:
			{
				if (d[0] & 1)
				{
					api.new_code((void *)d[1], d[2] - d[1] + 4);	/* D2 is the last word's address */
				}
				else
				{
					api.new_code(0, api.memory_limit);
				}
			}
			break;
		default:
			{
				if (number < OS_WriteI || number > OS_WriteI + 0xFF)
				{
					return give_error(d, NO_SUCH_SWI, "No such SWI");
				}
				api.oswrch(number & 0xFF);
			}
			break;
	}
	if (error != 0)
	{
		return give_error(d, error->number, error->message);
	}
	return carry ? CARRY : 0;
}
