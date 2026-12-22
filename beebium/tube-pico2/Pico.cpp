/*
 * Pico.cpp - enough of a Raspberry Pi Pico 2 to run our CoPro ROM
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "Pico.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

static const uint32_t RAM = 0x20000000;
static const uint32_t RAM_SIZE = 0x82000;
static const uint32_t ROM_END = RAM + 0x4000;		/* The ROM is at the start of the RAM */
static const uint32_t TUBE_REGISTERS = 0x80000;		/* In the RAM */

/* Peripherals of the core's own, and offsets in them */
static const uint32_t SIO = 0xD0000000;
static const uint32_t FIFO_STATUS = 0x50;
static const uint32_t FIFO_READ = 0x58;
static const uint32_t SYSTEM = 0xE000E000;
static const uint32_t SET_ENABLED = 0x100;
static const uint32_t CLEAR_ENABLED = 0x180;
static const uint32_t SET_PENDING = 0x200;
static const uint32_t CLEAR_PENDING = 0x280;
static const uint32_t ACTIVE = 0x300;
static const uint32_t PRIORITIES = 0x400;
static const uint32_t VECTORS = 0xD08;
static const uint32_t FAULT_STATUS = 0xD28;
static const uint32_t COPROCESSORS = 0xD88;
static const uint32_t COPROCESSOR_4 = 3 << 8;

/* A message: the levels of the Pico's pins, as PicoTube has them */
static const uint32_t MAIL_READ = 1 << 11;
static const uint32_t MAIL_NOT_RESET = 1 << 12;
static const int BUS = 25;				/* The interrupt for one */

/* Exceptions */
static const int HARD_FAULT = 3;
static const int BUS_FAULT = 5;
static const int USAGE_FAULT = 6;
static const int SUPERVISOR_CALL = 11;
static const uint32_t PRECISE_ERROR = 1 << 9;		/* In the fault status */
static const uint32_t FETCH_ERROR = 1 << 8;
static const uint32_t UNDEFINED = 1 << 16;
static const uint32_t NOT_THUMB = 1 << 17;
static const uint32_t THUMB = 1 << 24;			/* In the program status */
static const uint32_t MISALIGNED = 1 << 9;
static const uint32_t FRAME = 32;
static const int LOWEST_PRIORITY = 256;

static const uint32_t UNICORN_RETURN = 8;		/* The end of an interrupt, by its number for that, */
static const uint32_t UNICORN_COPROCESSOR = 17;		/* and an instruction for a coprocessor */
static const int64_t BOOT_TIME = 200'000;		/* The most cycles that starting can take, */
static const int64_t MESSAGE_TIME = 200'000;		/* and a message */
static const int64_t LONGEST_LOOP = 2'000;		/* In which the ROM waits */
static const int ENTRY_CYCLES = 12;			/* For an interrupt */
static const int RETURN_CYCLES = 10;
static const int BRANCH_CYCLES = 2;			/* More, if it is taken */
static const int MOST_REPORTS = 20;

void Pico::check(uc_err error, const char *what) const
{
	if (error != UC_ERR_OK)
	{
		throw std::runtime_error(std::string("pico2: ") + what + ": " + uc_strerror(error));
	}
}

uint32_t Pico::get(int reg) const
{
	uint32_t value = 0;
	uc_reg_read(cpu_, reg, &value);
	return value;
}

void Pico::set(int reg, uint32_t value)
{
	uc_reg_write(cpu_, reg, &value);
}

uint32_t &Pico::word(uint32_t address)
{
	return *reinterpret_cast<uint32_t *>(&ram_[address - RAM]);
}

bool Pico::is_ram(uint32_t address, uint32_t size)
{
	return address >= RAM && address - RAM <= RAM_SIZE - size;
}

Pico::Pico(const Settings &settings, const std::vector<uint8_t> &rom)
	: settings_(settings),
	ram_((RAM_SIZE + 0xFFF) & ~0xFFFu),
	timings_(RAM_SIZE / 2)
{
	try
	{
		start(rom);
	}
	catch (...)
	{
		if (cpu_ != nullptr)
		{
			uc_close(cpu_);
		}
		throw;
	}
}

