/*
 * test.cpp - tests the 68000 plug-in without Beebium, but with its Tube chip
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 *
 * Copyright 2026 Simon Ellwood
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
 *   test ROM COPRO_ROM
 *
 * ROM is test_rom.s, assembled. COPRO_ROM is the real one, tried here on the CPUs that the plug-in does
 * not offer yet.
 */

#include "Clock.hpp"
#include "Debug.hpp"

#include <cstdio>
#include <deque>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>

static int failures = 0;
static std::vector<uint8_t> test_rom;

static void check(const char *what, uint64_t got, uint64_t wanted)
{
	if (got != wanted)
	{
		std::printf("FAILED %s: &%llX, not &%llX\n", what, (unsigned long long)got, (unsigned long long)wanted);
		failures++;
	}
}

/* Keeps a record of what is done to it */
class RecordingTube : public TubePort
{
public:
	uint8_t read(int reg) override
	{
		record += "R" + std::to_string(reg) + " ";
		return uint8_t(0x90 + reg);
	}

	void write(int reg, uint8_t value) override
	{
		record += "W" + std::to_string(reg) + "=" + std::to_string(value) + " ";
	}

	uint8_t peek(int reg) const override
	{
		return uint8_t(0x90 + reg);
	}

	bool irq() const override
	{
		return irq_line;
	}

	bool nmi() const override
	{
		return nmi_line;
	}

	std::string record;
	bool irq_line = false;
	bool nmi_line = false;
};

static uint32_t peek_long(const Board &board, uint32_t address)
{
	return uint32_t(board.peek(address) << 24 | board.peek(address + 1) << 16 | board.peek(address + 2) << 8
		| board.peek(address + 3));
}

static void poke_words(Board &board, uint32_t address, const std::vector<uint16_t> &words)
{
	for (uint16_t word : words)
	{
		board.poke(address++, uint8_t(word >> 8));
		board.poke(address++, uint8_t(word));
	}
}

