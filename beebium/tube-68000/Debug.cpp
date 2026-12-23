/*
 * Debug.cpp - Beebium's debugger's view of the 68000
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
 */

#include "Debug.hpp"

#include <bit>
#include <stdexcept>

/* The registers, in the order that they are shown */
enum
{
	REGISTER_D0 = 0,
	REGISTER_A0 = 8,
	REGISTER_PC = 16,
	REGISTER_SR,
	REGISTER_USP,
	REGISTER_SSP,
	REGISTER_VBR,
	REGISTER_SFC,
	REGISTER_DFC,
	REGISTER_CACR,
	REGISTER_CAAR,
	REGISTER_FP0,
	REGISTER_FPCR = REGISTER_FP0 + 8,
	REGISTER_FPSR,
	REGISTER_FPIAR
};

static beebium::cpu::CpuDescriptor describe(const Board &board)
{
	using beebium::cpu::RegisterRole;
	beebium::cpu::CpuDescriptor cpu;
	cpu.family = "68000";
	cpu.address_bits = board.has_cache() ? 32 : 24;
	cpu.little_endian = false;
	for (int n = 0; n < 8; n++)
	{
		cpu.registers.push_back({"D" + std::to_string(n), 32, RegisterRole::None, {}});
	}
	for (int n = 0; n < 8; n++)
	{
		cpu.registers.push_back({"A" + std::to_string(n), 32, n == 7 ? RegisterRole::StackPointer : RegisterRole::None, {}});
	}
	cpu.registers.push_back({"PC", 32, RegisterRole::ProgramCounter, {}});
	cpu.registers.push_back({"SR", 16, RegisterRole::Flags,
		{"C", "V", "Z", "N", "X", "", "", "", "I0", "I1", "I2", "", board.has_cache() ? "M" : "", "S",
		board.has_cache() ? "T0" : "", board.has_cache() ? "T1" : "T"}});
	cpu.registers.push_back({"USP", 32, RegisterRole::None, {}});
	cpu.registers.push_back({"SSP", 32, RegisterRole::None, {}});
	if (board.has_vbr())
	{
		cpu.registers.push_back({"VBR", 32, RegisterRole::None, {}});
		cpu.registers.push_back({"SFC", 8, RegisterRole::None, {}});
		cpu.registers.push_back({"DFC", 8, RegisterRole::None, {}});
	}
	if (board.has_cache())
	{
		cpu.registers.push_back({"CACR", 32, RegisterRole::None, {}});
		cpu.registers.push_back({"CAAR", 32, RegisterRole::None, {}});
	}
	if (board.has_fpu())
	{
		/* They have 80 bits. These are shown, and can be set, as 64-bit numbers. */
		for (int n = 0; n < 8; n++)
		{
			cpu.registers.push_back({"FP" + std::to_string(n), 64, RegisterRole::None, {}});
		}
		cpu.registers.push_back({"FPCR", 32, RegisterRole::None, {}});
		cpu.registers.push_back({"FPSR", 32, RegisterRole::None, {}});
		cpu.registers.push_back({"FPIAR", 32, RegisterRole::None, {}});
	}
	cpu.signals = {"IRQ", "NMI"};
	return cpu;
}

Debug::Debug(Tube &tube)
	: tube_(tube),
	board_(tube.board()),
	cpu_(describe(board_))
{
}

const beebium::cpu::CpuDescriptor &Debug::cpu_descriptor() const
{
	return cpu_;
}

uint64_t Debug::register_value(size_t index) const
{
	switch (index)
	{
		case REGISTER_PC:
		{
			return board_.getPC0();
		}
		case REGISTER_SR:
		{
			return board_.getSR();
		}
		case REGISTER_USP:
		{
			return board_.getUSP();
		}
		case REGISTER_SSP:
		{
			return board_.getISP();
		}
		case REGISTER_VBR:
		{
			return board_.getVBR();
		}
		case REGISTER_SFC:
		{
			return board_.getSFC();
		}
		case REGISTER_DFC:
		{
			return board_.getDFC();
		}
		case REGISTER_CACR:
		{
			return board_.getCACR();
		}
		case REGISTER_CAAR:
		{
			return board_.getCAAR();
		}
		case REGISTER_FPCR:
		{
			return board_.fpu.getFPCR();
		}
		case REGISTER_FPSR:
		{
			return board_.fpu.getFPSR();
		}
		case REGISTER_FPIAR:
		{
			return board_.fpu.getFPIAR();
		}
		default:
		{
			break;
		}
	}
	if (index < REGISTER_A0)
	{
		return board_.getD(int(index));
	}
	if (index >= REGISTER_FP0 && index < REGISTER_FPCR)
	{
		return std::bit_cast<uint64_t>(double(board_.fpu.fpr[index - REGISTER_FP0].toLongDouble()));
	}
	return index < REGISTER_PC ? board_.getA(int(index - REGISTER_A0)) : 0;
}

