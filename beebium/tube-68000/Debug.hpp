/*
 * Debug.hpp - Beebium's debugger's view of the 68000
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
 * Modelled on James Sargent's AESulator, Beebium's ARM Evaluation System. The interface that this
 * provides is described in Beebium's CpuDebugTarget.hpp.
 */

#pragma once

#include "Tube.hpp"

#include <beebium/extension/CpuDebugTarget.hpp>

class Debug : public beebium::CpuDebugTarget, public Stops, public DataWatch
{
public:
	explicit Debug(Tube &tube);

	const beebium::cpu::CpuDescriptor &cpu_descriptor() const override;
	uint64_t register_value(size_t index) const override;
	void set_register_value(size_t index, uint64_t value) override;
	beebium::cpu::SignalStateValue signal_state(size_t index) const override;

	uint64_t cycle_count() const override;
	uint64_t sequence() const override;
	bool is_paused() const override;
	void pause() override;
	void resume() override;
	void reset() override;
	void step() override;
	uint64_t step_instruction() override;
	void step_over_breakpoints_once() override;
	void prepare_for_step() override;
	void wait_until_idle() override;
	void with_execution_stopped(const std::function<void()> &fn) override;
	void set_execution_quiescer(std::function<void(const std::function<void()> &)> quiescer) override;

	uint8_t read(uint32_t address) override;
	uint8_t peek(uint32_t address) const override;
	bool write(uint32_t address, uint8_t value) override;
	std::vector<beebium::MemoryRegionDescriptor> get_memory_regions() const override;
	uint8_t peek_region(std::string_view name, uint32_t address) const override;
	uint8_t read_region(std::string_view name, uint32_t address) override;
	void write_region(std::string_view name, uint32_t address, uint8_t value) override;
	std::string_view machine_type() const override;

	const std::vector<beebium::BreakpointEntry> &breakpoint_entries() const override;
	void set_breakpoint_entries(std::vector<beebium::BreakpointEntry> entries) override;
	void set_breakpoint_hit_callback(BreakpointHitCallback callback) override;
	const std::vector<beebium::WatchpointEntry> &watchpoint_entries() const override;
	void set_watchpoint_entries(std::vector<beebium::WatchpointEntry> entries) override;
	void set_watchpoint_hit_callback(WatchpointHitCallback callback) override;

	void before_instruction(uint32_t pc) override;
	void data_access(uint32_t address, uint8_t value, bool is_write, uint32_t pc) override;

private:
	void attach();

	Tube &tube_;
	Board &board_;
	beebium::cpu::CpuDescriptor cpu_;
	std::function<void(const std::function<void()> &)> quiescer_;
	std::vector<beebium::BreakpointEntry> breakpoints_;
	std::vector<beebium::WatchpointEntry> watchpoints_;
	BreakpointHitCallback breakpoint_hit_;
	WatchpointHitCallback watchpoint_hit_;
	bool skip_once_ = false;	/* The breakpoints at skip_pc_ */
	uint32_t skip_pc_ = 0;
};
