/*
 * Tube.hpp - runs the 68000 in step with the BBC, through Beebium's Tube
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
 * Modelled on James Sargent's AESulator, Beebium's ARM Evaluation System.
 */

#pragma once

#include "Board.hpp"

#include <beebium/tube/Coprocessor.hpp>
#include <beebium/tube/CoprocessorClock.hpp>
#include <beebium/tube/TubeUla.hpp>

#include <atomic>

/* Asked before each instruction, for the debugger's breakpoints */
class Stops
{
public:
	virtual ~Stops() = default;
	virtual void before_instruction(uint32_t pc) = 0;
};

class Tube : public beebium::Coprocessor, public TubePort
{
public:
	Tube(const Settings &settings, beebium::TubeUla &ula);

	/* Beebium's Coprocessor */
	void run_until(uint64_t host_cycle) override;
	void pause() override;
	void resume() override;
	bool is_paused() const override;
	void reset() override;
	beebium::BoardTiming board_timing() const override;

	/* The board's TubePort */
	uint8_t read(int reg) override;
	void write(int reg, uint8_t value) override;
	uint8_t peek(int reg) const override;
	bool irq() const override;
	bool nmi() const override;

	/* For the debugger. A step runs one instruction and returns the cycles that it took. */
	uint64_t step_one();
	void set_stops(Stops *stops);
	void count_event();
	uint64_t sequence() const;	/* Goes up with every instruction and event */

	Board &board()
	{
		return board_;
	}

	static beebium::BoardTiming timing(int khz);

private:
	bool held_in_reset();
	bool is_stopped_before(uint32_t pc);

	const int clock_khz_;
	beebium::TubeUla &ula_;
	Board board_;
	beebium::CoprocessorClock clock_;
	int64_t due_ = 0;		/* The CPU may run until its clock is this */
	bool was_held_ = false;
	bool asked_ = false;		/* The next instruction's breakpoints have been looked at */
	Stops *stops_ = nullptr;
	uint64_t instructions_ = 0;
	std::atomic<uint64_t> events_ = 0;	/* Atomic as the debugger has its own thread */
	std::atomic<bool> paused_ = false;
};
