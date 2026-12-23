/*
 * Board.hpp - one of the 68000 family and its memory, as on hoglet's CoPro6502 FPGA board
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
 * The CPU is Moira. The board has RAM from address 0, and the Tube and the ROM near the top. After a
 * reset the ROM is also at 0, until the first access to the top half megabyte. docs/PLAN-68000.md
 * has the map. Nothing here needs Beebium: the Tube is reached through TubePort.
 */

#pragma once

#include "FpuTime.hpp"
#include "Moira.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct Settings
{
	std::string cpu = "68000";	/* Or 68010, 68020 or 68030 */
	int clock = 8000;	/* kHz: one of those in Clock.hpp */
	bool fpu = false;	/* A 68882, for a 68020 or 68030 */
	int ram = 4;		/* MB: 1, 4 or 16 */
	std::string rom;	/* The path of its file */
};

/* The Tube chip as the board sees it: registers 0 to 7, and its two interrupt lines */
class TubePort
{
public:
	virtual ~TubePort() = default;
	virtual uint8_t read(int reg) = 0;
	virtual void write(int reg, uint8_t value) = 0;
	virtual uint8_t peek(int reg) const = 0;	/* Changes nothing */
	virtual bool irq() const = 0;
	virtual bool nmi() const = 0;
};

/* Told of the bytes that an instruction read and wrote, for the debugger */
class DataWatch
{
public:
	virtual ~DataWatch() = default;
	virtual void data_access(uint32_t address, uint8_t value, bool is_write, uint32_t pc) = 0;
};

class Board : public moira::Moira
{
public:
	Board(const Settings &settings, TubePort &tube);

	/* The size must be 16, 32 or 64 KB. A smaller one than 64 KB repeats. */
	static bool rom_size_is_good(size_t size);
	void set_rom(std::vector<uint8_t> image);

	/* The RAM keeps its contents */
	void restart();

	/* Runs one instruction, or takes an interrupt. Returns false, with nothing changed, if the
	   instruction's first use of the Tube would be after the time given: it must wait. */
	bool step(int64_t limit);

	/* Whether step() would take an interrupt and not run the instruction at the PC */
	bool interrupt_is_next() const;

	/* Puts the Tube's interrupt lines on the CPU's: 2 for IRQ, 5 for NMI, 7 for both */
	void sample_interrupts();

	int64_t time() const
	{
		return clock;
	}

	/* For the debugger. These change nothing else and take no time. */
	uint8_t peek(uint32_t address) const;
	bool poke(uint32_t address, uint8_t value);	/* false where there is no RAM */
	void write_ram(uint32_t address, uint8_t value);	/* Even where the ROM is over it */
	uint32_t region_base(int bank) const;	/* 6 for the Tube, 7 for the ROM */
	void move_pc(uint32_t address);
	void set_watch(DataWatch *watch);

	std::vector<uint8_t> &ram()
	{
		return ram_;
	}
	size_t rom_size() const
	{
		return rom_.size();
	}
	/* Whether it has the registers that came with the 68010, and with the 68020 */
	bool has_vbr() const
	{
		return has_vbr_;
	}
	bool has_cache() const
	{
		return has_cache_;
	}
	bool has_fpu() const
	{
		return has_fpu_;
	}
	bool booting() const
	{
		return booting_;
	}
	uint32_t address_mask() const
	{
		return address_mask_;
	}

private:
	/* Thrown out of an instruction that must wait. Moira catches only its own exceptions. */
	struct MustWait
	{
	};

	/* How long after its start each of the last instructions to do so used the Tube. An instruction
	   that waits for the Tube is usually in a loop, so this saves starting it only to give up. */
	struct TubeUse
	{
		uint32_t pc = 1;	/* Odd, so not any instruction's */
		int64_t delay = 0;
	};

	struct Access
	{
		uint32_t address;
		uint8_t value;
		bool is_write;
	};

	bool is_top(uint32_t address) const
	{
		return (address & top_) == top_;
	}
	bool is_rom_at_0(uint32_t address) const
	{
		return booting_ && address < 0x10000;
	}
	void add_fpu_time(uint32_t pc, uint16_t opcode, uint16_t extension, int64_t start);
	void check_tube_time() const;
	uint8_t read_tube(uint32_t address) const;
	void write_tube(uint32_t address, uint8_t value) const;
	void note(uint32_t address, uint8_t value, bool is_write) const;

	moira::u8 read8(moira::u32 address) const override;
	moira::u16 read16(moira::u32 address) const override;
	moira::u32 read32(moira::u32 address) const override;
	moira::u16 read16Dasm(moira::u32 address) const override;
	void write8(moira::u32 address, moira::u8 value) const override;
	void write16(moira::u32 address, moira::u16 value) const override;
	void write32(moira::u32 address, moira::u32 value) const override;
	moira::u8 dsack(moira::u32 address) const override;
	bool ciin(moira::u32 address) const override;
	void willAccessBus(moira::u32 address, moira::Size size, bool is_write) override;

	TubePort &tube_;
	/* Moira's functions that read and write memory are const, so what they change is mutable */
	mutable std::vector<uint8_t> ram_;
	std::vector<uint8_t> rom_;
	bool has_vbr_;
	bool has_cache_;
	bool has_fpu_;
	uint32_t address_mask_;
	uint32_t top_;			/* The bits that are 1 in the addresses of the top half megabyte */
	mutable bool booting_ = true;
	bool peeking_ = false;		/* Reads are the debugger's */

	FpuTime fpu_time_;
	int64_t limit_ = 0;
	mutable bool used_tube_ = false;
	mutable int64_t tube_time_ = 0;
	std::array<TubeUse, 256> tube_uses_;

	DataWatch *watch_ = nullptr;
	uint32_t operand_ = 0;		/* What the instruction said it will read or write next */
	uint32_t operand_size_ = 0;
	mutable std::vector<Access> accesses_;
};