static void test_map(const char *cpu, int megabytes, uint32_t tube_base, uint32_t ram_end)
{
	RecordingTube tube;
	Settings settings;
	settings.cpu = cpu;
	settings.ram = megabytes;
	Board board(settings, tube);
	board.set_rom(test_rom);

	/* From a reset the ROM is at 0, over the RAM. The CPU's first instruction is at the ROM's own address. */
	check("ROM at 0", board.peek(2), test_rom[2]);
	check("write to the ROM at 0", board.poke(0, 1), false);
	board.restart();
	check("stack pointer", board.getA(7), 0x8000);
	check("start", board.getPC0(), 0xFFFF0008);
	check("ROM no longer at 0", board.peek(2), 0);
	if (!board.has_cache())		/* The times of a 68020 and 68030 are not exact */
	{
		check("time of a reset", board.time(), 40);
	}

	check("ROM", peek_long(board, 0xFFFF0004), 0xFFFF0008);
	check("ROM, where it is decoded", peek_long(board, tube_base + 0x10004), 0xFFFF0008);
	check("ROM repeats", board.peek(0xFFFF0000 + test_rom.size() + 7), 8);
	check("Tube", board.peek(0xFFFE0003), 0x93);
	check("Tube repeats", board.peek(tube_base + 0xFFFE), 0x96);
	check("RAM", board.poke(0x8000, 0x12), true);
	board.poke(ram_end - 1, 0x34);
	check("last byte", board.peek(ram_end - 1), 0x34);
	check("1 MB repeats", board.peek(0x108000), megabytes == 1 ? 0x12 : 0);
	check("ROM cannot be written", board.poke(0xFFFF0000, 0), false);

	/* What the CPU does: MOVE.W &FFFE0002,D0: MOVE.W D0,&FFFE0004: MOVE.L &FFFE0000,D1: MOVE.B &FFFE0003,D2:
	   CLR.B &FFFE0007: MOVE.L D1,&9001 (an address error) */
	poke_words(board, 0x8000, {0x3039, 0xFFFE, 0x0002, 0x33C0, 0xFFFE, 0x0004, 0x2239, 0xFFFE, 0x0000, 0x1439,
		0xFFFE, 0x0003, 0x4239, 0xFFFE, 0x0007, 0x23C1, 0x0000, 0x9001});
	poke_words(board, 0x0C, {0x0000, 0xA000});
	board.move_pc(0x8000);
	for (int n = 0; n < 6; n++)
	{
		board.step(INT64_MAX);
	}
	check("D2", board.getD(2) & 0xFF, 0x93);
	if (board.has_cache())
	{
		/* It uses each register for itself, and can write at an odd address */
		check("Tube accesses", tube.record == "R2 R3 W4=146 W5=147 R0 R1 R2 R3 R3 W7=0 ", true);
		check("D0", board.getD(0) & 0xFFFF, 0x9293);
		check("D1", board.getD(1), 0x90919293);
		check("long word at an odd address", peek_long(board, 0x9001), 0x90919293);
		/* MOVE.L &9001,D3: MOVE.W &9003,D4 */
		poke_words(board, 0x8000, {0x2639, 0x0000, 0x9001, 0x3839, 0x0000, 0x9003});
		board.move_pc(0x8000);
		board.step(INT64_MAX);
		board.step(INT64_MAX);
		check("D3", board.getD(3), 0x90919293);
		check("D4", board.getD(4) & 0xFFFF, 0x9293);
	}
	else
	{
		/* Only the 68000 reads before CLR writes */
		check("Tube accesses", tube.record == (board.has_vbr() ? "R2 W4=146 R0 R2 R3 W7=0 " : "R2 W4=146 R0 R2 R3 R7 W7=0 "), true);
		check("D0", board.getD(0) & 0xFFFF, 0x9292);
		check("D1", board.getD(1), 0x90909292);
		check("address error", board.getPC0(), 0xA000);
	}

	/* Interrupt levels */
	const struct
	{
		bool irq;
		bool nmi;
		uint32_t vector;
	} lines[] = {{true, false, 0x68}, {false, true, 0x74}, {true, true, 0x7C}};
	for (const auto &line : lines)
	{
		tube.irq_line = false;
		tube.nmi_line = false;
		board.sample_interrupts();
		poke_words(board, line.vector, {0x0000, 0xB000});
		poke_words(board, 0x8000, {0x4E71, 0x4E71, 0x4E71, 0x4E71, 0x4E71});
		board.setSR(0x2000);
		board.setA(7, 0x7000);
		board.move_pc(0x8000);
		board.step(INT64_MAX);
		tube.irq_line = line.irq;
		tube.nmi_line = line.nmi;
		board.sample_interrupts();
		for (int n = 0; n < 3 && board.getPC0() != 0xB000; n++)
		{
			board.step(INT64_MAX);
		}
		check("interrupt", board.getPC0(), 0xB000);
		check("its level", (board.getSR() >> 8) & 7, line.irq ? (line.nmi ? 7 : 2) : 5);
		poke_words(board, line.vector, {0, 0});
	}
}

/* A 68010 does not fetch a loop of two short instructions again. One that uses the Tube must give the same if
   it often has to wait, and the debugger must be able to leave it. Returns the time it takes. */
static int64_t run_loop(const char *cpu, int64_t at_once, std::string &record)
{
	RecordingTube tube;
	Settings settings;
	settings.cpu = cpu;
	Board board(settings, tube);
	board.set_rom(test_rom);
	board.restart();
	/* 1: MOVE.B (A1),(A0)+: DBRA D0,1b: MOVEQ #1,D1 */
	poke_words(board, 0x8000, {0x10D1, 0x51C8, 0xFFFC, 0x7201});
	board.setA(0, 0x9000);
	board.setA(1, 0xFFFE0005);
	board.setD(0, 99);
	board.setD(1, 0);
	board.move_pc(0x8000);
	const int64_t start = board.time();
	int64_t limit = at_once == 0 ? INT64_MAX : start;
	while (board.getD(1) == 0)
	{
		while (!board.step(limit))
		{
			limit += at_once;
		}
	}
	check("bytes of a loop", board.getA(0), 0x9064);
	check("last of them", board.peek(0x9063), 0x95);
	const int64_t taken = board.time() - start;

	poke_words(board, 0x8008, {0x7202});
	board.setA(0, 0x9000);
	board.setD(0, 99);
	board.move_pc(0x8000);
	for (int n = 0; n < 7; n++)
	{
		board.step(INT64_MAX);
	}
	board.move_pc(0x8008);
	board.step(INT64_MAX);
	check("leaving a loop", board.getD(1), 2);
	record = tube.record;
	return taken;
}