Pico::~Pico()
{
	uc_close(cpu_);
}

void Pico::start(const std::vector<uint8_t> &rom)
{
	uc_hook hook;
	check(uc_open(UC_ARCH_ARM, uc_mode(UC_MODE_THUMB | UC_MODE_MCLASS), &cpu_), "Unicorn did not start");
	check(uc_ctl_set_cpu_model(cpu_, UC_CPU_ARM_CORTEX_M33), "no such CPU");
	check(uc_mem_map_ptr(cpu_, RAM, ram_.size(), UC_PROT_ALL, ram_.data()), "RAM");
	check(uc_mmio_map(cpu_, SIO, 0x1000, read_sio, this, write_sio, this), "SIO");
	check(uc_mmio_map(cpu_, SYSTEM, 0x1000, read_system, this, write_system, this), "system registers");
	check(uc_hook_add(cpu_, &hook, UC_HOOK_BLOCK, reinterpret_cast<void *>(on_block), this, 1, 0), "hook");
	check(uc_hook_add(cpu_, &hook, UC_HOOK_INTR, reinterpret_cast<void *>(on_exception), this, 1, 0), "hook");
	if (settings_.check)
	{
		check(uc_hook_add(cpu_, &hook, UC_HOOK_CODE, reinterpret_cast<void *>(on_instruction), this, 1, 0), "hook");
	}
	std::memcpy(ram_.data(), rom.data(), std::min(rom.size(), ram_.size()));
	set(UC_ARM_REG_SP, word(RAM));
	set(UC_ARM_REG_PC, word(RAM + 4));
	go(BOOT_TIME);
}

/* ---- For the BBC ---- */

uint8_t Pico::tube_register(int n) const
{
	return ram_[TUBE_REGISTERS + n];
}

/* The other core says nothing about reading a status register */
void Pico::tube_used(int n, bool is_write, uint8_t value)
{
	if (is_write || n & 1)
	{
		send(MAIL_NOT_RESET | (is_write ? 0 : MAIL_READ) | uint32_t(n) << 8 | value);
	}
}

void Pico::reset()
{
	send(0);
}

/* A real Pico has finished with a message before the BBC can use the Tube again, so it takes no time */
void Pico::send(uint32_t mail)
{
	const int64_t left = left_;
	messages_.push_back(mail);
	pending_ |= uint64_t(1) << BUS;
	is_idle_ = false;
	in_message_ = true;
	go(MESSAGE_TIME);
	in_message_ = false;
	left_ = left;
	if (is_busy())
	{
		stop("it did not finish with a message");
	}
}

bool Pico::is_busy() const
{
	return !messages_.empty() || (active_ >> BUS & 1) != 0;
}

/* ---- The CPU ---- */

void Pico::stop(const std::string &why)
{
	if (!is_stopped_)
	{
		std::ostringstream text;
		text << "pico2: STOPPED: " << why << ", at &" << std::hex << get(UC_ARM_REG_PC) << ", stack &" << get(UC_ARM_REG_SP) << "\n";
		std::cerr << text.str() << std::flush;
	}
	is_stopped_ = true;
}

/* The lower, the more urgent. Only what is more urgent than this can interrupt. */
int Pico::priority_now() const
{
	if (faults_ > 0 || (get(UC_ARM_REG_PRIMASK) & 1) != 0)
	{
		return 0;
	}
	int priority = LOWEST_PRIORITY;
	for (uint64_t left = active_; left != 0; left &= left - 1)
	{
		priority = std::min<int>(priority, priorities_[__builtin_ctzll(left)]);
	}
	const uint32_t base = get(UC_ARM_REG_BASEPRI) & 0xFF;
	return base != 0 ? std::min<int>(priority, base) : priority;
}

int Pico::next_interrupt() const
{
	uint64_t waiting = pending_ & enabled_;
	if (waiting == 0)
	{
		return 0;
	}
	int best = priority_now();
	int number = 0;
	for (; waiting != 0; waiting &= waiting - 1)
	{
		const int n = __builtin_ctzll(waiting);
		if (priorities_[n] < best)
		{
			best = priorities_[n];
			number = n + 16;
		}
	}
	return number;
}

