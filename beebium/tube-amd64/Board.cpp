/*
 * Board.cpp - a co-processor board whose CPU is the PC's own
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "Board.hpp"

#include <fcntl.h>
#include <immintrin.h>
#include <pthread.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>

using Clock = std::chrono::steady_clock;

static const uint32_t TUBE = 0xFFFE0000;	/* 64 KB, in which its eight registers repeat */
static const uint32_t ROM = 0xFFFF0000;
static const size_t ROM_SPACE = 0x10000;
static const uint64_t KVM_PAGES = 0xFFFB0000;	/* Some Intel CPUs need four pages that nothing else uses */
static const int IRQ = 0x20;	/* Its number, as the ROM has it */
static const auto SPIN = std::chrono::microseconds(50);	/* Before a thread sleeps, as waking it takes long */
static const auto NAP = std::chrono::microseconds(100);

static void check(int result, const char *what)
{
	if (result < 0)
	{
		throw std::runtime_error(std::string("amd64: ") + what + ": " + std::strerror(errno));
	}
}

/* The signal's only purpose is to make the CPU's thread leave the machine */
static void ignore_signal(int)
{
}

static int leave_signal()
{
	return SIGRTMIN + 5;
}

Board::Board(const Settings &settings, const std::vector<uint8_t> &rom)
	: ram_size_(size_t(settings.ram) << 20)
{
	try
	{
		open(rom);
		set_up_cpu();
	}
	catch (...)
	{
		if (cpu_ >= 0)
		{
			close(cpu_);
		}
		if (machine_ >= 0)
		{
			close(machine_);
		}
		if (system_ >= 0)
		{
			close(system_);
		}
		throw;
	}
	struct sigaction action = {};
	action.sa_handler = ignore_signal;
	sigaction(leave_signal(), &action, nullptr);
	thread_ = std::thread(&Board::run, this);
}

Board::~Board()
{
	quit_ = true;
	answer(0xFF);
	while (!is_stopped_)
	{
		interrupt_cpu();
		std::this_thread::sleep_for(NAP);
	}
	thread_.join();
	munmap(state_, state_size_);
	close(cpu_);
	close(machine_);
	close(system_);
	munmap(ram_, ram_size_);
	munmap(rom_, ROM_SPACE);
}

static uint8_t *get_memory(size_t size)
{
	void *memory = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	check(memory == MAP_FAILED ? -1 : 0, "no memory");
	return static_cast<uint8_t *>(memory);
}

void Board::open(const std::vector<uint8_t> &rom)
{
	system_ = ::open("/dev/kvm", O_RDWR | O_CLOEXEC);
	check(system_, "this needs KVM, but /dev/kvm cannot be opened");
	if (ioctl(system_, KVM_GET_API_VERSION, 0) != KVM_API_VERSION)
	{
		throw std::runtime_error("amd64: KVM has another version");
	}
	machine_ = ioctl(system_, KVM_CREATE_VM, 0);
	check(machine_, "KVM_CREATE_VM");
	uint64_t map = KVM_PAGES;
	check(ioctl(machine_, KVM_SET_IDENTITY_MAP_ADDR, &map), "KVM_SET_IDENTITY_MAP_ADDR");
	check(ioctl(machine_, KVM_SET_TSS_ADDR, KVM_PAGES + 0x1000), "KVM_SET_TSS_ADDR");
	ram_ = get_memory(ram_size_);
	rom_ = get_memory(ROM_SPACE);
	for (size_t at = 0; at < ROM_SPACE; at += rom.size())
	{
		std::memcpy(rom_ + at, rom.data(), rom.size());
	}
	add_memory(0, 0, ram_, ram_size_, false);
	add_memory(1, ROM, rom_, ROM_SPACE, true);
}

void Board::add_memory(int slot, uint64_t address, void *data, size_t size, bool is_rom)
{
	kvm_userspace_memory_region region = {};
	region.slot = uint32_t(slot);
	region.flags = is_rom ? KVM_MEM_READONLY : 0;
	region.guest_phys_addr = address;
	region.memory_size = size;
	region.userspace_addr = reinterpret_cast<uint64_t>(data);
	check(ioctl(machine_, KVM_SET_USER_MEMORY_REGION, &region), "KVM_SET_USER_MEMORY_REGION");
}

