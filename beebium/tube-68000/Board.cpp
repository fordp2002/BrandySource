/*
 * Board.cpp - a 68000, 68010 or 68020 and its memory, as on hoglet's CoPro6502 FPGA board
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "Board.hpp"

using moira::u16;
using moira::u32;
using moira::u8;

static const int TUBE_BANK = 6;		/* Which 64 KB of the top half megabyte */
static const int ROM_BANK = 7;

static moira::CPUModel model_named(const std::string &cpu)
{
	if (cpu == "68020")
	{
		return moira::CPUModel::M68020;
	}
	return cpu == "68010" ? moira::CPUModel::M68010 : moira::CPUModel::M68000;
}

/* A 68020 has 32 bits of address */
static uint32_t address_lines(const Settings &settings)
{
	if (settings.cpu == "68020")
	{
		return 0xFFFFFFFF;
	}
	return settings.ram == 16 ? 0xFFFFFF : 0x3FFFFF;
}

/* As the FPGA board does, 1 and 4 MB drop all but 22 bits of an address. 16 MB needs the 68000's 24. */
Board::Board(const Settings &settings, TubePort &tube)
	: tube_(tube),
	ram_(size_t(settings.ram) << 20),
	rom_(0x4000, 0xFF),
	has_vbr_(settings.cpu != "68000"),
	has_cache_(settings.cpu == "68020"),
	address_mask_(address_lines(settings)),
	top_(address_mask_ & 0xFFF80000)
{
	setModel(model_named(settings.cpu));
}

bool Board::rom_size_is_good(size_t size)
{
	return size == 0x4000 || size == 0x8000 || size == 0x10000;
}

void Board::set_rom(std::vector<uint8_t> image)
{
	rom_ = std::move(image);
}

/* Also begins the time again from where it was, so what the reset takes is still to be paid for */
void Board::restart()
{
	booting_ = true;
	limit_ = INT64_MAX;
	reset();
	sample_interrupts();
}

void Board::sample_interrupts()
{
	setIPL((tube_.irq() ? 2 : 0) | (tube_.nmi() ? 5 : 0));
}

bool Board::interrupt_is_next() const
{
	return !isHalted() && (reg.ipl > reg.sr.ipl || (reg.ipl == 7 && !nmiTaken));
}

bool Board::step(int64_t limit)
{
	const uint32_t pc = reg.pc0;
	const int64_t start = clock;
	TubeUse &use = tube_uses_[(pc >> 1) & 0xFF];
	if (use.pc == pc && start + use.delay > limit && !(flags & (moira::State::HALTED | moira::State::STOPPED))
		&& !interrupt_is_next())
	{
		return false;
	}

	/* An instruction that must wait is undone. Before it uses the Tube it can only have changed
	   these, and memory, where it will write the same again. */
	const moira::Registers old_reg = reg;
	const moira::PrefetchQueue old_queue = queue;
	const auto old_budget = budget;
	const int old_flags = flags;
	const int old_loop_delay = loopModeDelay;
	const u16 old_read_buffer = readBuffer;
	const u16 old_write_buffer = writeBuffer;
	const u8 old_ipl = ipl;
	const u8 old_fcl = fcl;
	const u8 old_fc_source = fcSource;
	const bool old_nmi_taken = nmiTaken;
	limit_ = limit;
	used_tube_ = false;
	operand_size_ = 0;
	accesses_.clear();
	bool done = true;
	try
	{
		execute();
	}
	catch (const MustWait &)
	{
		clock = start;
		reg = old_reg;
		queue = old_queue;
		budget = old_budget;
		flags = old_flags;
		loopModeDelay = old_loop_delay;
		readBuffer = old_read_buffer;
		writeBuffer = old_write_buffer;
		ipl = old_ipl;
		fcl = old_fcl;
		fcSource = old_fc_source;
		nmiTaken = old_nmi_taken;
		done = false;
	}
	if (used_tube_ || !done)
	{
		use.pc = pc;
		use.delay = tube_time_ - start;
	}
	if (done && watch_ != nullptr)
	{
		for (const Access &access : accesses_)
		{
			watch_->data_access(access.address, access.value, access.is_write, pc);
		}
	}
	return done;
}

/* An instruction may use the Tube more than once. Only the first use can wait, as the BBC has
   already seen it. */
void Board::check_tube_time() const
{
	if (!used_tube_)
	{
		tube_time_ = clock;
		if (clock > limit_)
		{
			throw MustWait();
		}
		used_tube_ = true;
	}
}

uint8_t Board::read_tube(uint32_t address) const
{
	check_tube_time();
	const uint8_t value = tube_.read(address & 7);
	const_cast<Board *>(this)->sample_interrupts();
	return value;
}

void Board::write_tube(uint32_t address, uint8_t value) const
{
	check_tube_time();
	tube_.write(address & 7, value);
	const_cast<Board *>(this)->sample_interrupts();
}