/* Puts eight registers on the stack, and goes to the exception's routine */
void Pico::enter(int number)
{
	const uint32_t status = get(UC_ARM_REG_XPSR);
	const uint32_t stack = get(UC_ARM_REG_SP);
	const uint32_t frame = (stack - FRAME) & ~7u;
	left_ -= ENTRY_CYCLES;
	if (!is_ram(frame, FRAME + 4))
	{
		stop("the stack is not in RAM");
		return;
	}
	const std::array<uint32_t, 8> registers = {
		get(UC_ARM_REG_R0), get(UC_ARM_REG_R1), get(UC_ARM_REG_R2), get(UC_ARM_REG_R3), get(UC_ARM_REG_R12),
		get(UC_ARM_REG_LR), get(UC_ARM_REG_PC) & ~1u, (status & ~MISALIGNED) | (stack & 4 ? MISALIGNED : 0)
	};
	for (uint32_t n = 0; n < 8; n++)
	{
		word(frame + 4 * n) = registers[n];
	}
	if (number >= 16)
	{
		pending_ &= ~(uint64_t(1) << (number - 16));
		active_ |= uint64_t(1) << (number - 16);
	}
	else
	{
		faults_++;
	}
	set(UC_ARM_REG_LR, (status & 0x1FF) != 0 ? 0xFFFFFFF1 : 0xFFFFFFF9);
	set(UC_ARM_REG_XPSR, THUMB);
	set(UC_ARM_REG_IPSR, uint32_t(number));
	set(UC_ARM_REG_SP, frame);
	set(UC_ARM_REG_PC, word(vectors_ + 4 * uint32_t(number)) | 1);
}

/* The other way. kind says whether it was in thread mode before. */
void Pico::leave(uint32_t kind)
{
	const uint32_t number = get(UC_ARM_REG_IPSR);
	const uint32_t frame = get(UC_ARM_REG_SP);
	left_ -= RETURN_CYCLES;
	if (!is_ram(frame, FRAME + 4))
	{
		stop("the end of an interrupt, with the stack not in RAM");
		return;
	}
	if (number >= 16)
	{
		active_ &= ~(uint64_t(1) << (number - 16));
	}
	else
	{
		faults_--;
	}
	const uint32_t status = word(frame + 28);
	const uint32_t before = status & 0x1FF;
	if (((kind & 8) != 0) != (before == 0) || (before >= 16 && (active_ >> (before - 16) & 1) == 0))
	{
		stop("the end of an interrupt does not match its start");
		return;
	}
	static const int REGISTERS[] = {
		UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_R12, UC_ARM_REG_LR
	};
	for (uint32_t n = 0; n < 6; n++)
	{
		set(REGISTERS[n], word(frame + 4 * n));
	}
	set(UC_ARM_REG_XPSR, status & ~(MISALIGNED | 0x1FF));
	set(UC_ARM_REG_IPSR, before);
	set(UC_ARM_REG_SP, (frame + FRAME) | (status & MISALIGNED ? 4 : 0));
	set(UC_ARM_REG_PC, word(frame + 24) | 1);
}

void Pico::fault(uc_err error)
{
	const uint32_t pc = get(UC_ARM_REG_PC);
	int number = USAGE_FAULT;
	if ((get(UC_ARM_REG_XPSR) & THUMB) == 0)
	{
		fault_status_ |= NOT_THUMB;
	}
	else if (error == UC_ERR_INSN_INVALID || error == UC_ERR_EXCEPTION)
	{
		fault_status_ |= UNDEFINED;
	}
	else
	{
		fault_status_ |= is_ram(pc, 2) ? PRECISE_ERROR : FETCH_ERROR;
		number = BUS_FAULT;
	}
	std::ostringstream text;
	text << "pico2: " << uc_strerror(error) << " at &" << std::hex << pc << "\n";
	std::cerr << text.str() << std::flush;
	if (faults_ > 0)
	{
		stop("a fault inside a fault");
		return;
	}
	enter(priority_now() == 0 ? HARD_FAULT : number);
}

