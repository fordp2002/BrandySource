/*
 * Tube.cpp - runs the 68000 in step with the BBC, through Beebium's Tube
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 *
 * Copyright 2026 Simon Ellwood
 * Copyright 2026 James Sargent <acheton1984@letterboxes.org>
 *
 * This file is part of BrandySource's 68000 co-processor, a plugin for Beebium.
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details. You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * Partly modelled on James Sargent's AESulator, Beebium's ARM Evaluation System.
 *
 * Beebium runs the BBC, and every few of its cycles, and before each time it uses the Tube, calls
 * run_until(). The 68000 then catches up. It runs whole instructions, so it may go past the time
 * given, and has that much less to do next time. But it must not use the Tube past that time, or
 * the BBC would see what had not happened yet. Such an instruction waits for the next call: see
 * Board::step().
 */

#include "Tube.hpp"

#include <numeric>

/* The BBC's clock is 2,000 kHz. Beebium uses the rest of this only to show the clock's speed. */
beebium::BoardTiming Tube::timing(int khz)
{
	const int common = std::gcd(khz, 2000);
	return {{uint32_t(khz / common), uint32_t(2000 / common)}, 1, 1, 0, 1};
}

Tube::Tube(const Settings &settings, beebium::TubeUla &ula)
	: clock_khz_(settings.clock),
	ula_(ula),
	board_(settings, *this),
	clock_(timing(settings.clock).ticks_per_host_cycle)
{
}

beebium::BoardTiming Tube::board_timing() const
{
	return timing(clock_khz_);
}

void Tube::reset()
{
	due_ = board_.time();
	board_.restart();
	clock_.rebase();
	was_held_ = false;
	asked_ = false;
	count_event();
}

/* The BBC can hold the co-processor in reset with the Tube's P flag. It starts again at the end. */
bool Tube::held_in_reset()
{
	const bool held = ula_.coprocessor_reset_active();
	if (was_held_ && !held)
	{
		due_ = board_.time();
		board_.restart();
		asked_ = false;
		count_event();
	}
	was_held_ = held;
	return held;
}

void Tube::run_until(uint64_t host_cycle)
{
	const uint64_t more = clock_.cycles_due(host_cycle);
	if (held_in_reset() || paused_)
	{
		return;
	}
	due_ += int64_t(more);
	board_.sample_interrupts();
	while (board_.time() < due_)
	{
		if (stops_ != nullptr && !asked_ && !board_.interrupt_is_next())
		{
			asked_ = true;
			stops_->before_instruction(board_.getPC0());
			if (paused_)
			{
				break;
			}
		}
		if (!board_.step(due_))
		{
			return;
		}
		asked_ = false;
		instructions_++;
		if (paused_)
		{
			break;
		}
	}
	/* Time that passes while the CPU is stopped is lost */
	if (paused_)
	{
		asked_ = false;
		if (due_ > board_.time())
		{
			due_ = board_.time();
		}
	}
}

/* The time that this takes is ahead of the BBC's, and is made up when they run again */
uint64_t Tube::step_one()
{
	if (ula_.coprocessor_reset_active())
	{
		count_event();
		return 0;
	}
	const int64_t before = board_.time();
	board_.sample_interrupts();
	board_.step(INT64_MAX);
	asked_ = false;
	instructions_++;
	return uint64_t(board_.time() - before);
}

void Tube::pause()
{
	count_event();
	paused_ = true;
}

void Tube::resume()
{
	count_event();
	paused_ = false;
}

bool Tube::is_paused() const
{
	return paused_;
}

uint8_t Tube::read(int reg)
{
	return ula_.coprocessor_read(uint8_t(reg));
}

void Tube::write(int reg, uint8_t value)
{
	ula_.coprocessor_write(uint8_t(reg), value);
}

uint8_t Tube::peek(int reg) const
{
	return ula_.coprocessor_peek(uint8_t(reg));
}

bool Tube::irq() const
{
	return ula_.pirq();
}

bool Tube::nmi() const
{
	return ula_.pnmi_level();
}

void Tube::set_stops(Stops *stops)
{
	stops_ = stops;
	asked_ = false;
}

void Tube::count_event()
{
	events_++;
}

uint64_t Tube::sequence() const
{
	return instructions_ + events_;
}