/* The times of a few instructions, one after another, worked out by hand from the manual */
static void test_fpu_time()
{
	FpuTime time;
	/* FADD.X FP1,FP0 and FMUL.X FP2,FP0: 56, and then 76 less the 17 that overlap */
	check("FADD", time.finish({0xF200, 0x0422, 0, 1, false}, 1000), 1056 - 35);
	check("FMUL after it", time.finish({0xF200, 0x0823, 0, 1, false}, 1021), 1056 + 76 - 17 - 55);
	/* FMOVE.D (A0),FP3 during the FMUL, and all of it if the result is to be rounded to double */
	check("FMOVE beside it", time.finish({0xF210, 0x5580, 0, 1, false}, 1060), 1060 + 42);
	time.reset();
	check("FMUL to double", time.finish({0xF200, 0x0823, 0x80, 1, false}, 0), 21);
	check("FMOVE after it", time.finish({0xF210, 0x5580, 0x80, 1, false}, 21), 94 - 36 + 42 - 6);
	/* FBcc needs the result */
	time.reset();
	time.finish({0xF200, 0x040E, 0x80, 1, false}, 0);
	check("FBEQ after FSIN", time.finish({0xF281, 0x0010, 0x80, 1, true}, 21), 394 + 18 + 20);
	time.reset();
	/* FMOVEM.X FP2-FP7,-(SP), FMOVE.D FP0,-(SP), FMOVE.L FP0,D0, FMOVE.L D0,FPCR */
	check("FMOVEM", time.finish({0xF227, 0xE0FC, 0x80, 6, false}, 0), 37 + 6 + 2 + 25 * 6);
	time.reset();
	check("FMOVE to memory", time.finish({0xF227, 0x7400, 0x80, 1, false}, 0), 50);
	check("FMOVE to D0", time.finish({0xF200, 0x6000, 0x80, 1, false}, 50), 50 + 108);
	check("FMOVE to FPCR", time.finish({0xF200, 0x9000, 0x80, 1, false}, 158), 158 + 28);
}

/* An FPU's instructions, with one that uses the Tube so that it can have to wait, and with no FPU */
static void test_fpu()
{
	for (int64_t at_once : {0, 1, 7, 50})
	{
		RecordingTube tube;
		Settings settings;
		settings.cpu = "68030";
		settings.fpu = true;
		Board board(settings, tube);
		board.set_rom(test_rom);
		board.restart();
		/* FMOVE.L #3,FP0: FADD.B &FFFE0002,FP0: FSQRT.X FP0: FMOVE.D FP0,&9000: MOVEQ #1,D1 */
		poke_words(board, 0x8000, {0xF23C, 0x4000, 0x0000, 0x0003, 0xF239, 0x5822, 0xFFFE, 0x0002, 0xF200, 0x0004,
			0xF239, 0x7400, 0x0000, 0x9000, 0x7201});
		board.setD(1, 0);
		board.move_pc(0x8000);
		const int64_t begin = board.time();
		int64_t limit = at_once == 0 ? INT64_MAX : begin;
		while (board.getD(1) == 0)
		{
			while (!board.step(limit))
			{
				limit += at_once;
			}
		}
		/* The byte is &92, which is -110, so this is the root of a negative number: not a number */
		check("Tube accesses", tube.record == "R2 ", true);
		check("root of a negative number", peek_long(board, 0x9000), 0x7FFFFFFF);
		/* 40 and then 8 during the next, 98, 110 of which 17 are during the one before, 48, and the MOVEQ */
		const int64_t taken = board.time() - begin;
		check("time of them", taken >= 40 + 98 + 93 + 48 && taken < 40 + 98 + 93 + 48 + 12, true);
		if (failures)
		{
			std::printf("took %lld\n", (long long) taken);
		}
	}

	RecordingTube tube;
	Settings settings;
	settings.cpu = "68030";
	Board board(settings, tube);
	board.set_rom(test_rom);
	board.restart();
	poke_words(board, 0x2C, {0x0000, 0xA000});
	poke_words(board, 0x8000, {0xF200, 0x0004});
	board.move_pc(0x8000);
	board.step(INT64_MAX);
	check("without an FPU", board.getPC0(), 0xA000);
}

