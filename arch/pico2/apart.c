/*
 * apart.c - adds doubles whose exponents are 33 apart, for add.s
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * GCC's library shifts the smaller one right by 33 bits, and keeps only the first of the bits that go, and whether
 * there were others. If the signs differ the result can then move left by one, and the second of those bits is the
 * one to round by, but it has gone.
 */

typedef unsigned long long bits;

#define GUARD 10		/* More bits, below a double's */
#define FRACTION_BITS 52
#define FRACTION ((1ULL << FRACTION_BITS) - 1)
#define SIGN (1ULL << 63)
#define INFINITE 0x7FF
#define APART 33

typedef union
{
	double value;
	bits all;
} double_bits;

double __real___aeabi_dadd(double x, double y);

double add_apart(double x, double y)
{
	const bits half = 1 << (GUARD - 1);
	double_bits large;
	double_bits small;
	int large_exponent;
	int small_exponent;
	bits lost;
	bits sum;
	large.value = x;
	small.value = y;
	if ((large.all & ~SIGN) < (small.all & ~SIGN))
	{
		large.value = y;
		small.value = x;
	}
	large_exponent = large.all >> FRACTION_BITS & INFINITE;
	small_exponent = small.all >> FRACTION_BITS & INFINITE;
	sum = small.all & FRACTION;
	if (small_exponent == 0)
	{
		small_exponent = 1;
	}
	else
	{
		sum |= FRACTION + 1;
	}
	if (large_exponent - small_exponent != APART || large_exponent == INFINITE || ((large.all ^ small.all) & SIGN) == 0)
	{
		return __real___aeabi_dadd(x, y);
	}
	sum <<= GUARD;
	lost = (sum & ((1ULL << APART) - 1)) != 0;
	sum = (((large.all & FRACTION) | (FRACTION + 1)) << GUARD) - (sum >> APART | lost);
	if (sum >> (FRACTION_BITS + GUARD) == 0)
	{
		sum <<= 1;
		large_exponent--;
	}
	lost = sum & (2 * half - 1);
	sum >>= GUARD;
	if (lost > half || (lost == half && (sum & 1)))
	{
		sum++;
	}
	/* The top bit of sum adds one to the exponent, and rounding up can add another */
	large.all = (large.all & SIGN) | (((bits)(large_exponent - 1) << FRACTION_BITS) + sum);
	return large.value;
}
