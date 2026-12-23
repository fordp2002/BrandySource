/*
 * Clock.hpp - the speeds that the 68000 family was sold in, and the fastest of each CPU
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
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
 * A CPU can run more slowly than it was sold for, but not faster. The 68000 was sold at 4 and 6 MHz too,
 * but those leave too little time for each byte from a floppy disc.
 */

#pragma once

#include <string>

struct Grade
{
	const char *name;	/* In MHz, as in manifest.json */
	int khz;
};

inline constexpr Grade GRADES[] = {{"8", 8000}, {"10", 10000}, {"12.5", 12500}, {"16", 16000}, {"16.67", 16670}, {"20", 20000},
	{"25", 25000}, {"33.33", 33330}, {"40", 40000}, {"50", 50000}};

/* 0 if there is no such speed */
inline int clock_khz(const std::string &name)
{
	for (const Grade &grade : GRADES)
	{
		if (name == grade.name)
		{
			return grade.khz;
		}
	}
	return 0;
}

inline std::string fastest_clock(const std::string &cpu)
{
	return cpu == "68030" ? "50" : cpu == "68020" ? "33.33" : cpu == "68010" ? "16.67" : "20";
}

/* What is wrong with a speed for this CPU, or nothing */
inline std::string clock_problem(const std::string &cpu, const std::string &clock)
{
	const int khz = clock_khz(clock);
	if (khz == 0)
	{
		return "clock cannot be " + clock;
	}
	if (khz > clock_khz(fastest_clock(cpu)))
	{
		return "the fastest " + cpu + " was " + fastest_clock(cpu) + " MHz, so clock cannot be " + clock;
	}
	return "";
}