/* A 68020 with its cache on keeps old instructions until it is told of new ones, but not if the debugger writes them */
static void test_cache()
{
	RecordingTube tube;
	Settings settings;
	settings.cpu = "68020";
	Board board(settings, tube);
	board.set_rom(test_rom);
	board.restart();
	/* MOVEQ #1,D1: MOVE.W #&7202,&8000 (the first instruction, to be MOVEQ #2,D1): BRA to the start */
	const std::vector<uint16_t> code = {0x7201, 0x33FC, 0x7202, 0x0000, 0x8000, 0x60F4};
	for (bool is_on : {false, true})
	{
		poke_words(board, 0x8000, code);
		board.setCACR(is_on ? 9 : 0);
		board.move_pc(0x8000);
		for (int n = 0; n < 4; n++)
		{
			board.step(INT64_MAX);
		}
		check("old instruction in the cache", board.getD(1), is_on ? 1 : 2);
	}
	board.setCACR(9);
	board.move_pc(0x8000);
	board.step(INT64_MAX);
	check("after it is cleared", board.getD(1), 2);
	poke_words(board, 0x8000, {0x7203});
	board.move_pc(0x8000);
	board.step(INT64_MAX);
	check("after the debugger writes it", board.getD(1), 3);
	board.write_ram(0x8001, 4);
	board.move_pc(0x8000);
	board.step(INT64_MAX);
	check("after it writes the RAM as a region", board.getD(1), 4);
}

static void test_loop(const char *cpu)
{
	std::string record;
	const int64_t time = run_loop(cpu, 0, record);
	for (int64_t at_once : {1, 3, 50})
	{
		std::string other;
		check("time of a loop that waits", run_loop(cpu, at_once, other), time);
		check("its use of the Tube", other == record, true);
	}
	std::printf("%s: 100 bytes from the Tube in a loop take %lld cycles\n", cpu, (long long)time);
}

/* A 68000 with the test ROM, and a made-up BBC */
class Machine
{
public:
	explicit Machine(const Settings &settings)
		: tube(settings, ula),
		debug(tube)
	{
		tube.board().set_rom(test_rom);
		tube.reset();
		tube.run_until(0);
	}

	/* Beebium calls at least once in 8 cycles, and before each use of the Tube */
	void advance(uint64_t cycles, uint64_t at_once)
	{
		const uint64_t end = now + cycles;
		while (now < end)
		{
			now = end - now < at_once ? end : now + at_once;
			tube.run_until(now);
		}
	}

	std::string text()
	{
		std::string line;
		for (int n = 0; n < 10000; n++)
		{
			advance(8, 8);
			if (ula.host_read(0) & 0x80)
			{
				const char c = char(ula.host_read(1));
				if (c == '\0')
				{
					return line;
				}
				line += c;
			}
		}
		return line + " (no end)";
	}

	beebium::TubeUla ula;
	Tube tube;
	Debug debug;
	uint64_t now = 0;
};

struct Result
{
	std::vector<uint8_t> seen;		/* What the BBC read */
	std::vector<uint8_t> ram;
	int64_t time;
	std::vector<uint8_t> nmi_sent;
	std::vector<uint8_t> irq_sent;	/* In pairs */
	std::vector<uint8_t> echo_sent;
	std::vector<uint8_t> echoed;
};

/* The BBC does things at random times, all at once: bytes through register 2, some interrupts, and an
   NMI every nmi_cycles of its own. A floppy disc's are 48 apart, which is 24 microseconds. */
