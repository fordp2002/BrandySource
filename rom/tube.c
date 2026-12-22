/*
 * tube.c - the Tube client: operating system calls passed to the host, and the host's interrupts
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The protocol is Acorn's (Tube Application Note 004). R1 carries OSWRCH out, and Escape and
 * events in. R2 carries every other call. R3 carries bulk data, by FIQ, or without interrupts for
 * the 256-byte blocks that hard discs use. R4 announces transfers and errors.
 *
 * An error from the host can arrive at any time. If a call is waiting on R2 the host has
 * abandoned it, so the interrupt code goes back to the call's save_context(), which then returns
 * 1. If not, for instance if OSWRCH caused it, the error is kept for the next call to return.
 */

#include "tube.h"

#define TUBE_REGISTER(n) (*(volatile unsigned char *)(0x01000000 + 4 * (n)))
#define TUBE_STATUS(r) TUBE_REGISTER(2 * (r) - 2)
#define TUBE_DATA(r) TUBE_REGISTER(2 * (r) - 1)
#define DATA_AVAILABLE 0x80
#define NOT_FULL 0x40

volatile unsigned char escape_flag;
volatile unsigned int transfer_address;
unsigned int call_context[10];

static volatile unsigned char call_active;
static volatile unsigned char error_pending;
static mos_error last_error;

static void send(int reg, int byte)
{
	while ((TUBE_STATUS(reg) & NOT_FULL) == 0)
	{
	}
	TUBE_DATA(reg) = byte;
}

static int receive(int reg)
{
	while ((TUBE_STATUS(reg) & DATA_AVAILABLE) == 0)
	{
	}
	return TUBE_DATA(reg);
}

static void send_string(const char *s)
{
	while (*s != '\r' && *s != '\0')
	{
		send(2, *s++);
	}
	send(2, '\r');
}

/* Blocks go last byte first. */
static void send_block(const unsigned char *block, int length)
{
	while (length > 0)
	{
		send(2, block[--length]);
	}
}

static void receive_block(unsigned char *block, int length)
{
	while (length > 0)
	{
		block[--length] = receive(2);
	}
}

static void put_word(unsigned char *p, unsigned int value)
{
	p[0] = value;
	p[1] = value >> 8;
	p[2] = value >> 16;
	p[3] = value >> 24;
}

static unsigned int get_word(const unsigned char *p)
{
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

/* Makes an error of the ROM's own. */
const mos_error *rom_error(const char *message)
{
	static mos_error error;
	unsigned int n = 0;
	while (message[n] != '\0' && n < sizeof(error.message) - 1)
	{
		error.message[n] = message[n];
		n++;
	}
	error.message[n] = '\0';
	error.number = BAD_COMMAND;
	return &error;
}

static const mos_error *take_error(void)
{
	call_active = 0;
	error_pending = 0;
	return &last_error;
}

/* Every call on R2 is between these two. */
#define BEGIN_CALL() if (error_pending || save_context()) { return take_error(); } call_active = 1
#define END_CALL() call_active = 0; return 0

/*
 * R3 says that it has data when it is time to read a byte or, in the other direction, to write
 * one. The host keeps its own time, about 10 microseconds a byte.
 */
static void wait_for_turn(void)
{
	while ((TUBE_STATUS(3) & DATA_AVAILABLE) == 0)
	{
	}
}

static void send_page(const unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		wait_for_turn();
		TUBE_DATA(3) = page[n];
	}
	wait_for_turn();
	TUBE_DATA(3) = 0;	/* One more, which the host throws away, so that R3 is not left asking for data */
}

static void receive_page(unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		wait_for_turn();
		page[n] = TUBE_DATA(3);
	}
}

/* Called by start.s in IRQ mode. Returns 1 to abandon the call under way. */
int irq_handler(void)
{
	if (TUBE_STATUS(1) & DATA_AVAILABLE)
	{
		int flag = TUBE_DATA(1);
		if (flag & 0x80)
		{
			escape_flag = flag & 0x40;
		}
		else
		{
			/* An event: Y, X and A. Nothing handles them yet. */
			receive(1);
			receive(1);
			receive(1);
		}
	}
	else if (TUBE_STATUS(4) & DATA_AVAILABLE)
	{
		int type = TUBE_DATA(4);
		if (type & 0x80)
		{
			unsigned int n = 0;
			int c;
			receive(2);	/* Always 0 */
			last_error.number = receive(2);
			do
			{
				c = receive(2);
				last_error.message[n] = c;
				if (n < sizeof(last_error.message) - 1)
				{
					n++;
				}
			}
			while (c != 0);
			last_error.message[n] = '\0';
			error_pending = 1;
			return call_active;
		}
		receive(4);	/* Who claimed the Tube */
		if (type != 5)
		{
			unsigned int address = receive(4) << 24;
			address |= receive(4) << 16;
			address |= receive(4) << 8;
			address |= receive(4);
			if (type == 4)
			{
				transfer_address = address;
			}
			else
			{
				if (type < 4)
				{
					set_transfer(address, type);
				}
				(void) TUBE_DATA(3);	/* Empty R3 */
				(void) TUBE_DATA(3);
			}
			receive(4);	/* The host waits for this to be read, and then starts */
			if (type == 6)
			{
				send_page((const unsigned char *)address);
			}
			else if (type == 7)
			{
				receive_page((unsigned char *)address);
			}
		}
	}
	return 0;
}