void Pico::run(int64_t cycles)
{
	if (is_idle_)
	{
		return;
	}
	go(cycles);
	is_idle_ = is_idle();
}

void Pico::go(int64_t cycles)
{
	left_ = cycles;
	while (left_ > 0 && !is_stopped_)
	{
		const int interrupt = next_interrupt();
		if (interrupt != 0)
		{
			enter(interrupt);
		}
		else if (in_message_ && !is_busy())
		{
			return;
		}
		exception_ = 0;
		const uc_err error = uc_emu_start(cpu_, get(UC_ARM_REG_PC) | 1, 0xFFFFFFFE, 0, 0);
		if (exception_ == UNICORN_RETURN)
		{
			leave(get(UC_ARM_REG_PC));
		}
		else if (exception_ != 0)
		{
			enter(SUPERVISOR_CALL);
		}
		else if (error != UC_ERR_OK)
		{
			fault(error);
		}
	}
}

/* How many cycles an instruction takes is from Arm's manual and Raspberry Pi's figures for the double-precision coprocessor,
   which this is within a tenth of. It is only an estimate: a real CPU can sometimes do two things at once, and sometimes
   has to wait. */
int Pico::count_cycles(uint32_t address, uint32_t size) const
{
	const auto half = [this](uint32_t from) { return is_ram(from, 2) ? uint32_t(ram_[from - RAM] | ram_[from - RAM + 1] << 8) : 0; };
	const uint32_t end = address + size;
	int cycles = 0;
	while (address < end)
	{
		const uint32_t first = half(address);
		const uint32_t second = half(address + 2);
		const bool is_long = first >= 0xE800;
		address += is_long ? 4 : 2;
		cycles++;
		if (!is_long)
		{
			const uint32_t group = first >> 12;
			if (group == 0xC || (first & 0xF600) == 0xB400)		/* LDM, STM, PUSH and POP */
			{
				cycles += std::popcount(first & (group == 0xC ? 0xFF : 0x1FF));
			}
			else if ((first & 0xF800) == 0x4800 || (group == 5 && (first & 0xE00) >= 0x600) || (group >= 6 && group <= 9 && (first & 0x800) != 0))
			{
				cycles++;	/* LDR */
			}
			else if ((first & 0xFFC0) == 0x4340)			/* MUL */
			{
				cycles++;
			}
		}
		else if ((first & 0xFE40) == 0xE800)				/* LDM and STM */
		{
			cycles += std::popcount(second);
		}
		else if ((first & 0xFE40) == 0xE840)				/* LDRD and STRD */
		{
			cycles += first & 0x10 ? 2 : 1;
		}
		else if ((first & 0xFE10) == 0xF810)				/* LDR */
		{
			cycles++;
		}
		else if ((first & 0xFFD0) == 0xFB90)				/* SDIV and UDIV */
		{
			cycles += 6;
		}
		else if ((first & 0xFF00) == 0xFB00)				/* Multiplication */
		{
			cycles++;
		}
	}
	return cycles;
}

int Pico::block_cycles(uint32_t address, uint32_t size)
{
	if (!is_ram(address, 2))
	{
		return size / 2;
	}
	Timing &timing = timings_[(address - RAM) / 2];
	const uint16_t instruction = ram_[address - RAM] | ram_[address - RAM + 1] << 8;
	if (timing.size != size || timing.instruction != instruction)
	{
		timing = {uint16_t(size), uint16_t(count_cycles(address, size)), instruction};
	}
	return timing.cycles;
}

void Pico::on_block(uc_engine *cpu, uint64_t address, uint32_t size, void *data)
{
	Pico *pico = static_cast<Pico *>(data);
	pico->left_ -= pico->block_cycles(uint32_t(address), size) + (address != pico->next_address_ ? BRANCH_CYCLES : 0);
	pico->next_address_ = uint32_t(address) + size;
	if (pico->left_ <= 0 || (pico->in_message_ && !pico->is_busy()) || pico->next_interrupt() != 0)
	{
		uc_emu_stop(cpu);
	}
}

