/*
 * Pico.hpp - enough of a Raspberry Pi Pico 2 to run our CoPro ROM
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The CPU is Unicorn's Cortex-M33, which knows nothing of interrupts, so those are done here. It is the core that runs
 * the ROM and BASIC. On a real Pico 2 the other core only watches the BBC's bus: it answers reads from eight bytes that
 * the ROM keeps ready, and sends the first a message about each use of the Tube. This does the same.
 */

#pragma once

#include "Dcp.hpp"

#include <unicorn/unicorn.h>

#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

struct Settings
{
	std::string rom;	/* The path of its file */
	int speed = 150;	/* The clock, in MHz */
	bool check = false;	/* Report what the CPU would not do, but Unicorn does: see check_alignment() */
};

class Pico
{
public:
	Pico(const Settings &settings, const std::vector<uint8_t> &rom);
	~Pico();
	Pico(const Pico &) = delete;
	Pico &operator=(const Pico &) = delete;

	/* For the BBC's side of the Tube */
	uint8_t tube_register(int n) const;
	void tube_used(int n, bool is_write, uint8_t value);	/* After it */
	void reset();	/* The BBC's reset line goes low, and high again */

	void run(int64_t cycles);

private:
	static void on_block(uc_engine *cpu, uint64_t address, uint32_t size, void *pico);
	static void on_exception(uc_engine *cpu, uint32_t number, void *pico);
	static void on_instruction(uc_engine *cpu, uint64_t address, uint32_t size, void *data);
	static uint64_t read_sio(uc_engine *cpu, uint64_t offset, unsigned size, void *pico);
	static void write_sio(uc_engine *cpu, uint64_t offset, unsigned size, uint64_t value, void *pico);
	static uint64_t read_system(uc_engine *cpu, uint64_t offset, unsigned size, void *pico);
	static void write_system(uc_engine *cpu, uint64_t offset, unsigned size, uint64_t value, void *pico);

	void check(uc_err error, const char *what) const;
	uint32_t get(int reg) const;
	void set(int reg, uint32_t value);
	uint32_t &word(uint32_t address);
	static bool is_ram(uint32_t address, uint32_t size);
	void start(const std::vector<uint8_t> &rom);
	void go(int64_t cycles);
	int block_cycles(uint32_t address, uint32_t size);
	int count_cycles(uint32_t address, uint32_t size) const;
	bool use_dcp();
	bool is_idle();
	int priority_now() const;
	int next_interrupt() const;	/* Its exception number, or 0 */
	void enter(int number);
	void leave(uint32_t kind);
	void fault(uc_err error);
	void send(uint32_t mail);
	bool is_busy() const;		/* With a message */
	void stop(const std::string &why);
	void check_alignment(uint32_t pc);

	Settings settings_;
	uc_engine *cpu_ = nullptr;
	std::vector<uint8_t> ram_;

	/* The interrupt controller. Interrupt n is exception n + 16. */
	uint64_t enabled_ = 0;
	uint64_t pending_ = 0;
	uint64_t active_ = 0;
	std::array<uint8_t, 64> priorities_{};
	int faults_ = 0;		/* How many are under way */
	uint32_t vectors_ = 0;
	uint32_t fault_status_ = 0;

	std::deque<uint32_t> messages_;
	int64_t left_ = 0;		/* Cycles still to run */

	/* How long a block of instructions takes, by where it starts. size is 0 where none has been seen, and the first
	   instruction is to notice other code there. */
	struct Timing
	{
		uint16_t size = 0;
		uint16_t cycles = 0;
		uint16_t instruction = 0;
	};
	std::vector<Timing> timings_;
	uint32_t next_address_ = 0;	/* After the last block */
	Dcp dcp_;
	uint32_t coprocessors_ = 0;	/* Which are turned on */

	uint32_t exception_ = 0;	/* Unicorn's number for why the CPU stopped, or 0 */
	bool in_message_ = false;
	bool is_idle_ = false;		/* It waits for the BBC, in the ROM */
	bool is_stopped_ = false;	/* A fault that a real one would not recover from either */
	int reports_ = 0;
};
