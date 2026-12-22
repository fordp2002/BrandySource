/*
 * ula.h - the Tube chip in software
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Registers are numbered 0 to 7, as the host has them from &FEE0: the status and data of R1, then of R2 and so on.
 *
 * The host's side works as in hoglet and dp111's PicoTube. bus_registers has what the host will read next from
 * each register. Whatever watches the bus answers the host from there without asking, and afterwards tells
 * ula_host_used().
 */

#ifndef ULA_H
#define ULA_H

extern volatile unsigned char bus_registers[8];
extern volatile unsigned char ula_status[4];	/* The same for the client: the status of R1 to R4 */

/* What the host has done to the co-processor's reset line */
#define ULA_RUNNING 0
#define ULA_RESTART 1	/* It has let it go */
#define ULA_HELD 2

/* For the client. Only data registers matter. */
unsigned char ula_read(int reg);
void ula_write(int reg, unsigned char value);

/* The host's reset line */
void ula_reset(void);

/* After the host has read a data register, or written to any. Returns one of the three above. */
int ula_host_used(int reg, int is_write, unsigned char value);

/* In machine.c: these are called with every change, and say whether the chip asks for each interrupt now */
void ula_interrupts(int irq, int nmi);

/* Keep the host's side from running. It can interrupt the client's, but not the other way. */
#ifdef __thumb__
#define ULA_LOCK() __asm__ volatile ("cpsid i" : : : "memory")
#define ULA_UNLOCK() __asm__ volatile ("cpsie i" : : : "memory")
#else
#define ULA_LOCK()
#define ULA_UNLOCK()
#endif

#endif
