/*
 * Tube.hpp - connects the emulated Pico 2 to Beebium's Tube socket
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The Pico's ROM has a Tube of its own, so this takes the place of Beebium's.
 */

#pragma once

#include "Pico.hpp"

#include <beebium/tube/Coprocessor.hpp>
#include <beebium/tube/TubeHostBackend.hpp>

class Tube : public beebium::Coprocessor, public beebium::TubeHostBackend
{
public:
	Tube(const Settings &settings, const std::vector<uint8_t> &rom);

	uint8_t host_read(uint8_t offset) override;
	uint8_t host_peek(uint8_t offset) const override;
	void host_write(uint8_t offset, uint8_t value) override;
	bool hirq() const override;

	void run_until(uint64_t host_cycle) override;
	void pause() override;
	void resume() override;
	bool is_paused() const override;
	void reset() override;		/* Of both */
	beebium::BoardTiming board_timing() const override;

private:
	void catch_up();

	Pico pico_;
	int64_t cycles_per_cycle_;	/* The Pico's in each of the BBC's, half a microsecond */
	bool is_first_call_ = true;		/* Since a reset */
	bool was_used_ = false;			/* Since the last reset */
	uint64_t time_ = 0;			/* How far the Pico has run, in the BBC's cycles */
	uint64_t now_ = 0;			/* How far the BBC has */
	bool paused_ = false;
};
