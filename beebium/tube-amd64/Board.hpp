/*
 * Board.hpp - a co-processor board whose CPU is the PC's own
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Linux's KVM lets a program run code on the real CPU as if it had a machine to itself. This one has
 * RAM from address 0, the Tube at &FFFE0000 and the ROM at &FFFF0000. The CPU has a thread of its own. When
 * it uses the Tube it stops, and asks: Beebium's thread answers when the BBC's time has come.
 */

#pragma once

#include <linux/kvm.h>

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

struct Settings
{
	int ram = 64;		/* MB: 4, 16 or 64 */
	std::string rom;	/* The path of its file */
};

class Board
{
public:
	/* The ROM must be 16, 32 or 64 KB. A smaller one than 64 KB repeats. */
	Board(const Settings &settings, const std::vector<uint8_t> &rom);
	~Board();
	Board(const Board &) = delete;
	Board &operator=(const Board &) = delete;

	/* One use of the Tube */
	struct Access
	{
		int reg;
		bool is_write;
		uint8_t value;
	};

	/* The rest is for Beebium's thread, but for stop() and go(), which any may use */

	/* Whether the CPU is waiting for an answer. If not, waits for it to ask, for up to the time given. */
	bool is_asking(int64_t nanoseconds);
	const Access &question() const
	{
		return question_;
	}
	void answer(uint8_t value);

	/* The Tube's interrupt lines. An NMI is each time that its line rises. */
	void set_irq(bool is_on);
	void nmi();

	/* It runs when there is no reason left to stop it. Each reason can come from a thread of its own. */
	enum Reason
	{
		HELD = 1,	/* In reset */
		PAUSED = 2
	};

	void stop(Reason reason);	/* Returns when the CPU has stopped, or is waiting for an answer */
	void go(Reason reason);
	void reset();		/* Leaves it held, at its first instruction. The RAM keeps its contents. */

private:
	enum Phase
	{
		RUNNING,
		ASKING,
		ANSWERED
	};

	void open(const std::vector<uint8_t> &rom);
	void add_memory(int slot, uint64_t address, void *data, size_t size, bool is_rom);
	void set_up_cpu();
	void interrupt_cpu();
	void run();			/* The CPU's thread */
	bool must_stop() const;
	bool wait_while_stopped();
	void deliver_interrupts();
	bool handle_exit();
	uint8_t ask(int reg, bool is_write, uint8_t value);
	void start_again();
	void die(const std::string &why);

	int system_ = -1;
	int machine_ = -1;
	int cpu_ = -1;
	uint8_t *ram_ = nullptr;
	uint8_t *rom_ = nullptr;
	size_t ram_size_;
	kvm_run *state_ = nullptr;
	size_t state_size_ = 0;
	kvm_regs first_registers_ = {};
	kvm_sregs first_system_registers_ = {};

	std::thread thread_;
	Access question_ = {};
	uint8_t answer_ = 0;
	std::atomic<int> phase_ = RUNNING;
	std::atomic<bool> irq_ = false;
	std::atomic<unsigned> nmis_ = 0;
	unsigned nmis_done_ = 0;
	std::atomic<int> reasons_ = HELD;	/* To stop */
	std::atomic<bool> is_stopped_ = false;
	std::atomic<bool> reset_ = false;
	std::atomic<bool> quit_ = false;
	bool can_inject_ = false;	/* The CPU is between instructions, and has said whether it takes interrupts */
	bool is_dead_ = false;		/* Something has gone wrong that only a reset can put right */
};
