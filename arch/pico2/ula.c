/*
 * ula.c - the Tube chip in software
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * It does what Beebium's TubeUla does, which follows measurements of real chips, and beebium/tube-pico2/test.cpp
 * compares the two. It keeps its variables when a program ends, so they are not with the ROM's others.
 *
 * bus_registers can be read at any moment, so data goes there before the status that says it has come.
 */

#include "ula.h"

#define AVAILABLE 0x80		/* In a status register: there is something to read */
#define NOT_FULL 0x40		/* and room to write */

/* The control flags, which the host sets and both sides read in R1's status */
#define IRQ_FROM_R1 0x02
#define IRQ_FROM_R4 0x04
#define NMI_FROM_R3 0x08
#define TWO_BYTES 0x10		/* R3 has two bytes each way, not one */
#define HOLD_RESET 0x20
#define CLEAR 0x40		/* Not a flag, but clears the registers */
#define SET 0x80		/* The value says which to set, not which to clear */
#define FLAGS 0x3F

#define R1_SIZE 24		/* To the host */

#ifdef __thumb__
#define KEPT __attribute__((section(".ula")))
#else
#define KEPT
#endif

/* R3, in one direction. ready stays set until both bytes have gone. */
typedef struct
{
	unsigned char data[2];
	unsigned char count;
	unsigned char ready;
} pair;

volatile unsigned char ula_status[4] KEPT;

static struct
{
	unsigned char flags;
	unsigned char host_byte;	/* The last that each side wrote anywhere. It is what an empty register gives */
	unsigned char client_byte;
	unsigned char from_host[4];	/* R1, R2 and R4. Of R3 it is not used */
	unsigned char r1[R1_SIZE];
	unsigned char r1_first;
	unsigned char r1_count;
	pair r3_in;			/* From the host */
	pair r3_out;
} ula KEPT;

/* The two status registers of R1, R2 or R4 (0, 1 or 3) with a bit of each changed */
static void host_status(int n, int clear, int set)
{
	bus_registers[2 * n] = (bus_registers[2 * n] & ~clear) | set;
}

static void client_status(int n, int clear, int set)
{
	ula_status[n] = (ula_status[n] & ~clear) | set;
}

static int threshold(void)
{
	return ula.flags & TWO_BYTES ? 2 : 1;
}

/* R3's status, and both interrupts */
static void update(void)
{
	int wanted = threshold();
	int in_ready = ula.r3_in.ready || ula.r3_in.count >= wanted;
	int action = in_ready || !ula.r3_out.ready;	/* R3 wants the client to do something */
	int out_ready = ula.r3_out.ready || ula.r3_out.count >= wanted;
	bus_registers[4] = FLAGS | (out_ready ? AVAILABLE : 0) | (ula.r3_in.ready ? 0 : NOT_FULL);
	ula_status[2] = FLAGS | (action ? AVAILABLE : 0) | (ula.r3_out.ready ? 0 : NOT_FULL);
	ula_interrupts(((ula.flags & IRQ_FROM_R1) && (ula_status[0] & AVAILABLE))
		|| ((ula.flags & IRQ_FROM_R4) && (ula_status[3] & AVAILABLE)),
		(ula.flags & NMI_FROM_R3) && action);
}

static void put(pair *to, unsigned char value)
{
	if (to->count < 2)
	{
		to->data[to->count++] = value;
		if (to->count >= threshold())
		{
			to->ready = 1;
		}
	}
}

static unsigned char take(pair *from, unsigned char otherwise)
{
	unsigned char value = otherwise;
	if (from->count > 0)
	{
		value = from->data[0];
		from->data[0] = from->data[1];
		if (--from->count == 0)
		{
			from->ready = 0;
		}
	}
	return value;
}

static void show_r3(void)
{
	bus_registers[5] = ula.r3_out.count > 0 ? ula.r3_out.data[0] : ula.client_byte;
}

static void show_flags(void)
{
	host_status(0, FLAGS, ula.flags);
	client_status(0, FLAGS, ula.flags);
}