static Result run_busy(const Settings &settings, uint64_t at_once, int nmi_cycles)
{
	Machine machine(settings);
	Result result;
	beebium::TubeUla &ula = machine.ula;
	check("text", machine.text() == "\n\r68000 plug-in test\n\n\r", true);
	ula.host_write(0, 0x8E);	/* Interrupts from 1 and 4, and NMIs */
	ula.host_write(3, 0x55);
	machine.advance(200, at_once);
	std::mt19937 random(1);
	uint64_t next_nmi = machine.now + 100;
	uint64_t next_other = machine.now;
	bool waiting = false;
	while (result.nmi_sent.size() < 4000)
	{
		const uint64_t next = std::min(next_nmi, next_other);
		machine.advance(next - machine.now, at_once);
		if (machine.now == next_nmi)
		{
			const uint8_t value = uint8_t(random());
			ula.host_write(5, value);
			result.nmi_sent.push_back(value);
			next_nmi += uint64_t(nmi_cycles);
			continue;
		}
		next_other += 1 + random() % 60;
		const uint8_t status = ula.host_read(2);
		result.seen.push_back(status);
		if (status & 0x80)
		{
			result.echoed.push_back(ula.host_read(3));
			waiting = false;
		}
		else if (!waiting)
		{
			const uint8_t value = uint8_t(random());
			ula.host_write(3, value);
			result.echo_sent.push_back(uint8_t(value + 1));
			waiting = true;
		}
		const int reg = random() % 2 ? 0 : 6;
		if (random() % 8 == 0 && (ula.host_read(uint8_t(reg)) & 0x40))
		{
			const uint8_t value = uint8_t(random());
			ula.host_write(uint8_t(reg + 1), value);
			result.irq_sent.push_back(reg == 0 ? 1 : 4);
			result.irq_sent.push_back(value);
		}
	}
	machine.advance(2000, at_once);
	if (ula.host_read(2) & 0x80)
	{
		result.echoed.push_back(ula.host_read(3));
	}
	result.ram = machine.tube.board().ram();
	result.time = machine.tube.board().time();
	return result;
}

/* Bytes stored by the ROM's interrupts, from a base up to a pointer */
static std::vector<uint8_t> stored(const Result &result, uint32_t base, uint32_t pointer)
{
	const uint8_t *p = &result.ram[pointer];
	const uint32_t end = uint32_t(p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]);
	return std::vector<uint8_t>(result.ram.begin() + base, result.ram.begin() + end);
}

/* Registers 1 and 4 can both be waiting, and then 4 is read first, so compare them separately */
static std::vector<uint8_t> only(const std::vector<uint8_t> &pairs, uint8_t reg)
{
	std::vector<uint8_t> values;
	for (size_t n = 0; n + 1 < pairs.size(); n += 2)
	{
		if (pairs[n] == reg)
		{
			values.push_back(pairs[n + 1]);
		}
	}
	return values;
}

static void test_busy(const char *cpu, int clock, int nmi_cycles)
{
	Settings settings;
	settings.cpu = cpu;
	settings.clock = clock * 1000;
	settings.ram = 1;
	const Result result = run_busy(settings, 8, nmi_cycles);
	check("bytes by NMI", stored(result, 0x10000, 0x900) == result.nmi_sent, true);
	const std::vector<uint8_t> irqs = stored(result, 0x20000, 0x904);
	check("register 1 by interrupt", only(irqs, 1) == only(result.irq_sent, 1), true);
	check("register 4 by interrupt", only(irqs, 4) == only(result.irq_sent, 4), true);
	check("echoes", result.echoed == result.echo_sent, true);
	std::printf("%s at %d MHz: %zu NMIs %d us apart, %zu interrupts, %zu echoes\n", cpu, clock, result.nmi_sent.size(), nmi_cycles / 2, irqs.size() / 2,
		result.echoed.size());
	for (uint64_t at_once : {1, 3})
	{
		const Result other = run_busy(settings, at_once, nmi_cycles);
		check("the same however often it is called", other.seen == result.seen && other.ram == result.ram
			&& other.echoed == result.echoed, true);
	}
}

static void test_reset()
{
	Settings settings;
	Machine machine(settings);
	machine.text();
	machine.ula.host_write(0, 0xA0);	/* P: hold the co-processor in reset */
	const int64_t time = machine.tube.board().time();
	machine.advance(1000, 8);
	check("held in reset", machine.tube.board().time() - time < 200, true);
	machine.ula.host_write(0, 0x20);
	check("starts again", machine.text() == "\n\r68000 plug-in test\n\n\r", true);
	machine.tube.reset();
	machine.now = 0;
	machine.tube.run_until(0);
	check("Beebium's reset", machine.text() == "\n\r68000 plug-in test\n\n\r", true);
	/* The clock keeps to the BBC's: 4 cycles for each of its own */
	const int64_t before = machine.tube.board().time();
	machine.advance(100000, 8);
	const int64_t taken = machine.tube.board().time() - before;
	check("speed", taken > 399900 && taken < 400100, true);
}

