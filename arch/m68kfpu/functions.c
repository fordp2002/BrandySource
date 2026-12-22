/*
 * functions.c - mathematical functions by the 68881 or 68882, and what the compiler cannot do itself
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The mathematical functions are instructions here, and take the place of fdlibm's. Their results can
 * differ from fdlibm's in the last bit, as they are worked out with more bits before they are rounded.
 * The rest of fdlibm, atan2() and pow(), uses them.
 */

/* A function that is one instruction. The number is read from where the caller put it. */
#define BY_INSTRUCTION(name, instruction) \
	double name(double x); \
	double name(double x) \
	{ \
		double result; \
		__asm__(instruction ".d %1, %0" : "=f" (result) : "m" (x)); \
		return result; \
	}

BY_INSTRUCTION(__ieee754_acos, "facos")
BY_INSTRUCTION(__ieee754_asin, "fasin")
BY_INSTRUCTION(__ieee754_exp, "fetox")
BY_INSTRUCTION(__ieee754_log, "flogn")
BY_INSTRUCTION(__ieee754_log10, "flog10")
BY_INSTRUCTION(__ieee754_sqrt, "fsqrt")
BY_INSTRUCTION(atan, "fatan")
BY_INSTRUCTION(cos, "fcos")
BY_INSTRUCTION(fabs, "fabs")
BY_INSTRUCTION(sin, "fsin")
BY_INSTRUCTION(tan, "ftan")

double floor(double x);
double __floatdidf(long long value);
double __floatundidf(unsigned long long value);
long long __fixdfdi(double value);
unsigned long long __fixunsdfdi(double value);

/* The instruction for a whole number rounds towards 0 */
double floor(double x)
{
	double whole;
	__asm__("fintrz.x %1, %0" : "=f" (whole) : "f" (x));
	return whole > x ? whole - 1.0 : whole;
}

#define TWO_TO_32 4294967296.0
#define TWO_TO_31 2147483648.0
#define TWO_TO_63 9223372036854775808.0

/* Conversions of 64-bit whole numbers, which the compiler calls by these names. Most fit in 32 bits. Both
   halves of others become doubles exactly, so there is one rounding. */
double __floatdidf(long long value)
{
	const int high = value >> 32;
	const unsigned int low = value;
	if (high == (int)low >> 31)
	{
		return (int)low;
	}
	return high * TWO_TO_32 + low;
}

double __floatundidf(unsigned long long value)
{
	const unsigned int high = value >> 32;
	const unsigned int low = value;
	return high * TWO_TO_32 + low;
}

unsigned long long __fixunsdfdi(double value)
{
	const unsigned int high = value / TWO_TO_32;
	const unsigned int low = value - high * TWO_TO_32;
	return (unsigned long long)high << 32 | low;
}

/* A number that is out of range gives the nearest that is in it, as the 68882's own conversions do.
   Brandy counts on that. */
long long __fixdfdi(double value)
{
	if (value < TWO_TO_31 && value > -TWO_TO_31)
	{
		return (int)value;
	}
	if (value <= -TWO_TO_63)
	{
		return -0x7FFFFFFFFFFFFFFFLL - 1;
	}
	if (value >= TWO_TO_63)
	{
		return 0x7FFFFFFFFFFFFFFFLL;
	}
	return value < 0.0 ? -__fixunsdfdi(-value) : __fixunsdfdi(value);
}