void Pico::on_exception(uc_engine *cpu, uint32_t number, void *data)
{
	Pico *pico = static_cast<Pico *>(data);
	if (number == UNICORN_COPROCESSOR && pico->use_dcp())
	{
		return;
	}
	pico->exception_ = number;
	uc_emu_stop(cpu);
}

/* An instruction for a coprocessor, where the program counter is. Returns false if the CPU could not obey it. */
bool Pico::use_dcp()
{
	static const int REGISTERS[] = {
		UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
		UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11, UC_ARM_REG_R12, UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_XPSR
	};
	const uint32_t pc = get(UC_ARM_REG_PC) & ~1u;
	if ((coprocessors_ & COPROCESSOR_4) != COPROCESSOR_4 || !is_ram(pc, 4))
	{
		return false;
	}
	const uint32_t first = ram_[pc - RAM] | ram_[pc - RAM + 1] << 8;
	const uint32_t second = ram_[pc - RAM + 2] | ram_[pc - RAM + 3] << 8;
	const bool is_pair = (first & 0xFFE0) == 0xEC40;		/* MCRR or MRRC */
	const bool is_move = is_pair || (second & 0x10) != 0;		/* or MRC */
	const bool is_read = is_move && (first & 0x10) != 0;
	const int low_register = REGISTERS[second >> 12];
	const int high_register = REGISTERS[first & 15];
	uint32_t low = is_move && !is_read ? get(low_register) : 0;
	uint32_t high = is_pair && !is_read ? get(high_register) : 0;
	uint32_t flags = 0;
	if (!dcp_.execute(first, second, low, high, flags))
	{
		return false;
	}
	if (is_read && low_register == UC_ARM_REG_XPSR)
	{
		set(UC_ARM_REG_XPSR, (get(UC_ARM_REG_XPSR) & 0x0FFFFFFF) | flags << 28);
	}
	else if (is_read)
	{
		set(low_register, low);
	}
	if (is_read && is_pair)
	{
		set(high_register, high);
	}
	set(UC_ARM_REG_PC, (pc + 4) | 1);
	return true;
}

/* Whether the ROM is only waiting for the BBC: it comes to the same place again with the same registers. A program of
   the user's may be counting in memory, so it does not matter what that does. */
bool Pico::is_idle()
{
	const uint32_t pc = get(UC_ARM_REG_PC);
	if (is_stopped_ || pc >= ROM_END || get(UC_ARM_REG_IPSR) != 0 || (pending_ & enabled_) != 0)
	{
		return false;
	}
	std::array<uint32_t, 17> before;
	std::array<uint32_t, 17> after;
	const auto read = [this](std::array<uint32_t, 17> &values)
	{
		for (int n = 0; n < 13; n++)
		{
			values[n] = get(UC_ARM_REG_R0 + n);
		}
		values[13] = get(UC_ARM_REG_SP);
		values[14] = get(UC_ARM_REG_LR);
		values[15] = get(UC_ARM_REG_PC);
		values[16] = get(UC_ARM_REG_XPSR);
	};
	read(before);
	left_ = LONGEST_LOOP;
	exception_ = 0;
	/* The first block has to run before the same address can be where to stop */
	const uc_err error = uc_emu_start(cpu_, pc | 1, pc, 0, 0);
	if (exception_ == UNICORN_RETURN)
	{
		leave(get(UC_ARM_REG_PC));
		return false;
	}
	if (exception_ != 0)
	{
		enter(SUPERVISOR_CALL);
		return false;
	}
	if (error != UC_ERR_OK)
	{
		fault(error);
		return false;
	}
	read(after);
	return before == after;
}

/* ---- The rest of the chip ---- */

uint64_t Pico::read_sio(uc_engine *, uint64_t offset, unsigned, void *data)
{
	Pico *pico = static_cast<Pico *>(data);
	if (offset == FIFO_STATUS)
	{
		return pico->messages_.empty() ? 2 : 3;		/* There is always room for one to the other core */
	}
	if (offset == FIFO_READ && !pico->messages_.empty())
	{
		const uint32_t mail = pico->messages_.front();
		pico->messages_.pop_front();
		return mail;
	}
	return 0;
}

