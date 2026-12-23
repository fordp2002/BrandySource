/*
 * FpuTime.cpp - how long a 68882 takes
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
 */

#include "FpuTime.hpp"

#include <algorithm>

/* What the CPU and the FPU spend on one instruction: see FpuTime.hpp */
struct Time
{
	int head;
	int tail;
	int total;
};

/* The formats of numbers in memory, as in the instructions */
enum
{
	LONG_WORD,
	SINGLE,
	EXTENDED,
	PACKED,
	WORD,
	DOUBLE,
	BYTE,
	PACKED_BY_REGISTER
};

static const int ROUNDING = 18;		/* More for a result rounded to single or double */

/* The manual's table 8-3, for a number that is already in a register. Not in the table are the operations
   that the 68882 does not have. */
static int calculation(int operation)
{
	switch (operation)
	{
		case 0x01:	/* FINT */
		case 0x03:	/* FINTRZ */
		{
			return 58;
		}
		case 0x02:	/* FSINH */
		{
			return 690;
		}
		case 0x04:	/* FSQRT */
		{
			return 110;
		}
		case 0x06:	/* FLOGNP1 */
		{
			return 574;
		}
		case 0x08:	/* FETOXM1 */
		{
			return 548;
		}
		case 0x09:	/* FTANH */
		{
			return 664;
		}
		case 0x0A:	/* FATAN */
		{
			return 406;
		}
		case 0x0C:	/* FASIN */
		{
			return 584;
		}
		case 0x0D:	/* FATANH */
		{
			return 696;
		}
		case 0x0E:	/* FSIN */
		case 0x1D:	/* FCOS */
		{
			return 394;
		}
		case 0x0F:	/* FTAN */
		{
			return 476;
		}
		case 0x10:	/* FETOX */
		{
			return 500;
		}
		case 0x11:	/* FTWOTOX */
		case 0x12:	/* FTENTOX */
		{
			return 570;
		}
		case 0x14:	/* FLOGN */
		{
			return 528;
		}
		case 0x15:	/* FLOG10 */
		case 0x16:	/* FLOG2 */
		{
			return 584;
		}
		case 0x19:	/* FCOSH */
		{
			return 610;
		}
		case 0x1C:	/* FACOS */
		{
			return 628;
		}
		case 0x1E:	/* FGETEXP */
		{
			return 48;
		}
		case 0x1F:	/* FGETMAN */
		{
			return 34;
		}
		case 0x20:	/* FDIV */
		{
			return 108;
		}
		case 0x21:	/* FMOD */
		{
			return 75;
		}
		case 0x22:	/* FADD */
		case 0x28:	/* FSUB */
		{
			return 56;
		}
		case 0x23:	/* FMUL */
		{
			return 76;
		}
		case 0x24:	/* FSGLDIV */
		{
			return 74;
		}
		case 0x25:	/* FREM */
		{
			return 105;
		}
		case 0x26:	/* FSCALE */
		{
			return 46;
		}
		case 0x27:	/* FSGLMUL */
		{
			return 64;
		}
		case 0x3A:	/* FTST */
		{
			return 36;
		}
		default:	/* FABS, FNEG, FCMP and FSINCOS */
		{
			break;
		}
	}
	return (operation & 0x78) == 0x30 ? 454 : 38;
}

/* The time to work out the address of a number in memory, from the manual's table for an instruction
   in the cache. (An)+ and -(An) take 6. */
static int address_time(int opcode)
{
	const int mode = (opcode >> 3) & 7;
	const int which = opcode & 7;
	if (mode < 2)
	{
		return 0;
	}
	if (mode == 7)
	{
		static const int times[] = {2, 4, 2, 4, 0, 0, 0, 0};
		return times[which];
	}
	static const int times[] = {0, 0, 2, 6, 6, 2, 4, 0};
	return times[mode];
}