/* Every speed keeps to the BBC's clock, those that are not whole numbers of its cycles too */
static void test_clocks()
{
	for (const Grade &grade : GRADES)
	{
		Settings settings;
		settings.clock = grade.khz;
		Machine machine(settings);
		machine.text();
		const int64_t before = machine.tube.board().time();
		machine.advance(200000, 8);	/* A tenth of a second */
		const int64_t wrong = machine.tube.board().time() - before - grade.khz * 100;
		check(grade.name, wrong > -200 && wrong < 200, true);
		check("the speed that Beebium shows", beebium::nominal_clock_hz(Tube::timing(grade.khz)) == uint64_t(grade.khz) * 1000, true);
	}
	const struct
	{
		const char *cpu, *fastest, *too_fast;
	} cpus[] = {{"68000", "20", "25"}, {"68010", "16.67", "20"}, {"68020", "33.33", "40"}, {"68030", "50", "60"}};
	for (const auto &one : cpus)
	{
		check(one.cpu, clock_problem(one.cpu, "8").empty() && clock_problem(one.cpu, one.fastest).empty(), true);
		check(one.cpu, clock_problem(one.cpu, one.too_fast).empty(), false);
	}
}

static size_t register_index(const Debug &debug, const std::string &name)
{
	const auto &registers = debug.cpu_descriptor().registers;
	for (size_t n = 0; n < registers.size(); n++)
	{
		if (registers[n].name == name)
		{
			return n;
		}
	}
	return registers.size();
}

