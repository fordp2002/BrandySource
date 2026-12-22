/*
 * Tube.hpp - keeps the PC's CPU in step with the BBC, through Beebium's Tube
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#pragma once

#include "Board.hpp"

#include <beebium/tube/Coprocessor.hpp>
#include <beebium/tube/TubeUla.hpp>

class Tube : public beebium::Coprocessor
{
public:
	Tube(const Settings &settings, const std::vector<uint8_t> &rom, beebium::TubeUla &ula);

	void run_until(uint64_t host_cycle) override;
	void pause() override;
	void resume() override;
	bool is_paused() const override;
	void reset() override;
	beebium::BoardTiming board_timing() const override;

	static beebium::BoardTiming timing();

private:
	bool held_in_reset();
	void sample_interrupts();
	bool is_idle_poll(const Board::Access &access) const;
	void serve(const Board::Access &access);

	beebium::TubeUla &ula_;
	Board board_;
	bool is_first_call_ = true;	/* Since a reset */
	uint64_t last_call_ = 0;	/* All times are in the BBC's cycles, of half a microsecond */
	uint64_t time_ = 0;		/* When the CPU can next use the Tube */
	uint64_t served_at_ = 0;
	int last_status_ = -1;		/* The last use of the Tube, if it read a status register: which, */
	uint8_t last_value_ = 0;	/* and what that gave */
	bool nmi_line_ = false;
	bool irq_line_ = false;
	bool was_interrupted_ = false;	/* And has not used the Tube since */
	int64_t wait_ = 0;		/* How long the BBC waits for it to use the Tube, in nanoseconds of real time */
	bool was_held_ = false;
	std::atomic<bool> paused_ = false;
};