/* The banner goes out by OSWRCH and ends with a 0. The host then says whether it has sent code. */
void tube_start(const char *banner, int *enter)
{
	while (*banner != '\0')
	{
		tube_oswrch(*banner++);
	}
	tube_oswrch(0);
	*enter = receive(2) == 0x80;
}

void tube_oswrch(int c)
{
	send(1, c);
}

const mos_error *tube_osrdch(int *c, int *escape)
{
	BEGIN_CALL();
	send(2, 0x00);
	*escape = receive(2) >> 7;
	*c = receive(2);
	END_CALL();
}

const mos_error *tube_oscli(const char *command, int *enter)
{
	BEGIN_CALL();
	send(2, 0x02);
	send_string(command);
	*enter = receive(2) == 0x80;
	END_CALL();
}

/* OSBYTE 142. The host answers this one as it does OSCLI. */
const mos_error *tube_start_language(int rom, int *enter)
{
	BEGIN_CALL();
	send(2, 0x06);
	send(2, rom);
	send(2, 0);
	send(2, 142);
	*enter = receive(2) == 0x80;
	END_CALL();
}

/* Not for OSBYTE 142 */
const mos_error *tube_osbyte(int a, int *x, int *y, int *carry)
{
	if (a == 130)
	{
		/* The high half of this processor's addresses. The host would give its own. */
		*x = 0;
		*y = 0;
		*carry = 0;
		return 0;
	}
	BEGIN_CALL();
	if (a < 0x80)
	{
		send(2, 0x04);
		send(2, *x);
		send(2, a);
		*x = receive(2);
	}
	else
	{
		send(2, 0x06);
		send(2, *x);
		send(2, *y);
		send(2, a);
		if (a != 0x9D)	/* Fast BPUT: the host sends no answer */
		{
			*carry = receive(2) >> 7;
			*y = receive(2);
			*x = receive(2);
		}
	}
	END_CALL();
}

const mos_error *tube_osword(int a, void *block, int send_length, int receive_length)
{
	if (a == 0)
	{
		return rom_error("Bad command");
	}
	BEGIN_CALL();
	send(2, 0x08);
	send(2, a);
	send(2, send_length);
	send_block(block, send_length);
	send(2, receive_length);
	receive_block(block, receive_length);
	END_CALL();
}

const mos_error *tube_read_line(char *buffer, int max_length, int min_char, int max_char, int *length, int *escape)
{
	int n = 0;
	BEGIN_CALL();
	send(2, 0x0A);
	send(2, max_char);
	send(2, min_char);
	send(2, max_length);
	send(2, 0x07);	/* The host's own buffer, &0700 */
	send(2, 0x00);
	*escape = receive(2) >> 7;
	if (*escape == 0)
	{
		int c;
		do
		{
			c = receive(2);
			buffer[n++] = c;
		}
		while (c != '\r');
		n--;
	}
	*length = n;
	END_CALL();
}

const mos_error *tube_osfile(int *a, const char *name, mos_file *file)
{
	unsigned char block[16];
	put_word(block, file->load);
	put_word(block + 4, file->exec);
	put_word(block + 8, file->start);
	put_word(block + 12, file->end);
	BEGIN_CALL();
	send(2, 0x14);
	send_block(block, 16);
	send_string(name);
	send(2, *a);
	*a = receive(2);
	receive_block(block, 16);
	file->load = get_word(block);
	file->exec = get_word(block + 4);
	file->start = get_word(block + 8);
	file->end = get_word(block + 12);
	END_CALL();
}

const mos_error *tube_osargs(int *a, int handle, unsigned int *value)
{
	unsigned char block[4];
	put_word(block, *value);
	BEGIN_CALL();
	send(2, 0x0C);
	send(2, handle);
	send_block(block, 4);
	send(2, *a);
	*a = receive(2);
	receive_block(block, 4);
	*value = get_word(block);
	END_CALL();
}

const mos_error *tube_osbget(int handle, int *byte, int *eof)
{
	BEGIN_CALL();
	send(2, 0x0E);
	send(2, handle);
	*eof = receive(2) >> 7;
	*byte = receive(2);
	END_CALL();
}

const mos_error *tube_osbput(int handle, int byte)
{
	BEGIN_CALL();
	send(2, 0x10);
	send(2, handle);
	send(2, byte);
	receive(2);
	END_CALL();
}

const mos_error *tube_osgbpb(int a, mos_gbpb *gbpb, int *eof)
{
	unsigned char block[13];
	block[0] = gbpb->handle;
	put_word(block + 1, gbpb->address);
	put_word(block + 5, gbpb->count);
	put_word(block + 9, gbpb->pointer);
	BEGIN_CALL();
	send(2, 0x16);
	send_block(block, 13);
	send(2, a);
	receive_block(block, 13);
	*eof = receive(2) >> 7;
	receive(2);	/* A */
	gbpb->handle = block[0];
	gbpb->address = get_word(block + 1);
	gbpb->count = get_word(block + 5);
	gbpb->pointer = get_word(block + 9);
	END_CALL();
}

const mos_error *tube_osfind(int mode, const char *name, int *handle)
{
	BEGIN_CALL();
	send(2, 0x12);
	send(2, mode);
	if (mode == 0)
	{
		send(2, *handle);
		receive(2);
	}
	else
	{
		send_string(name);
		*handle = receive(2);
	}
	END_CALL();
}