static void test_debugger(const char *cpu)
{
	Settings settings;
	settings.cpu = cpu;
	Machine machine(settings);
	Debug &debug = machine.debug;
	Board &board = machine.tube.board();
	machine.text();
	machine.advance(100, 8);
	debug.pause();
	/* A loop: MOVE.W D0,&9000: ADDQ.L #1,D0: MOVE.B &9001,D1: MOVE.B &FFFE0002,D2: BRA */
	poke_words(board, 0x8000, {0x33C0, 0x0000, 0x9000, 0x5280, 0x1239, 0x0000, 0x9001, 0x1439, 0xFFFE, 0x0002, 0x60EA});
	const size_t pc = register_index(debug, "PC");
	const size_t d0 = register_index(debug, "D0");
	debug.set_register_value(pc, 0x8000);
	debug.set_register_value(d0, 0x1234);
	check("D0 set", debug.register_value(d0), 0x1234);
	const char *others[] = {"D7", "A0", "A7", "USP", "SSP"};
	for (const char *name : others)
	{
		debug.set_register_value(register_index(debug, name), 0x7000);
		check(name, debug.register_value(register_index(debug, name)), 0x7000);
	}
	debug.set_register_value(register_index(debug, "SR"), 0x2715);
	check("SR", debug.register_value(register_index(debug, "SR")), 0x2715);

	const struct
	{
		const char *name;
		bool is_there;
	} newer[] = {{"VBR", board.has_vbr()}, {"SFC", board.has_vbr()}, {"DFC", board.has_vbr()}, {"CAAR", board.has_cache()}};
	for (const auto &[name, is_there] : newer)
	{
		const size_t index = register_index(debug, name);
		check(name, index < debug.cpu_descriptor().registers.size(), is_there);
		if (is_there)
		{
			debug.set_register_value(index, 5);
			check(name, debug.register_value(index), 5);
			debug.set_register_value(index, 0);
		}
	}

	const uint64_t sequence = debug.sequence();
	const uint64_t taken = debug.step_instruction();
	check("time of a step", board.has_cache() ? taken > 0 && taken < 16 : taken == 16, true);
	check("PC after a step", debug.register_value(pc), 0x8006);
	check("sequence", debug.sequence() > sequence, true);
	machine.advance(1000, 8);
	check("still paused", debug.register_value(pc), 0x8006);

	/* The breakpoint is at an instruction that must often wait for the Tube, and counts once for each */
	int hits = 0;
	debug.set_breakpoint_hit_callback([&](const beebium::BreakpointEntry &, uint32_t at)
	{
		hits++;
		check("breakpoint", at, 0x800E);
		if (hits == 1000)
		{
			debug.pause();
		}
	});
	beebium::BreakpointEntry breakpoint{};
	breakpoint.start = 0x800E;
	breakpoint.end = 0x800F;
	debug.set_breakpoint_entries({breakpoint});
	debug.resume();
	machine.advance(50000, 1);
	check("breakpoints", hits, 1000);
	check("stopped at it", debug.register_value(pc), 0x800E);
	check("times round the loop", debug.register_value(d0), 0x1234 + 1000);
	debug.step_over_breakpoints_once();
	debug.resume();
	machine.advance(board.has_cache() ? 4 : 12, 1);		/* Less than the loop takes */
	check("goes on", hits, 1000);
	check("past it", debug.register_value(pc) != 0x800E, true);
	debug.set_breakpoint_entries({});
	debug.pause();

	std::string record;
	debug.set_watchpoint_hit_callback([&](const beebium::WatchpointEntry &, uint32_t address, uint8_t value, bool is_write, uint32_t at)
	{
		char text[60];
		std::snprintf(text, sizeof text, "%c%X=%02X@%X ", is_write ? 'W' : 'R', address, value, at);
		record += text;
	});
	beebium::WatchpointEntry watchpoint{};
	watchpoint.start = 0x9001;
	watchpoint.end = 0x9002;
	watchpoint.type = beebium::WATCH_BOTH;
	debug.set_watchpoint_entries({watchpoint});
	debug.set_register_value(pc, 0x8000);
	debug.set_register_value(d0, 0xABCD);
	for (int n = 0; n < 5; n++)
	{
		debug.step_instruction();
	}
	check("watchpoints", record == "W9001=CD@8000 R9001=CD@8008 ", true);
	if (failures)
	{
		std::printf("%s\n", record.c_str());
	}
	debug.set_watchpoint_entries({});

	const auto regions = debug.get_memory_regions();
	check("regions", regions.size(), 3);
	const uint32_t top = board.has_cache() ? 0xFFF80000 : 0x380000;
	check("Tube's region", regions[1].base_address, top + 0x60000);
	check("region", debug.peek_region("rom", top + 0x70007), 8);
	debug.write_region("ram", 0x9000, 0x77);
	check("write to a region", debug.peek(0x9000), 0x77);
	bool refused = false;
	try
	{
		debug.write_region("rom", top + 0x70000, 0);
	}
	catch (const std::invalid_argument &)
	{
		refused = true;
	}
	check("write to the ROM refused", refused, true);
}

/* Calls by TRAP #12, as what an exception puts on the stack is not the same on every CPU. This writes a string
   after the instruction, of even or odd length, and a character that is in the call's number, and makes
   a call that does not exist. */
static void test_trap(Machine &machine, const char *cpu)
{
	Board &board = machine.tube.board();
	poke_words(board, 0x8000, {
		0x207C, 0x0000, 0x0001,		/* MOVE.L #1,A0 */
		0x4E4C, 0x4100,				/* TRAP #12, "A" */
		0x4E4C, 0x4243, 0x0000,		/* TRAP #12, "BC" */
		0x207C, 0x0000, 0x0999,		/* MOVE.L #&999,A0 */
		0x4E4C, 0x59C7, 0x55C6,		/* TRAP #12: SVS D7: SCS D6 */
		0x207C, 0x0000, 0x0144,		/* MOVE.L #&144,A0 */
		0x4E4C, 0x59C5,				/* TRAP #12: SVS D5 */
		0x207C, 0x0000, 0x0100,		/* MOVE.L #&100,A0 */
		0x4E4C, 0x60FE});			/* TRAP #12: BRA to itself */
	const uint32_t stack = board.getA(7);
	board.move_pc(0x8000);
	check("text by TRAP", machine.text() == "ABCD", true);
	machine.advance(1000, 8);
	check("error's flag", board.getD(7) & 0xFF, 0xFF);
	check("no carry", board.getD(6) & 0xFF, 0);
	check("no error", board.getD(5) & 0xFF, 0);
	check("error's number", peek_long(board, board.getD(0)) >> 16, 0x1E6);
	check("stack after TRAP", board.getA(7), stack);
	if (failures)
	{
		std::printf("in TRAP on %s\n", cpu);
	}
}