void Debug::set_register_value(size_t index, uint64_t value)
{
	const uint32_t word = uint32_t(value);
	switch (index)
	{
		case REGISTER_PC:
		{
			board_.move_pc(word);
			break;
		}
		case REGISTER_SR:
		{
			board_.setSR(uint16_t(word));
			break;
		}
		case REGISTER_USP:
		{
			board_.setUSP(word);
			break;
		}
		case REGISTER_SSP:
		{
			board_.setISP(word);
			break;
		}
		case REGISTER_VBR:
		{
			board_.setVBR(word);
			break;
		}
		case REGISTER_SFC:
		{
			board_.setSFC(uint8_t(word));
			break;
		}
		case REGISTER_DFC:
		{
			board_.setDFC(uint8_t(word));
			break;
		}
		case REGISTER_CACR:
		{
			board_.setCACR(word);
			break;
		}
		case REGISTER_CAAR:
		{
			board_.setCAAR(word);
			break;
		}
		case REGISTER_FPCR:
		{
			board_.fpu.setFPCR(word);
			break;
		}
		case REGISTER_FPSR:
		{
			board_.fpu.setFPSR(word);
			break;
		}
		case REGISTER_FPIAR:
		{
			board_.fpu.setFPIAR(word);
			break;
		}
		default:
		{
			if (index < REGISTER_A0)
			{
				board_.setD(int(index), word);
			}
			else if (index < REGISTER_PC)
			{
				board_.setA(int(index - REGISTER_A0), word);
			}
			else if (index >= REGISTER_FP0 && index < REGISTER_FPCR)
			{
				board_.fpu.fpr[index - REGISTER_FP0] = moira::MFloat80::fromLongDouble(std::bit_cast<double>(value));
			}
			break;
		}
	}
	tube_.count_event();
}

/* The CPU does not say which interrupt it is in. Its mask is the interrupt's level, unless the
   handler has changed it. */
beebium::cpu::SignalStateValue Debug::signal_state(size_t index) const
{
	const int mask = (board_.getSR() >> 8) & 7;
	const int level = index == 0 ? 2 : 5;
	const bool asserted = index == 0 ? tube_.irq() : tube_.nmi();
	const bool both = tube_.irq() && tube_.nmi();
	return {asserted, asserted && ((both ? 7 : level) > mask), mask == level};
}

uint64_t Debug::cycle_count() const
{
	return uint64_t(board_.time());
}

uint64_t Debug::sequence() const
{
	return tube_.sequence();
}

bool Debug::is_paused() const
{
	return tube_.is_paused();
}

void Debug::pause()
{
	tube_.pause();
}

void Debug::resume()
{
	tube_.resume();
}

void Debug::reset()
{
	tube_.reset();
}

void Debug::step()
{
	tube_.step_one();
}

uint64_t Debug::step_instruction()
{
	return tube_.step_one();
}

/* A step runs on the thread that asked for it, so there is nothing to prepare or to wait for */
void Debug::prepare_for_step()
{
}

void Debug::wait_until_idle()
{
}

/* Otherwise the CPU would stop again at once, on the breakpoint that stopped it */
void Debug::step_over_breakpoints_once()
{
	skip_once_ = true;
	skip_pc_ = board_.getPC0();
}

void Debug::with_execution_stopped(const std::function<void()> &fn)
{
	if (quiescer_)
	{
		quiescer_(fn);
	}
	else
	{
		fn();
	}
}

