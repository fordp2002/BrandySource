/*
 * Pi.hpp - enough of a Raspberry Pi to run PiTubeDirect
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The CPU is Unicorn's. It runs PiTubeDirect's kernel just as it is on the Pi's SD card. That kernel emulates
 * the Tube in software. On a real Pi the graphics chip runs a small program for it, which watches the BBC's
 * bus: it answers reads from eight words that the ARM keeps ready, and interrupts the ARM with each use of the
 * Tube. This does the same.
 */

#pragma once

#include <unicorn/unicorn.h>

#include <cstdint>
#include <string>
#include <vector>

struct Settings
{
	std::string kernel;	/* The path of its file */
	int model = 1;		/* 1 for the first Pi and the Zero, 2 for the first Pi 2 */
	int speed = 100;	/* Millions of instructions in a second. A real one does more. */
	bool check = false;	/* Report what the CPU would not do, but Unicorn does: see check_access() */
};

class Pi
{
public:
	Pi(const Settings &settings, const std::vector<uint8_t> &kernel);
	~Pi();
	Pi(const Pi &) = delete;
	Pi &operator=(const Pi &) = delete;

	/* For the BBC's side of the Tube */
	uint8_t tube_register(int n) const;
	void tube_used(int n, bool is_write, uint8_t value);	/* After it */
	void reset();	/* The BBC's reset line goes low, and high again */

	void run(int64_t instructions);

private:
	static void on_block(uc_engine *cpu, uint64_t address, uint32_t size, void *pi);
	static void on_exception(uc_engine *cpu, uint32_t number, void *pi);
	static void on_access(uc_engine *cpu, uc_mem_type type, uint64_t address, int size, int64_t value, void *pi);
	static uint64_t read_io(uc_engine *cpu, uint64_t offset, unsigned size, void *pi);
	static void write_io(uc_engine *cpu, uint64_t offset, unsigned size, uint64_t value, void *pi);

	void check(uc_err error, const char *what) const;
	uint32_t get(int reg) const;
	void set(int reg, uint32_t value);
	uint32_t &io(uint32_t offset);
	uint32_t &word(uint32_t address);
	void start_kernel(const std::vector<uint8_t> &kernel);
	uint32_t start_address() const;
	void go(int64_t instructions);
	bool is_idle();
	void enter_exception(uint32_t mode, uint32_t vector, uint32_t return_address);
	void interrupt(uint32_t mail);
	bool skip_performance_counter(uint32_t instruction);
	void answer_property_request(uint32_t address);
	void check_access(uint32_t address, int size);
	void log(char c);

	Settings settings_;
	uc_engine *cpu_ = nullptr;
	uint8_t *ram_ = nullptr;
	std::vector<uint32_t> io_;
	uint32_t io_base_;
	std::vector<uint32_t> last_registers_;
	int64_t left_ = 0;		/* Instructions still to run */
	uint64_t done_ = 0;
	bool svc_ = false;		/* The CPU has stopped at an SVC */
	bool in_interrupt_ = false;
	bool is_idle_ = false;		/* It waits for the BBC, in the kernel */
	uint32_t mailbox_ = 0;		/* The answer from the graphics chip, or 0 */
	std::string line_;		/* What the kernel says on its serial port */
	int reports_ = 0;
};
