/*
 * rounded.c - for a PC: mathematical functions whose results are rounded properly
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * clibmath.c with these is what a 68882 should give. They work out many more bits than a double has, and
 * then round once. See clibmath.c for how to compile it.
 */

#include <quadmath.h>

#define ROUNDED(name, function) \
	double name(double x) \
	{ \
		return function(x); \
	}

ROUNDED(__ieee754_acos, acosq)
ROUNDED(__ieee754_asin, asinq)
ROUNDED(__ieee754_exp, expq)
ROUNDED(__ieee754_log, logq)
ROUNDED(__ieee754_log10, log10q)
ROUNDED(__ieee754_sqrt, sqrtq)
ROUNDED(atan, atanq)
ROUNDED(cos, cosq)
ROUNDED(fabs, fabsq)
ROUNDED(floor, floorq)
ROUNDED(sin, sinq)
ROUNDED(tan, tanq)