void Pico::write_sio(uc_engine *, uint64_t, unsigned, uint64_t, void *)
{
}

uint64_t Pico::read_system(uc_engine *, uint64_t offset, unsigned, void *data)
{
	const Pico *pico = static_cast<Pico *>(data);
	const int half = offset & 4 ? 32 : 0;
	switch (offset & ~uint64_t(4))
	{
		case SET_ENABLED:
		case CLEAR_ENABLED:
		{
			return uint32_t(pico->enabled_ >> half);
		}
		case SET_PENDING:
		case CLEAR_PENDING:
		{
			return uint32_t(pico->pending_ >> half);
		}
		case ACTIVE:
		{
			return uint32_t(pico->active_ >> half);
		}
	}
	return offset == FAULT_STATUS ? pico->fault_status_ : offset == VECTORS ? pico->vectors_ : offset == COPROCESSORS ? pico->coprocessors_ : 0;
}

void Pico::write_system(uc_engine *, uint64_t offset, unsigned, uint64_t value, void *data)
{
	Pico *pico = static_cast<Pico *>(data);
	const uint64_t bits = value << (offset & 4 ? 32 : 0);
	switch (offset & ~uint64_t(4))
	{
		case SET_ENABLED:
		{
			pico->enabled_ |= bits;
			return;
		}
		case CLEAR_ENABLED:
		{
			pico->enabled_ &= ~bits;
			return;
		}
		case SET_PENDING:
		{
			pico->pending_ |= bits;
			return;
		}
		case CLEAR_PENDING:
		{
			pico->pending_ &= ~bits;
			return;
		}
	}
	if (offset >= PRIORITIES && offset < PRIORITIES + 64)
	{
		pico->priorities_[offset - PRIORITIES] = uint8_t(value & 0xF0);	/* The chip has 16 */
	}
	else if (offset == VECTORS)
	{
		pico->vectors_ = uint32_t(value);
	}
	else if (offset == COPROCESSORS)
	{
		pico->coprocessors_ = uint32_t(value);
	}
	else if (offset == FAULT_STATUS)
	{
		pico->fault_status_ &= ~uint32_t(value);
	}
}

/* Before every instruction, if they are to be checked. Unicorn can say what is read and written instead, but then it runs
   conditional loads wrongly. */
void Pico::on_instruction(uc_engine *, uint64_t address, uint32_t, void *data)
{
	static_cast<Pico *>(data)->check_alignment(uint32_t(address));
}

/* Only the plain instructions for one register can use any address. Unicorn lets the others too: LDM, STM, PUSH, POP, LDRD,
   STRD and those for exclusive use. The distance in an instruction is a multiple of 4, so the register is what matters.
   This also looks at instructions whose condition is false, which could be reported for no reason. */
void Pico::check_alignment(uint32_t pc)
{
	static const int REGISTERS[] = {
		UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
		UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11, UC_ARM_REG_R12, UC_ARM_REG_SP
	};
	const uint32_t instruction = is_ram(pc, 2) ? ram_[pc - RAM] | ram_[pc - RAM + 1] << 8 : 0;
	int number;
	if ((instruction & 0xF000) == 0xC000)
	{
		number = instruction >> 8 & 7;
	}
	else if ((instruction & 0xF600) == 0xB400)
	{
		number = 13;
	}
	else if ((instruction & 0xFE00) == 0xE800 && (instruction & 0xFFE0) != 0xE8C0)	/* Not TBB, or for exclusive bytes */
	{
		number = instruction & 15;
	}
	else
	{
		return;
	}
	if (number > 13)	/* The program counter, which is made a multiple of 4 */
	{
		return;
	}
	const uint32_t address = get(REGISTERS[number]);
	if (address % 4 != 0 && reports_++ < MOST_REPORTS)
	{
		std::ostringstream text;
		text << "pico2: ALIGNMENT: &" << std::hex << address << ", by " << instruction << " at &" << pc << "\n";
		std::cerr << text.str() << std::flush;
	}
}
