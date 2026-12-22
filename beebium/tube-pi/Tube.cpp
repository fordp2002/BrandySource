/*
 * Tube.cpp - connects the emulated Raspberry Pi to Beebium's Tube socket
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "Tube.hpp"

/* Starting and stopping Unicorn takes a while, so it runs for this many of the BBC's cycles at a time. That is
   no matter to the BBC, as whatever it does at the Tube is done at once. */
static const uint64_t SLICE = 32;

Tube::Tube(const Settings &settings, const std::vector<uint8_t> &kernel)
	: pi_(settings, kernel),
	instructions_per_cycle_(settings.speed / 2)
{
}

uint8_t Tube::host_peek(uint8_t offset) const
{
	return pi_.tube_register(offset & 7);
}

uint8_t Tube::host_read(uint8_t offset)
{
	const uint8_t value = host_peek(offset);
	pi_.tube_used(offset & 7, false, value);
	was_used_ = true;
	return value;
}

void Tube::host_write(uint8_t offset, uint8_t value)
{
	pi_.tube_used(offset & 7, true, value);
	was_used_ = true;
}

/* The Pi is not connected to the BBC's interrupt line */
bool Tube::hirq() const
{
	return false;
}

/* Beebium resets the Tube and then the co-processor, but here they are one */
void Tube::reset()
{
	if (was_used_)
	{
		pi_.reset();
		was_used_ = false;
	}
	is_first_call_ = true;
}

void Tube::run_until(uint64_t host_cycle)
{
	if (is_first_call_ || paused_)
	{
		is_first_call_ = false;
		time_ = host_cycle;
		return;
	}
	if (host_cycle >= time_ + SLICE)
	{
		pi_.run(int64_t(host_cycle - time_) * instructions_per_cycle_);
		time_ = host_cycle;
	}
}

void Tube::pause()
{
	paused_ = true;
}

void Tube::resume()
{
	paused_ = false;
}

bool Tube::is_paused() const
{
	return paused_;
}

/* This is only to be shown */
beebium::BoardTiming Tube::board_timing() const
{
	return {{uint32_t(instructions_per_cycle_), 1}, 1, 1, 0, 1};
}