/* The CPU is what the PC has, as far as KVM allows. KVM makes it as it is after a reset. */
void Board::set_up_cpu()
{
	cpu_ = ioctl(machine_, KVM_CREATE_VCPU, 0);
	check(cpu_, "KVM_CREATE_VCPU");
	const int entries = 256;
	std::vector<uint8_t> space(sizeof(kvm_cpuid2) + entries * sizeof(kvm_cpuid_entry2));
	auto *features = reinterpret_cast<kvm_cpuid2 *>(space.data());
	features->nent = entries;
	check(ioctl(system_, KVM_GET_SUPPORTED_CPUID, features), "KVM_GET_SUPPORTED_CPUID");
	bool has_large_pages = false;
	for (unsigned n = 0; n < features->nent; n++)
	{
		has_large_pages |= features->entries[n].function == 0x80000001 && (features->entries[n].edx >> 26 & 1);
	}
	if (!has_large_pages)
	{
		throw std::runtime_error("amd64: the ROM needs a CPU with pages of 1 GB");
	}
	check(ioctl(cpu_, KVM_SET_CPUID2, features), "KVM_SET_CPUID2");
	const int size = ioctl(system_, KVM_GET_VCPU_MMAP_SIZE, 0);
	check(size, "KVM_GET_VCPU_MMAP_SIZE");
	state_size_ = size_t(size);
	void *state = mmap(nullptr, state_size_, PROT_READ | PROT_WRITE, MAP_SHARED, cpu_, 0);
	check(state == MAP_FAILED ? -1 : 0, "the CPU's state");
	state_ = static_cast<kvm_run *>(state);
	check(ioctl(cpu_, KVM_GET_REGS, &first_registers_), "KVM_GET_REGS");
	check(ioctl(cpu_, KVM_GET_SREGS, &first_system_registers_), "KVM_GET_SREGS");
}

/* ---- For Beebium's thread ---- */

/* If the CPU's thread is about to enter the machine, the flag makes it leave at once */
void Board::interrupt_cpu()
{
	__atomic_store_n(&state_->immediate_exit, 1, __ATOMIC_SEQ_CST);
	pthread_kill(thread_.native_handle(), leave_signal());
}

bool Board::is_asking(int64_t nanoseconds)
{
	if (phase_.load(std::memory_order_acquire) == ASKING)
	{
		return true;
	}
	if (nanoseconds == 0)
	{
		return false;
	}
	const auto start = Clock::now();
	for (int n = 0;; n++)
	{
		if (phase_.load(std::memory_order_acquire) == ASKING)
		{
			return true;
		}
		_mm_pause();
		if (n % 16 == 15)
		{
			const auto waited = Clock::now() - start;
			if (waited > std::chrono::nanoseconds(nanoseconds))
			{
				return false;
			}
			if (waited > SPIN)
			{
				std::this_thread::yield();	/* The CPU's thread may need this processor */
			}
		}
	}
}

void Board::answer(uint8_t value)
{
	int asking = ASKING;
	answer_ = value;
	if (phase_.compare_exchange_strong(asking, ANSWERED, std::memory_order_acq_rel))
	{
		phase_.notify_one();
	}
}

void Board::set_irq(bool is_on)
{
	if (irq_.exchange(is_on) != is_on && is_on && phase_ == RUNNING)
	{
		interrupt_cpu();
	}
}

void Board::nmi()
{
	nmis_++;
	if (phase_ == RUNNING)
	{
		interrupt_cpu();
	}
}

void Board::stop(Reason reason)
{
	reasons_ |= reason;
	while (!is_stopped_ && phase_ != ASKING && (reasons_ & reason))
	{
		interrupt_cpu();
		std::this_thread::sleep_for(std::chrono::microseconds(20));
	}
}

void Board::go(Reason reason)
{
	reasons_ &= ~reason;
}

void Board::reset()
{
	reasons_ |= HELD;
	reset_ = true;
	while (reset_)
	{
		answer(0xFF);
		interrupt_cpu();
		std::this_thread::sleep_for(std::chrono::microseconds(20));
	}
}

/* ---- For the CPU's thread ---- */

void Board::run()
{
	while (wait_while_stopped())
	{
		deliver_interrupts();
		const int result = ioctl(cpu_, KVM_RUN, 0);
		if (result < 0 && errno != EINTR && errno != EAGAIN)
		{
			die(std::string("KVM_RUN: ") + std::strerror(errno));
			continue;
		}
		can_inject_ = true;
		if (result == 0 && !handle_exit())
		{
			can_inject_ = false;
		}
	}
	is_stopped_ = true;
}

bool Board::must_stop() const
{
	return reasons_ != 0 || reset_ || quit_;
}

/* Returns false at the very end. The flag that makes KVM return at once is put down before the reasons
   for it are looked at, so none can be missed. They are looked at again after saying that the CPU is no
   longer stopped, as another thread may have given one and seen it still stopped. */
