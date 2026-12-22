/*
 * test.cpp - gives our ROM's Tube chip and Beebium's the same work, and compares every answer
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include <beebium/tube/TubeUla.hpp>

#include <cstdio>
#include <cstdlib>

extern "C"
{
#include "ula.h"

volatile unsigned char bus_registers[8];

static int irq;
static int nmi;

void ula_interrupts(int new_irq, int new_nmi)
{
	irq = new_irq;
	nmi = new_nmi;
}
}

static const int ROUNDS = 5'000'000;

static int step;

static void compare(const char *what, int n, int ours, int theirs)
{
	if (ours != theirs)
	{
		std::printf("Step %d: %s %d is &%02X, not &%02X\n", step, what, n, ours, theirs);
		std::exit(1);
	}
}

static unsigned int next_random()
{
	static unsigned int state = 2463534242;
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

int main()
{
	beebium::TubeUla theirs;
	bool held = false;
	ula_reset();
	for (step = 0; step < ROUNDS; step++)
	{
		const unsigned int random = next_random();
		const int reg = random >> 8 & 7;
		const unsigned char value = random >> 16;
		const int action = random >> 24 & 63;
		int line = ULA_RUNNING;
		if (random % 50021 == 0)
		{
			ula_reset();
			theirs.reset();
			held = false;
		}
		else if (action < 16)
		{
			const unsigned char ours = bus_registers[reg];
			ula_host_used(reg, 0, ours);
			compare("host read", reg, ours, theirs.host_read(reg));
		}
		else if (action < 32)
		{
			/* The flags seldom, or little else would be tested */
			if (reg != 0 || random % 7 == 0)
			{
				line = ula_host_used(reg, 1, value);
				theirs.host_write(reg, value);
				const bool now = theirs.coprocessor_reset_active();
				compare("reset line", 0, line, reg != 0 ? ULA_RUNNING : now ? ULA_HELD : held ? ULA_RESTART : ULA_RUNNING);
				held = now;
			}
		}
		else if (action < 48)
		{
			const unsigned char ours = reg & 1 ? ula_read(reg) : ula_status[reg >> 1];
			compare("client read", reg, ours, theirs.coprocessor_read(reg));
		}
		else
		{
			ula_write(reg, value);
			theirs.coprocessor_write(reg, value);
		}
		for (int n = 0; n < 8; n++)
		{
			compare("then the host's register", n, bus_registers[n], theirs.host_peek(n));
		}
		for (int n = 0; n < 4; n++)
		{
			compare("then the client's status", n + 1, ula_status[n], theirs.coprocessor_peek(2 * n));
		}
		compare("IRQ", 0, irq, theirs.pirq());
		compare("NMI", 0, nmi, theirs.pnmi_level());
	}
	std::printf("The Tube chips agree in %d steps\n", ROUNDS);
	return 0;
}
