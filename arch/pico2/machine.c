/*
 * machine.c - the part of the CoPro ROM's C that is only for the Pico 2
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "machine.h"
#include "tube.h"

#define WORD(address) (*(volatile unsigned int *)(address))
#define SIO_FIFO_STATUS WORD(0xD0000050)
#define SIO_FIFO_READ WORD(0xD0000058)
#define NVIC_SET_PENDING_1 WORD(0xE000E204)	/* Interrupts 32 to 63 */
#define NVIC_CLEAR_PENDING_1 WORD(0xE000E284)
#define FAULT_STATUS WORD(0xE000ED28)

#define CLIENT_IRQ (1 << 14)	/* 46 and 47, which nothing in the chip uses */
#define CLIENT_NMI (1 << 15)

/* What the other core sends for each use of the Tube: the state of the pins at the end of it */
#define MAIL_VALID 1
#define MAIL_REGISTER(mail) ((mail) >> 8 & 7)
#define MAIL_READ (1 << 11)
#define MAIL_NOT_RESET (1 << 12)

/* In start.s */
void leave_interrupts(void (*next)(void)) __attribute__((noreturn));
void start(void);
void held(void);

/* An odd one brings bytes from the host. From 2, there are two to each interrupt. */
static unsigned char *volatile nmi_address;
static volatile int nmi_type;

unsigned int find_memory_limit(void)
{
	return MEMORY_LIMIT;
}

unsigned int identify_cpu(unsigned int *features)
{
	*features = 0;
	return 33;
}

/* The CPU has no cache for its RAM, only instructions fetched already */
void new_code(void *address, unsigned int length)
{
	__asm__ volatile ("dsb\n\tisb" : : : "memory");
}

/* The interrupt for the other core's messages, more urgent than the client's */
void bus_interrupt(void)
{
	while (SIO_FIFO_STATUS & MAIL_VALID)
	{
		unsigned int mail = SIO_FIFO_READ;
		int line;
		if ((mail & MAIL_NOT_RESET) == 0)
		{
			ula_reset();
			leave_interrupts(start);
		}
		line = ula_host_used(MAIL_REGISTER(mail), (mail & MAIL_READ) == 0, mail);
		if (line != ULA_RUNNING)
		{
			leave_interrupts(line == ULA_HELD ? held : start);
		}
	}
}

/* The client's interrupts are started by software. One that the chip still asks for at the end of its routine
   comes again, as this is called for every change. */
void ula_interrupts(int irq, int nmi)
{
	NVIC_CLEAR_PENDING_1 = (irq ? 0 : CLIENT_IRQ) | (nmi ? 0 : CLIENT_NMI);
	NVIC_SET_PENDING_1 = (irq ? CLIENT_IRQ : 0) | (nmi ? CLIENT_NMI : 0);
}

void set_transfer(unsigned int address, int type)
{
	nmi_address = (unsigned char *)address;
	nmi_type = type;
}

void nmi_interrupt(void)
{
	unsigned char *address = nmi_address;
	int count = nmi_type >= 2 ? 2 : 1;
	while (count-- > 0)
	{
		if (nmi_type & 1)
		{
			*address++ = ula_read(5);
		}
		else
		{
			ula_write(5, *address++);
		}
	}
	nmi_address = address;
}

static void wait_for_r3(void)
{
	while ((ula_status[2] & 0x80) == 0)
	{
	}
}

void send_page(const unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		wait_for_r3();
		ula_write(5, page[n]);
	}
	wait_for_r3();
	ula_write(5, 0);
}

void receive_page(unsigned char *page)
{
	int n;
	for (n = 0; n < 256; n++)
	{
		wait_for_r3();
		page[n] = ula_read(5);
	}
}

/* Returns which of machine.h's exceptions this is, and forgets it */
int fault_kind(void)
{
	unsigned int status = FAULT_STATUS;
	FAULT_STATUS = status;
	if (status & 1 << 25)
	{
		return 1;
	}
	if (status & 1 << 24)
	{
		return 4;
	}
	if (status & 1 << 17)
	{
		return 3;
	}
	if (status & 1 << 16)
	{
		return 0;
	}
	return status & 0xFFFF ? 2 : 5;
}