/* All but the flags. R3 is left with one byte for the host, so that the client is not interrupted. */
static void clear_registers(void)
{
	int n;
	for (n = 0; n < 4; n++)
	{
		ula.from_host[n] = 0;
		bus_registers[2 * n] = FLAGS | NOT_FULL;
		ula_status[n] = FLAGS | NOT_FULL;
	}
	ula.r1_first = 0;
	ula.r1_count = 0;
	bus_registers[1] = ula.client_byte;
	bus_registers[3] = 0;
	bus_registers[7] = 0;
	ula.r3_in.data[0] = 0;
	ula.r3_in.data[1] = 0;
	ula.r3_in.count = 0;
	ula.r3_in.ready = 0;
	if (ula.r3_out.count == 0)
	{
		ula.r3_out.data[0] = ula.client_byte;
	}
	ula.r3_out.count = 1;
	ula.r3_out.ready = 1;
	show_r3();
	show_flags();
}

void ula_reset(void)
{
	ula.flags = 0;
	ula.host_byte = 0;
	clear_registers();
	update();
}

static int write_flags(unsigned char value)
{
	int was_held = ula.flags & HOLD_RESET;
	if (value & SET)
	{
		if (value & CLEAR)
		{
			clear_registers();
		}
		ula.flags |= value & FLAGS;
	}
	else
	{
		ula.flags &= ~(value & FLAGS);
	}
	show_flags();
	if (ula.flags & HOLD_RESET)
	{
		return ULA_HELD;
	}
	return was_held ? ULA_RESTART : ULA_RUNNING;
}

int ula_host_used(int reg, int is_write, unsigned char value)
{
	int line = ULA_RUNNING;
	int n = reg >> 1;
	if (is_write)
	{
		ula.host_byte = value;
		if (reg == 0)
		{
			line = write_flags(value);
		}
		else if (reg == 5)
		{
			put(&ula.r3_in, value);
		}
		else if (reg & 1)
		{
			ula.from_host[n] = value;
			host_status(n, NOT_FULL, 0);
			client_status(n, 0, AVAILABLE);
		}
	}
	else if (reg == 1)
	{
		if (ula.r1_count > 0)
		{
			ula.r1_first = ula.r1_first == R1_SIZE - 1 ? 0 : ula.r1_first + 1;
			ula.r1_count--;
			bus_registers[1] = ula.r1_count > 0 ? ula.r1[ula.r1_first] : ula.client_byte;
			if (ula.r1_count == 0)
			{
				host_status(0, AVAILABLE, 0);
			}
			client_status(0, 0, NOT_FULL);
		}
	}
	else if (reg == 5)
	{
		take(&ula.r3_out, 0);
		show_r3();
	}
	else if (reg & 1)
	{
		host_status(n, AVAILABLE, 0);
		client_status(n, 0, NOT_FULL);
	}
	update();
	return line;
}

unsigned char ula_read(int reg)
{
	unsigned char value;
	int n = reg >> 1;
	ULA_LOCK();
	if (reg == 5)
	{
		value = take(&ula.r3_in, ula.host_byte);
	}
	else
	{
		value = ula.from_host[n];
		client_status(n, AVAILABLE, 0);
		host_status(n, 0, NOT_FULL);
	}
	update();
	ULA_UNLOCK();
	return value;
}

void ula_write(int reg, unsigned char value)
{
	int n = reg >> 1;
	ULA_LOCK();
	ula.client_byte = value;
	if (reg == 1)
	{
		if (ula.r1_count < R1_SIZE)
		{
			int last = ula.r1_first + ula.r1_count++;
			ula.r1[last < R1_SIZE ? last : last - R1_SIZE] = value;
			if (ula.r1_count == R1_SIZE)
			{
				client_status(0, NOT_FULL, 0);
			}
		}
	}
	else if (reg == 5)
	{
		put(&ula.r3_out, value);
	}
	else if (reg & 1)
	{
		bus_registers[reg] = value;
		client_status(n, NOT_FULL, 0);
		host_status(n, 0, AVAILABLE);
	}
	/* What the host sees of the others can be the last byte written to any */
	bus_registers[1] = ula.r1_count > 0 ? ula.r1[ula.r1_first] : value;
	if (ula.r1_count > 0)
	{
		host_status(0, 0, AVAILABLE);
	}
	show_r3();
	update();
	ULA_UNLOCK();
}
