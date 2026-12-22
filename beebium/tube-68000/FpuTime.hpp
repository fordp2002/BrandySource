/*
 * FpuTime.hpp - how long a 68882 takes
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Moira gives a floating point unit's results, but no time for them. These times are from section 8 of
 * Motorola's MC68881/MC68882 User's Manual, first edition, for a CPU with its instructions in its cache and
 * memory that never makes it wait. They are for ordinary numbers: 0, infinity and very small numbers are
 * timed as if they were ordinary.
 *
 * The CPU goes on with its next instructions while the FPU finishes one, and the FPU can begin to fetch
 * the number for its next one. The manual gives each instruction a head, which can overlap the one
 * before it, and a tail, in which the CPU is free.
 */

#pragma once

#include <cstdint>

class FpuTime
{
public:
	struct Instruction
	{
		uint16_t opcode;
		uint16_t extension;	/* The word after it */
		uint32_t control;	/* The FPU's control register, for the precision */
		int registers;		/* How many an FMOVEM moves */
		bool branched;
	};

	/* Returns when the CPU can begin its next instruction, given when it began this one */
	int64_t finish(const Instruction &instruction, int64_t start);

	void reset()
	{
		free_ = 0;
		result_ = -1;
	}

private:
	int64_t free_ = 0;		/* When the FPU has finished everything */
	int result_ = -1;		/* The register that its last calculation is for */
};