bool Board::wait_while_stopped()
{
	__atomic_store_n(&state_->immediate_exit, 0, __ATOMIC_SEQ_CST);
	while (!quit_ && (must_stop() || is_dead_))
	{
		if (reset_)
		{
			start_again();
			reset_ = false;
		}
		is_stopped_ = true;
		std::this_thread::sleep_for(NAP);
		if (!must_stop() && !is_dead_)
		{
			is_stopped_ = false;
		}
		__atomic_store_n(&state_->immediate_exit, 0, __ATOMIC_SEQ_CST);
	}
	return !quit_;
}

void Board::deliver_interrupts()
{
	while (nmis_done_ != nmis_)
	{
		ioctl(cpu_, KVM_NMI, 0);
		nmis_done_++;
	}
	const bool irq = irq_;
	state_->request_interrupt_window = irq;	/* KVM returns as soon as the CPU can take one */
	if (irq && can_inject_ && state_->ready_for_interrupt_injection && state_->if_flag)
	{
		kvm_interrupt interrupt = {IRQ};
		ioctl(cpu_, KVM_INTERRUPT, &interrupt);
	}
}

/* Returns false if the instruction has not finished until KVM goes on */
bool Board::handle_exit()
{
	switch (state_->exit_reason)
	{
		case KVM_EXIT_MMIO:
		{
			const uint64_t address = state_->mmio.phys_addr;
			for (uint32_t n = 0; n < state_->mmio.len; n++)
			{
				uint8_t &value = state_->mmio.data[n];
				if (address >= TUBE && address < ROM)
				{
					value = ask(int((address + n) & 7), state_->mmio.is_write, value);
				}
				else
				{
					value = 0xFF;		/* There is nothing there */
				}
			}
			return false;
		}
		case KVM_EXIT_IO:
		{
			std::memset(reinterpret_cast<uint8_t *>(state_) + state_->io.data_offset, 0xFF,
				size_t(state_->io.size) * state_->io.count);
			return false;
		}
		case KVM_EXIT_HLT:
		{
			while (!irq_ && nmis_done_ == nmis_ && !must_stop())
			{
				std::this_thread::sleep_for(NAP);
			}
			return true;
		}
		case KVM_EXIT_INTR:
		case KVM_EXIT_IRQ_WINDOW_OPEN:
		{
			return true;
		}
		case KVM_EXIT_SHUTDOWN:
		{
			die("the CPU has stopped, after an exception that it could not handle");
			return true;
		}
		default:
		{
			die("KVM stopped with reason " + std::to_string(state_->exit_reason));
			return true;
		}
	}
}

uint8_t Board::ask(int reg, bool is_write, uint8_t value)
{
	question_ = {reg, is_write, value};
	phase_.store(ASKING, std::memory_order_release);
	const auto start = Clock::now();
	for (int n = 0; phase_.load(std::memory_order_acquire) == ASKING; n++)
	{
		if (quit_)
		{
			break;
		}
		_mm_pause();
		if (n % 16 == 15 && Clock::now() - start > SPIN)
		{
			phase_.wait(ASKING, std::memory_order_acquire);
		}
	}
	const uint8_t result = is_write ? value : answer_;
	phase_.store(RUNNING, std::memory_order_seq_cst);
	return result;
}

/* As after switching on, but for the RAM. An instruction that was waiting for the Tube is finished first. */
void Board::start_again()
{
	__atomic_store_n(&state_->immediate_exit, 1, __ATOMIC_SEQ_CST);
	ioctl(cpu_, KVM_RUN, 0);
	kvm_vcpu_events events = {};
	events.flags = KVM_VCPUEVENT_VALID_NMI_PENDING;
	kvm_mp_state running = {KVM_MP_STATE_RUNNABLE};
	if (ioctl(cpu_, KVM_SET_SREGS, &first_system_registers_) < 0 || ioctl(cpu_, KVM_SET_REGS, &first_registers_) < 0
		|| ioctl(cpu_, KVM_SET_VCPU_EVENTS, &events) < 0)
	{
		die(std::string("a reset failed: ") + std::strerror(errno));
		return;
	}
	ioctl(cpu_, KVM_SET_MP_STATE, &running);
	nmis_done_ = nmis_;
	can_inject_ = false;
	is_dead_ = false;
}

void Board::die(const std::string &why)
{
	kvm_regs registers = {};
	ioctl(cpu_, KVM_GET_REGS, &registers);
	std::cerr << "amd64: " << why << ", at &" << std::hex << registers.rip << std::dec << std::endl;
	is_dead_ = true;
}
