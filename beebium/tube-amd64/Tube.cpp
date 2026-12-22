/*
 * Tube.cpp - keeps the PC's CPU in step with the BBC, through Beebium's Tube
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Beebium runs the BBC, and every few of its cycles, and before each time it uses the Tube, calls
 * run_until(). An emulated co-processor then runs as many cycles as are due. A real CPU cannot be made to do
 * that. So:
 *
 * - The CPU uses the Tube only here, at a time of the BBC's that is known, and never past the time given.
 * - After it has used the Tube, or while an interrupt waits for it, the BBC waits a little for it. So what
 *   it does between one use of the Tube and the next seems to take it no time.
 * - If it does not use the Tube soon it is calculating, and the BBC goes on. Both then run in real time.
 * - A CPU that reads the same status again and again is only waiting. It gets no answer until the
 *   status changes, so it does not keep the PC busy.
 */

#include "Tube.hpp"

#include <algorithm>

static const uint64_t ACCESS_TIME = 1;		/* A use of the Tube, in the BBC's cycles */
static const uint64_t LONGEST_POLL = 2000;	/* The longest that a status is held back, a millisecond */
/* How long the BBC waits for the CPU, in nanoseconds of real time. In a transfer, which registers 3 and 4 are
   for, and in an interrupt, the BBC would lose bytes if the PC gave its time to another program. */
static const int64_t SHORT_WAIT = 200'000;
static const int64_t LONG_WAIT = 100'000'000;
static const int FIRST_TRANSFER_REGISTER = 4;

beebium::BoardTiming Tube::timing()
{
	return {{1, 1}, 1, 1, 0, 1};
}

Tube::Tube(const Settings &settings, const std::vector<uint8_t> &rom, beebium::TubeUla &ula)
	: ula_(ula),
	board_(settings, rom)
{
}

beebium::BoardTiming Tube::board_timing() const
{
	return timing();
}

/* The next run_until() may be given an earlier time than the last, or a later one. Its time is the new start,
   and nothing is due before it. */
void Tube::reset()
{
	board_.reset();
	is_first_call_ = true;
	last_status_ = -1;
	nmi_line_ = false;
	irq_line_ = false;
	wait_ = 0;
	was_interrupted_ = false;
	was_held_ = false;
	board_.set_irq(false);
	board_.go(Board::HELD);
}

/* The BBC can hold the co-processor in reset with the Tube's P flag. It starts again at the end. */
bool Tube::held_in_reset()
{
	const bool held = ula_.coprocessor_reset_active();
	if (held && !was_held_)
	{
		board_.stop(Board::HELD);
	}
	if (was_held_ && !held)
	{
		reset();
	}
	was_held_ = held;
	return held;
}

void Tube::sample_interrupts()
{
	const bool irq = ula_.pirq();
	const bool nmi = ula_.pnmi_level();
	if (irq && !irq_line_)
	{
		wait_ = LONG_WAIT;
		was_interrupted_ = true;
	}
	irq_line_ = irq;
	board_.set_irq(irq);
	if (nmi && !nmi_line_)
	{
		wait_ = LONG_WAIT;
		was_interrupted_ = true;
		board_.nmi();
	}
	nmi_line_ = nmi;
}

bool Tube::is_idle_poll(const Board::Access &access) const
{
	return !access.is_write && access.reg == last_status_ && !was_interrupted_
		&& ula_.coprocessor_peek(uint8_t(access.reg)) == last_value_ && last_call_ - served_at_ < LONGEST_POLL;
}

void Tube::serve(const Board::Access &access)
{
	uint8_t value = access.value;
	last_status_ = -1;
	if (access.is_write)
	{
		ula_.coprocessor_write(uint8_t(access.reg), value);
	}
	else
	{
		value = ula_.coprocessor_read(uint8_t(access.reg));
		if ((access.reg & 1) == 0)
		{
			last_status_ = access.reg;
			last_value_ = value;
		}
	}
	was_interrupted_ = false;
	served_at_ = time_;
	time_ += ACCESS_TIME;
	sample_interrupts();	/* Before the CPU goes on, as this may have ended one */
	wait_ = access.reg >= FIRST_TRANSFER_REGISTER || irq_line_ || nmi_line_ ? LONG_WAIT : SHORT_WAIT;
	board_.answer(value);
}

void Tube::run_until(uint64_t host_cycle)
{
	if (held_in_reset() || paused_)
	{
		last_call_ = host_cycle;
		return;
	}
	if (is_first_call_)
	{
		is_first_call_ = false;
		last_call_ = host_cycle;
		time_ = host_cycle;
		served_at_ = host_cycle;
	}
	/* What it asks for now, it asked for since the last call */
	time_ = std::max(time_, last_call_);
	last_call_ = host_cycle;
	sample_interrupts();
	while (time_ < host_cycle)
	{
		if (!board_.is_asking(wait_))
		{
			wait_ = 0;		/* It is calculating, so do not wait again until it has used the Tube */
			break;
		}
		const Board::Access access = board_.question();
		if (is_idle_poll(access))
		{
			break;
		}
		serve(access);
	}
}

void Tube::pause()
{
	paused_ = true;
	board_.stop(Board::PAUSED);
}

void Tube::resume()
{
	paused_ = false;
	board_.go(Board::PAUSED);
}

bool Tube::is_paused() const
{
	return paused_;
}
