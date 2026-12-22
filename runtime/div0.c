/*
 * div0.c - what an integer division by 0 gives, in a program with no __div0() of its own
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * GCC's 32-bit division routines and the 64-bit ones in int64.c go to __div0() when the divisor
 * is 0. Brandy has its own, which gives BASIC's error.
 */

int __div0(void)
{
	return 0;
}