/* The CoPro ROM says at the start which CPU and how much memory it has found */
static void test_copro_rom(const std::vector<uint8_t> &rom)
{
	using moira::CPUModel;
	const struct
	{
		CPUModel model;
		const char *name;
		bool fpu;
		uint32_t features;	/* As in mosapi.h: 1 for an FPU, 2 for an MMU, 4 for caches. A 68EC030 also takes the
							   instruction that looks for an MMU, so it seems to have one. */
	} cpus[] = {{CPUModel::M68000, "68000", false, 0}, {CPUModel::M68010, "68010", false, 0}, {CPUModel::M68EC020, "68020", false, 4},
		{CPUModel::M68020, "68020", true, 5}, {CPUModel::M68030, "68030", true, 7},
		{CPUModel::M68EC030, "68030", false, 6}, {CPUModel::M68030, "68030", false, 6}, {CPUModel::M68LC040, "68040", false, 6},
		{CPUModel::M68040, "68040", false, 7}};
	const struct
	{
		int megabytes;
		const char *shown;
		const char *all;	/* With enough address lines to have the Tube above it */
	} sizes[] = {{1, "1024K", "1024K"}, {4, "3968K", "4096K"}, {16, "16256K", "16384K"}};
	for (const auto &cpu : cpus)
	{
		for (const auto &size : sizes)
		{
			Settings settings;
			settings.ram = size.megabytes;
			settings.cpu = cpu.fpu ? cpu.name : "68000";
			settings.fpu = cpu.fpu;
			Machine machine(settings);
			Board &board = machine.tube.board();
			board.set_rom(rom);
			board.setModel(cpu.model);
			machine.tube.reset();
			machine.tube.run_until(0);
			const std::string text = machine.text();
			const std::string wanted = std::string("\n\rUniversal CoPro ") + cpu.name + " "
				+ (cpu.fpu ? size.all : size.shown) + "\n\n\r";
			check("CoPro ROM's text", text == wanted || text == "\r\n" + wanted.substr(2), true);
			/* The table of calls is the first of the ROM's data, at &400 */
			check("table's version", peek_long(board, 0x400), 3);
			check(cpu.name, peek_long(board, 0x400 + 4 * 21), uint32_t(std::stoi(cpu.name)));
			check("its features", peek_long(board, 0x400 + 4 * 22), cpu.features);
			if (failures)
			{
				std::printf("%s %d MB says %s\n", cpu.name, size.megabytes, text.c_str());
			}
			test_trap(machine, cpu.name);
		}
	}
}

static std::vector<uint8_t> read_file(const char *path)
{
	std::ifstream file(path, std::ios::binary);
	return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

int main(int count, char **arguments)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 0);
	if (count != 3)
	{
		std::puts("test ROM COPRO_ROM");
		return 2;
	}
	test_rom = read_file(arguments[1]);
	test_cache();
	test_fpu_time();
	test_fpu();
	for (const char *cpu : {"68000", "68010", "68020", "68030"})
	{
		const bool is_wide = std::string(cpu) >= "68020";
		test_map(cpu, 1, is_wide ? 0xFFFE0000 : 0x3E0000, 0x100000);
		test_map(cpu, 4, is_wide ? 0xFFFE0000 : 0x3E0000, is_wide ? 0x400000 : 0x3E0000);
		test_map(cpu, 16, is_wide ? 0xFFFE0000 : 0xFE0000, is_wide ? 0x1000000 : 0xFE0000);
		test_loop(cpu);
		test_busy(cpu, 8, 48);	/* A floppy disc's speed. This leaves an 8 MHz CPU little time for the rest. */
		test_busy(cpu, 8, 96);
		test_busy(cpu, 16, 48);
		test_debugger(cpu);
		if (failures)
		{
			std::printf("with a %s\n", cpu);
		}
	}
	test_reset();
	test_clocks();
	test_copro_rom(read_file(arguments[2]));
	std::puts(failures ? "FAILED" : "All passed");
	return failures != 0;
}
