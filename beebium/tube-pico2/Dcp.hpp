/*
 * Dcp.hpp - the Raspberry Pi Pico 2's double-precision coprocessor
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * It holds two numbers, X and Y, each taken apart into its fraction, its exponent and what kind it is. A program adds,
 * multiplies and so on with a fixed sequence of its instructions, some of which are the CPU's own: section 3.6.2 of the
 * RP2350 datasheet has the list. This has those that sequences for doubles use.
 *
 * The datasheet says what each instruction does, but not how the values that go to and from the CPU are scaled, nor what
 * is in the two tables of first approximations. Both are worked out here from the sequences that Raspberry Pi publish.
 */

#pragma once

#include <cstdint>

class Dcp
{
public:
	/* The two halves of an instruction, and the CPU's registers that it names. Returns false if this does not have it. */
	bool execute(uint32_t first, uint32_t second, uint32_t &low, uint32_t &high, uint32_t &flags);

private:
	struct Number
	{
		uint64_t fraction = 0;	/* 1 is 1 << 62 */
		int exponent = 0;	/* As in a double, but it can be outside the limits of one */
		bool is_negative = false;
		bool is_zero = false;
		bool is_infinite = false;
		bool is_nan = false;
	};

	static Number unpack(uint64_t bits);
	bool write(uint32_t operation, uint64_t value);
	bool read(uint32_t operation, uint64_t &value);
	bool operate(uint32_t operation);
	void compare();
	void add(bool subtract);
	void round();
	uint64_t pack(bool is_nan, bool is_infinite, bool is_zero, bool is_negative) const;
	uint64_t packed_sum(bool subtract) const;
	int64_t whole(int64_t lowest, int64_t highest) const;
	uint32_t comparison() const;

	Number x_;
	Number y_;
	uint64_t converted_ = 0;	/* The double that is to become an integer */
	int order_ = 0;			/* Of the magnitudes of X and Y: -1, 0 or 1 */
	bool sum_is_negative_ = false;
};
