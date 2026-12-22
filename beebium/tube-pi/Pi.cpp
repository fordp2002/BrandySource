/*
 * Pi.cpp - enough of a Raspberry Pi to run PiTubeDirect
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "Pi.hpp"

#include <sys/mman.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>

static const uint32_t KERNEL = 0x0D400000;	/* As PiTubeDirect's config.txt has it. Its vectors are there too. */
static const uint32_t RAM_SIZE = 0x10000000;
static const uint32_t IO_SIZE = 0x01000000;
static const uint32_t CORES = 0x40000000;	/* On a Pi 2, where the kernel starts its other three. They do not exist. */

/* Offsets of peripherals. All others only keep what is written to them. */
static const uint32_t TUBE_REGISTERS = 0xA0;
static const uint32_t DOORBELL = 0xB844;
static const uint32_t DOORBELL_DATA = 0x20C014;
static const uint32_t MAILBOX_READ = 0xB880;
static const uint32_t MAILBOX_STATUS = 0xB898;
static const uint32_t MAILBOX_WRITE = 0xB8A0;
static const uint32_t MAILBOX_WRITE_STATUS = 0xB8B8;
static const uint32_t MAILBOX_EMPTY = 0x40000000;
static const uint32_t MICROSECONDS = 0x3004;	/* A counter */
static const uint32_t PINS = 0x200034;		/* The levels of GPIO pins 0 to 31 */
static const uint32_t RESET_PIN = 1 << 4;	/* The BBC's reset line, low while in reset */
static const uint32_t SERIAL_DATA = 0x215040;
static const uint32_t SERIAL_INTERRUPT = 0x215048;
static const uint32_t SERIAL_STATUS = 0x215054;

/* What the graphics chip's program tells the ARM of each use of the Tube */
static const uint32_t MAIL_RESET = 1 << 12;
static const uint32_t MAIL_READ = 1 << 11;

/* Questions to the graphics chip */
static const uint32_t GET_REVISION = 0x10002;
static const uint32_t GET_CLOCK = 0x30002;
static const uint32_t GET_MEASURED_CLOCK = 0x30047;
static const uint32_t GET_COMMAND_LINE = 0x50001;
static const char COMMAND_LINE[] = "copro=15 tube_delay=0 elk_mode=0 vdu=0";	/* 15 is Native ARM */

/* The CPU's status register */
static const uint32_t MODE_BITS = 0x1F;
static const uint32_t USER = 0x10;
static const uint32_t FIQ = 0x11;
static const uint32_t SUPERVISOR = 0x13;
static const uint32_t ABORT = 0x17;
static const uint32_t HYPERVISOR = 0x1A;
static const uint32_t UNDEFINED = 0x1B;
static const uint32_t THUMB = 0x20;
static const uint32_t NO_FIQ = 0x40;
static const uint32_t NO_IRQ = 0x80;

static const uint32_t EXCEPTION_SVC = 2;	/* QEMU's number for it */
static const int64_t BOOT_TIME = 50'000'000;	/* The most instructions that starting can take, */
static const int64_t INTERRUPT_TIME = 5'000'000;	/* and an interrupt */
static const int64_t LONGEST_LOOP = 2'000;	/* In which the kernel waits */
static const int MOST_REPORTS = 20;

void Pi::check(uc_err error, const char *what) const
{
	if (error != UC_ERR_OK)
	{
		throw std::runtime_error(std::string("pi: ") + what + ": " + uc_strerror(error));
	}
}

uint32_t Pi::get(int reg) const
{
	uint32_t value = 0;
	uc_reg_read(cpu_, reg, &value);
	return value;
}

void Pi::set(int reg, uint32_t value)
{
	uc_reg_write(cpu_, reg, &value);
}

uint32_t &Pi::io(uint32_t offset)
{
	return io_[offset / 4];
}

uint32_t &Pi::word(uint32_t address)
{
	return *reinterpret_cast<uint32_t *>(ram_ + (address & (RAM_SIZE - 4)));
}