void Debug::set_execution_quiescer(std::function<void(const std::function<void()> &)> quiescer)
{
	quiescer_ = std::move(quiescer);
}

uint8_t Debug::read(uint32_t address)
{
	return board_.peek(address);
}

uint8_t Debug::peek(uint32_t address) const
{
	return board_.peek(address);
}

bool Debug::write(uint32_t address, uint8_t value)
{
	if (!board_.poke(address, value))
	{
		return false;
	}
	tube_.count_event();
	return true;
}

/* After a reset the RAM is behind the ROM, until the ROM is used at its own address */
std::vector<beebium::MemoryRegionDescriptor> Debug::get_memory_regions() const
{
	using Flags = beebium::RegionFlags;
	const Flags shown = Flags::Readable | Flags::Populated;
	const Flags in_use = board_.booting() ? Flags::None : Flags::Active;
	return {
		{"ram", 0, uint32_t(board_.ram().size()), shown | Flags::Writable | in_use},
		{"tube", board_.region_base(6), 8, shown | Flags::Active},
		{"rom", board_.region_base(7), uint32_t(board_.rom_size()), shown | Flags::Active}
	};
}

uint8_t Debug::peek_region(std::string_view name, uint32_t address) const
{
	for (const beebium::MemoryRegionDescriptor &region : get_memory_regions())
	{
		if (region.name == name)
		{
			beebium::validate_region_address({region.name, region.base_address, region.size}, address);
			return name == "ram" ? board_.ram()[address] : board_.peek(address);
		}
	}
	throw std::invalid_argument("no region '" + std::string(name) + "' on the 68000");
}

uint8_t Debug::read_region(std::string_view name, uint32_t address)
{
	return peek_region(name, address);
}

void Debug::write_region(std::string_view name, uint32_t address, uint8_t value)
{
	peek_region(name, address);	/* Checks them */
	if (name != "ram")
	{
		throw std::invalid_argument("region '" + std::string(name) + "' cannot be written by the debugger");
	}
	board_.write_ram(address, value);
	tube_.count_event();
}

std::string_view Debug::machine_type() const
{
	return "Tube68000";
}

const std::vector<beebium::BreakpointEntry> &Debug::breakpoint_entries() const
{
	return breakpoints_;
}

void Debug::set_breakpoint_entries(std::vector<beebium::BreakpointEntry> entries)
{
	breakpoints_ = std::move(entries);
	attach();
}

void Debug::set_breakpoint_hit_callback(BreakpointHitCallback callback)
{
	breakpoint_hit_ = std::move(callback);
}

const std::vector<beebium::WatchpointEntry> &Debug::watchpoint_entries() const
{
	return watchpoints_;
}

void Debug::set_watchpoint_entries(std::vector<beebium::WatchpointEntry> entries)
{
	watchpoints_ = std::move(entries);
	attach();
}

void Debug::set_watchpoint_hit_callback(WatchpointHitCallback callback)
{
	watchpoint_hit_ = std::move(callback);
}

/* With nothing set, the CPU is not slowed by asking */
void Debug::attach()
{
	tube_.set_stops(breakpoints_.empty() ? nullptr : this);
	board_.set_watch(watchpoints_.empty() ? nullptr : this);
}

/* The callback counts the hit, tests any condition and pauses the CPU */
void Debug::before_instruction(uint32_t pc)
{
	if (skip_once_ && pc == skip_pc_)
	{
		skip_once_ = false;
		return;
	}
	if (!breakpoint_hit_)
	{
		return;
	}
	for (const beebium::BreakpointEntry &breakpoint : breakpoints_)
	{
		if (pc >= breakpoint.start && pc < breakpoint.end)
		{
			breakpoint_hit_(breakpoint, pc);
		}
	}
}

void Debug::data_access(uint32_t address, uint8_t value, bool is_write, uint32_t pc)
{
	if (!watchpoint_hit_)
	{
		return;
	}
	const auto kind = is_write ? beebium::WATCH_WRITE : beebium::WATCH_READ;
	for (const beebium::WatchpointEntry &watchpoint : watchpoints_)
	{
		if (address >= watchpoint.start && address < watchpoint.end && (watchpoint.type & kind))
		{
			watchpoint_hit_(watchpoint, address, value, is_write, pc);
		}
	}
}