/* An operation, or a move to a register */
static Time operation_time(int opcode, int extension, bool is_rounded, bool can_overlap)
{
	const bool in_memory = extension & 0x4000;
	const int format = (extension >> 10) & 7;
	const int operation = extension & 0x7F;
	const bool is_dyadic = (operation >= 0x20 && operation < 0x30) || operation == 0x38;
	const bool is_test = operation == 0x38 || operation == 0x3A;
	if (operation == 0)
	{
		if (!in_memory)
		{
			return can_overlap ? Time{21, 0, 21} : Time{0, 0, 21};
		}
		static const Time moves[] = {{21, 8, 48}, {34, 0, 34}, {46, 0, 46}, {13, 809, 891}, {21, 8, 48}, {40, 0, 40},
			{21, 8, 48}, {13, 809, 891}};
		Time time = moves[format];
		if (time.head == time.total && !can_overlap)
		{
			time.head -= 6;
			time.tail = 6;
		}
		time.head += address_time(opcode);
		time.total += address_time(opcode);
		return time;
	}
	Time time = {17, 0, calculation(operation)};
	time.tail = std::max(time.total - 21, 0);
	if (in_memory)
	{
		static const int heads[] = {21, 30, 42, 13, 21, 36, 21, 13};
		time.head = heads[format];
		if (format == SINGLE || format == DOUBLE || format == EXTENDED)
		{
			time.tail += 3;
			time.total += format == SINGLE ? 13 : format == DOUBLE ? 19 : 25;
		}
		else if (format == PACKED)
		{
			time.tail += is_dyadic ? 792 : 794;
			time.total += is_dyadic ? 853 : 855;
		}
		else
		{
			time.tail += is_dyadic ? 19 : 11;
			time.total += is_dyadic ? 38 : 30;
		}
		time.head += address_time(opcode);
		time.total += address_time(opcode);
		if ((opcode & 0x38) == 0)
		{
			time.total -= 5;		/* From a data register */
		}
	}
	if (is_rounded && !is_test)
	{
		time.tail += ROUNDING;
		time.total += ROUNDING;
	}
	return time;
}

static Time store_time(int opcode, int extension, bool can_overlap)
{
	static const int stores[] = {110, 38, 50, 2006, 110, 44, 110, 2020};
	const int format = (extension >> 10) & 7;
	const int total = stores[format] + address_time(opcode) - ((opcode & 0x38) == 0 ? 2 : 0);
	return {can_overlap ? total : 0, 0, total};
}

/* Moves of the data registers together, or of the control registers */
static int move_multiple_time(const FpuTime::Instruction &instruction)
{
	const int extension = instruction.extension;
	const int address = address_time(instruction.opcode);
	const bool is_store = extension & 0x2000;
	const bool in_register = (instruction.opcode & 0x30) == 0;
	if (extension & 0x4000)
	{
		const int list = extension & 0x0800 ? 14 : 0;	/* The list is in a data register */
		return address + 2 + list + (is_store ? 37 + 25 * instruction.registers : 35 + 31 * instruction.registers);
	}
	if (instruction.registers > 1)
	{
		return address + 27 + 6 * instruction.registers;
	}
	return address + (in_register ? (is_store ? 31 : 28) : 33);
}

/* Instructions that need the FPU to be idle, and keep the CPU to the end */
static int control_time(const FpuTime::Instruction &instruction)
{
	switch ((instruction.opcode >> 6) & 7)
	{
		case 1:		/* FScc, FDBcc and FTRAPcc */
		{
			return (instruction.opcode & 0x38) == 0 ? 18 : 22 + address_time(instruction.opcode);
		}
		case 2:		/* FBcc, and FNOP */
		case 3:
		{
			return instruction.branched ? 20 : 18;
		}
		default:	/* FSAVE and FRESTORE, of an FPU that is doing nothing */
		{
			return 80 + address_time(instruction.opcode);
		}
	}
}

int64_t FpuTime::finish(const Instruction &instruction, int64_t start)
{
	const int kind = instruction.extension >> 13;
	const bool is_general = ((instruction.opcode >> 6) & 7) == 0;
	if (!is_general || kind == 1 || kind > 3)
	{
		free_ = std::max(start, free_) + (is_general ? move_multiple_time(instruction) : control_time(instruction));
		result_ = -1;
		return free_;
	}

	const bool is_rounded = instruction.control & 0xC0;
	const int source = (instruction.extension >> 10) & 7;
	const int destination = (instruction.extension >> 7) & 7;
	const int operation = instruction.extension & 0x7F;
	const bool is_store = kind == 3;
	const bool is_constant = kind == 2 && source == 7;
	const bool is_move = is_store || (!is_constant && operation == 0);

	/* A move can be done during a calculation, but not of its result, nor if it has to be rounded */
	const bool needs_result = (kind == 0 && source == result_) || destination == result_;
	const bool can_overlap = !needs_result && !is_rounded;
	const Time time = is_store ? store_time(instruction.opcode, instruction.extension, can_overlap)
		: is_constant ? Time{10, 0, 32}
		: operation_time(instruction.opcode, instruction.extension, is_rounded, can_overlap);
	/* What is all head can begin and end while the FPU is still busy */
	const int64_t begin = time.head == time.total ? start : std::max(start, free_ - time.head);
	free_ = std::max(free_, begin + time.total);
	if (!is_move)
	{
		result_ = destination;
	}
	return begin + time.total - time.tail;
}