Pi::Pi(const Settings &settings, const std::vector<uint8_t> &kernel)
	: settings_(settings),
	io_(IO_SIZE / 4),
	io_base_(settings.model == 1 ? 0x20000000 : 0x3F000000)
{
	void *memory = mmap(nullptr, RAM_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (memory == MAP_FAILED)
	{
		throw std::runtime_error("pi: no memory");
	}
	ram_ = static_cast<uint8_t *>(memory);
	try
	{
		start_kernel(kernel);
	}
	catch (...)
	{
		if (cpu_ != nullptr)
		{
			uc_close(cpu_);
		}
		munmap(ram_, RAM_SIZE);
		throw;
	}
}

Pi::~Pi()
{
	uc_close(cpu_);
	munmap(ram_, RAM_SIZE);
}

void Pi::start_kernel(const std::vector<uint8_t> &kernel)
{
	uc_hook hook;
	check(uc_open(UC_ARCH_ARM, UC_MODE_ARM, &cpu_), "Unicorn did not start");
	check(uc_ctl_set_cpu_model(cpu_, settings_.model == 1 ? UC_CPU_ARM_1176 : UC_CPU_ARM_CORTEX_A7), "no such CPU");
	check(uc_mem_map_ptr(cpu_, 0, RAM_SIZE, UC_PROT_ALL, ram_), "RAM");
	check(uc_mmio_map(cpu_, io_base_, IO_SIZE, read_io, this, write_io, this), "peripherals");
	check(uc_mem_map(cpu_, CORES, 0x1000, UC_PROT_ALL), "cores");
	check(uc_hook_add(cpu_, &hook, UC_HOOK_BLOCK, reinterpret_cast<void *>(on_block), this, 1, 0), "hook");
	check(uc_hook_add(cpu_, &hook, UC_HOOK_INTR, reinterpret_cast<void *>(on_exception), this, 1, 0), "hook");
	if (settings_.check)
	{
		check(uc_hook_add(cpu_, &hook, UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, reinterpret_cast<void *>(on_access), this, 1, 0), "hook");
	}
	/* Let the kernel turn fast interrupts on, as the Pi's firmware does: FW in SCR */
	uc_arm_cp_reg security = {15, 0, 0, 1, 1, 0, 0, 0};
	uc_reg_read(cpu_, UC_ARM_REG_CP_REG, &security);
	security.val |= 1 << 4;
	uc_reg_write(cpu_, UC_ARM_REG_CP_REG, &security);
	std::memcpy(ram_ + KERNEL, kernel.data(), kernel.size());
	io(PINS) = RESET_PIN;
	set(UC_ARM_REG_CPSR, SUPERVISOR | NO_FIQ | NO_IRQ);
	set(UC_ARM_REG_PC, KERNEL);
	if (settings_.model != 1)
	{
		/* A Pi 2 starts in the mode for a hypervisor, which this CPU does not have, and the kernel leaves it
		   with MSR ELR_hyp and ERET. So these are left out. */
		uint32_t leave = KERNEL;
		while (word(leave) != 0xE12EF30E && leave < KERNEL + 0x1000)
		{
			leave += 4;
		}
		left_ = BOOT_TIME;
		check(uc_emu_start(cpu_, KERNEL, leave, 0, 0), "the kernel's start");
		set(UC_ARM_REG_PC, leave + 8);
	}
	go(BOOT_TIME);
}

/* ---- For the BBC ---- */

/* Bits 8 to 11 have the low half, and 22 to 25 the high one, as the pins do */
uint8_t Pi::tube_register(int n) const
{
	const uint32_t value = io_[TUBE_REGISTERS / 4 + n];
	return uint8_t((value >> 8 & 0x0F) | (value >> 18 & 0xF0));
}

void Pi::tube_used(int n, bool is_write, uint8_t value)
{
	interrupt(uint32_t(value) << 16 | (is_write ? 0 : MAIL_READ) | uint32_t(n) << 8);
}

void Pi::reset()
{
	io(PINS) &= ~RESET_PIN;
	interrupt(MAIL_RESET);
	io(PINS) |= RESET_PIN;
	is_idle_ = false;
}

/* ---- The CPU ---- */

/* A real Pi has finished with an interrupt long before the BBC can use the Tube again, so it takes no time */
void Pi::interrupt(uint32_t mail)
{
	const int64_t left = left_;
	io(DOORBELL_DATA) = mail;
	io(DOORBELL) = 1;
	is_idle_ = false;
	for (int64_t n = 0; get(UC_ARM_REG_CPSR) & NO_FIQ; n += 20)
	{
		if (n > INTERRUPT_TIME)
		{
			return;		/* The kernel has stopped */
		}
		go(20);
	}
	enter_exception(FIQ, 0x1C, get(UC_ARM_REG_PC) + 4);
	in_interrupt_ = true;
	go(INTERRUPT_TIME);
	in_interrupt_ = false;
	left_ = left;
}

void Pi::enter_exception(uint32_t mode, uint32_t vector, uint32_t return_address)
{
	const uint32_t status = get(UC_ARM_REG_CPSR);
	set(UC_ARM_REG_CPSR, (status & ~(MODE_BITS | THUMB)) | mode | NO_IRQ | (mode == FIQ ? NO_FIQ : 0));
	set(UC_ARM_REG_SPSR, status);
	set(UC_ARM_REG_LR, return_address);
	set(UC_ARM_REG_PC, KERNEL + vector);
}

void Pi::run(int64_t instructions)
{
	if (is_idle_)
	{
		return;
	}
	go(instructions);
	is_idle_ = is_idle();
}

/* Unicorn needs to be told each time whether it is Thumb code */
uint32_t Pi::start_address() const
{
	return get(UC_ARM_REG_PC) | (get(UC_ARM_REG_CPSR) & THUMB ? 1 : 0);
}

void Pi::go(int64_t instructions)
{
	left_ = instructions;
	while (left_ > 0)
	{
		svc_ = false;
		const uc_err error = uc_emu_start(cpu_, start_address(), 0xFFFFFFFF, 0, 0);
		if (svc_)
		{
			enter_exception(SUPERVISOR, 0x08, get(UC_ARM_REG_PC));
		}
		else if (error != UC_ERR_OK)
		{
			const uint32_t pc = get(UC_ARM_REG_PC);
			if (skip_performance_counter(word(pc)))
			{
				set(UC_ARM_REG_PC, pc + 4);
				continue;
			}
			std::cerr << "pi: " << uc_strerror(error) << " at &" << std::hex << pc << std::dec << std::endl;
			if (error == UC_ERR_INSN_INVALID || error == UC_ERR_EXCEPTION)
			{
				enter_exception(UNDEFINED, 0x04, pc + 4);
			}
			else
			{
				enter_exception(ABORT, 0x10, pc + 8);
			}
		}
	}
}

/* The kernel counts what the CPU does, for its author. Unicorn has not all of those registers: MRC and MCR for
   coprocessor 15's C9, or C15 on the first Pi. */
bool Pi::skip_performance_counter(uint32_t instruction)
{
	const uint32_t bank = instruction >> 16 & 15;
	if ((instruction & 0x0F000F10) != 0x0E000F10 || (bank != 9 && bank != 15))
	{
		return false;
	}
	if (instruction & 1 << 20)
	{
		set(UC_ARM_REG_R0 + int(instruction >> 12 & 15), 0);
	}
	return true;
}

void Pi::on_block(uc_engine *cpu, uint64_t, uint32_t size, void *data)
{
	Pi *pi = static_cast<Pi *>(data);
	const uint32_t instructions = std::max<uint32_t>(size / 4, 1);
	pi->left_ -= instructions;
	pi->done_ += instructions;
	if (pi->left_ <= 0)
	{
		uc_emu_stop(cpu);
	}
	else if (pi->in_interrupt_ && (pi->get(UC_ARM_REG_CPSR) & NO_FIQ) == 0)
	{
		pi->left_ = 0;
		uc_emu_stop(cpu);
	}
}

void Pi::on_exception(uc_engine *cpu, uint32_t number, void *data)
{
	Pi *pi = static_cast<Pi *>(data);
	if (number == EXCEPTION_SVC)
	{
		pi->svc_ = true;
	}
	else
	{
		std::cerr << "pi: exception " << number << " at &" << std::hex << pi->get(UC_ARM_REG_PC) << std::dec << std::endl;
	}
	uc_emu_stop(cpu);
}

/* Whether the kernel is only waiting for the BBC: it comes to the same place again with the same registers.
   A program of the user's may be counting in memory, so it does not matter what that does. */
bool Pi::is_idle()
{
	const uint32_t pc = get(UC_ARM_REG_PC);
	if ((get(UC_ARM_REG_CPSR) & MODE_BITS) != SUPERVISOR || pc < KERNEL)
	{
		return false;
	}
	uint32_t before[17];
	uint32_t after[17];
	const auto read = [this](uint32_t *values)
	{
		for (int n = 0; n < 13; n++)
		{
			values[n] = get(UC_ARM_REG_R0 + n);
		}
		values[13] = get(UC_ARM_REG_SP);
		values[14] = get(UC_ARM_REG_LR);
		values[15] = get(UC_ARM_REG_PC);
		values[16] = get(UC_ARM_REG_CPSR);
	};
	read(before);
	left_ = LONGEST_LOOP;
	svc_ = false;
	/* The first block has to run before the same address can be where to stop */
	uc_emu_start(cpu_, start_address(), pc, 0, 0);
	if (svc_)
	{
		enter_exception(SUPERVISOR, 0x08, get(UC_ARM_REG_PC));
		return false;
	}
	read(after);
	return std::equal(before, before + 17, after);
}

/* ---- The rest of the Pi ---- */

uint64_t Pi::read_io(uc_engine *, uint64_t offset, unsigned, void *data)
{
	Pi *pi = static_cast<Pi *>(data);
	switch (offset)
	{
		case DOORBELL:
		{
			const uint32_t rung = pi->io(DOORBELL);
			pi->io(DOORBELL) = 0;
			return rung;
		}
		case MAILBOX_READ:
		{
			const uint32_t answer = pi->mailbox_;
			pi->mailbox_ = 0;
			return answer;
		}
		case MAILBOX_STATUS:
		{
			return pi->mailbox_ == 0 ? MAILBOX_EMPTY : 0;
		}
		case MAILBOX_WRITE_STATUS:
		{
			return MAILBOX_EMPTY;
		}
		case MICROSECONDS:
		{
			return uint32_t(pi->done_ / uint64_t(pi->settings_.speed));
		}
		case SERIAL_INTERRUPT:
		{
			return 1;	/* None */
		}
		case SERIAL_STATUS:
		{
			return 0x60;	/* It can take a character */
		}
		default:
		{
			return pi->io(uint32_t(offset));
		}
	}
}

void Pi::write_io(uc_engine *, uint64_t offset, unsigned, uint64_t value, void *data)
{
	Pi *pi = static_cast<Pi *>(data);
	switch (offset)
	{
		case MAILBOX_WRITE:
		{
			pi->answer_property_request(uint32_t(value) & ~15u);
			pi->mailbox_ = uint32_t(value);
			break;
		}
		case SERIAL_DATA:
		{
			pi->log(char(value));
			break;
		}
		case PINS:
		{
			break;
		}
		default:
		{
			pi->io(uint32_t(offset)) = uint32_t(value);
			break;
		}
	}
}

/* A list of questions, each with its number, the size of its buffer, a word for the size of the answer, and the
   buffer. Those that are not known here get what they sent. */
void Pi::answer_property_request(uint32_t address)
{
	const uint32_t end = address + word(address);
	uint32_t at = address + 8;
	while (at < end && word(at) != 0)
	{
		const uint32_t size = word(at + 4);
		uint32_t length = size;
		switch (word(at))
		{
			case GET_REVISION:
			{
				word(at + 12) = settings_.model == 1 ? 0x900093 : 0xA01041;	/* A Zero, or a 2B */
				length = 4;
				break;
			}
			case GET_CLOCK:
			case GET_MEASURED_CLOCK:
			{
				word(at + 16) = settings_.model == 1 ? 1'000'000'000 : 900'000'000;
				break;
			}
			case GET_COMMAND_LINE:
			{
				length = std::min<uint32_t>(size, sizeof(COMMAND_LINE) - 1);
				std::memcpy(&word(at + 12), COMMAND_LINE, length);
				break;
			}
			default:
			{
				break;
			}
		}
		word(at + 8) = 0x80000000 | length;
		at += 12 + ((size + 3) & ~3u);
	}
	word(address + 4) = 0x80000000;
}

/* The kernel says why it has stopped */
void Pi::log(char c)
{
	if (c == '\n')
	{
		std::cerr << "pi: " << line_ << std::endl;
		line_.clear();
	}
	else if (c != '\r')
	{
		line_ += c;
	}
}

void Pi::on_access(uc_engine *, uc_mem_type, uint64_t address, int size, int64_t, void *data)
{
	if (address % uint64_t(size) != 0)
	{
		static_cast<Pi *>(data)->check_access(uint32_t(address), size);
	}
}

/* Only the plain instructions for one word or half of one can use any address. Unicorn lets the others too. */
void Pi::check_access(uint32_t address, int size)
{
	const uint32_t pc = get(UC_ARM_REG_PC);
	const uint32_t instruction = word(pc);
	const bool is_word = (instruction & 0x0C000000) == 0x04000000;
	const bool is_half = (instruction & 0x0E0000F0) == 0x000000B0 || (instruction & 0x0E1000F0) == 0x001000F0;
	if (!is_word && !is_half && address % 4 != 0 && reports_++ < MOST_REPORTS)
	{
		std::cerr << "pi: ALIGNMENT: " << size << " bytes at &" << std::hex << address << ", by " << instruction
			<< " at &" << pc << std::dec << std::endl;
	}
}