/* Moira's own accesses, as when it fetches instructions, are not of interest: only an operand's */
void Board::note(uint32_t address, uint8_t value, bool is_write) const
{
	if (((address - operand_) & address_mask_) < operand_size_)
	{
		accesses_.push_back({address, value, is_write});
	}
}

void Board::willAccessBus(u32 address, moira::Size size, bool)
{
	operand_ = address & address_mask_;
	operand_size_ = uint32_t(size);
}

u8 Board::read8(u32 address) const
{
	address &= address_mask_;
	uint8_t value;
	if (peeking_)
	{
		value = peek(address);
	}
	else if (is_top(address))
	{
		booting_ = false;
		const int bank = (address >> 16) & 7;
		value = bank == TUBE_BANK ? read_tube(address) : peek(address);
	}
	else
	{
		value = is_rom_at_0(address) ? rom_[address & (rom_.size() - 1)] : ram_[address & (ram_.size() - 1)];
	}
	if (watch_ != nullptr)
	{
		note(address, value, false);
	}
	return value;
}

/* The memory of a 68020 is 32 bits wide. It asks each device for its width, and does the rest. */
u8 Board::dsack(u32 address) const
{
	const bool is_tube = is_top(address) && ((address >> 16) & 7) == TUBE_BANK;
	return is_tube ? moira::DSACK_8 : moira::DSACK_32;
}

/* The Tube has eight data lines and is on both halves of a 68000's 16, so a word is one access, to
   the register with the even number, and has its byte twice. A 68020 makes two accesses. Its words can be at odd
   addresses. */
u16 Board::read16(u32 address) const
{
	address &= address_mask_;
	if (!peeking_ && watch_ == nullptr && !is_top(address) && !is_rom_at_0(address))
	{
		return u16(ram_[address & (ram_.size() - 1)] << 8 | ram_[(address + 1) & (ram_.size() - 1)]);
	}
	const uint8_t high = read8(address);
	const bool is_once = !has_cache_ && is_top(address) && ((address >> 16) & 7) == TUBE_BANK;
	return u16(high << 8 | (is_once ? high : read8(address + 1)));
}

u32 Board::read32(u32 address) const
{
	return u32(read16(address)) << 16 | read16(address + 2);
}

/* For Moira's looks at instructions that are not the CPU's */
u16 Board::read16Dasm(u32 address) const
{
	return u16(peek(address) << 8 | peek(address + 1));
}

void Board::write8(u32 address, u8 value) const
{
	address &= address_mask_;
	const int bank = is_top(address) ? (address >> 16) & 7 : 0;
	if (is_top(address))
	{
		booting_ = false;
	}
	if (bank == TUBE_BANK)
	{
		write_tube(address, value);
	}
	else if (bank != ROM_BANK && !is_rom_at_0(address))
	{
		ram_[address & (ram_.size() - 1)] = value;
	}
	if (watch_ != nullptr)
	{
		note(address, value, true);
	}
}

void Board::write16(u32 address, u16 value) const
{
	address &= address_mask_;
	write8(address, u8(value >> 8));
	if (has_cache_ || !is_top(address) || ((address >> 16) & 7) != TUBE_BANK)
	{
		write8(address + 1, u8(value));
	}
}

void Board::write32(u32 address, u32 value) const
{
	write16(address, u16(value >> 16));
	write16(address + 2, u16(value));
}

uint8_t Board::peek(uint32_t address) const
{
	address &= address_mask_;
	const int bank = is_top(address) ? (address >> 16) & 7 : 0;
	if (bank == TUBE_BANK)
	{
		return tube_.peek(address & 7);
	}
	if (bank == ROM_BANK || is_rom_at_0(address))
	{
		return rom_[address & (rom_.size() - 1)];
	}
	return ram_[address & (ram_.size() - 1)];
}

bool Board::poke(uint32_t address, uint8_t value)
{
	address &= address_mask_;
	const int bank = is_top(address) ? (address >> 16) & 7 : 0;
	if (bank == TUBE_BANK || bank == ROM_BANK || is_rom_at_0(address))
	{
		return false;
	}
	write_ram(address, value);
	return true;
}

void Board::write_ram(uint32_t address, uint8_t value)
{
	ram_[address & (ram_.size() - 1)] = value;
	iCache.flush();		/* It may be an instruction */
}

uint32_t Board::region_base(int bank) const
{
	return top_ | uint32_t(bank) << 16;
}

/* The CPU has already fetched the next words, so they are fetched again */
void Board::move_pc(uint32_t address)
{
	const int64_t start = clock;
	flags &= ~moira::State::LOOPING;	/* A 68010 may have been in a loop that it had not to fetch again */
	peeking_ = true;
	jump(address);
	peeking_ = false;
	clock = start;
}

void Board::set_watch(DataWatch *watch)
{
	watch_ = watch;
}
