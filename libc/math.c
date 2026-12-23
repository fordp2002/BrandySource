/*
 * math.c - the functions fdlibm leaves to its caller, and small ones it was not worth copying
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include <math.h>

typedef unsigned int uint32;

typedef union
{
	double value;
	struct
	{
#if defined(__x86_64__) || defined(__ARM_EABI__) || defined(__ns32k__)
		uint32 low;
		uint32 high;
#else
		uint32 high;	/* Doubles have their high word first on the ARM2 and the 68000. */
		uint32 low;
#endif
	} part;
} double_words;

double __ieee754_acos(double x);
double __ieee754_asin(double x);
double __ieee754_atan2(double y, double x);
double __ieee754_cosh(double x);
double __ieee754_exp(double x);
double __ieee754_log(double x);
double __ieee754_log10(double x);
double __ieee754_pow(double x, double y);
double __ieee754_sinh(double x);
double __ieee754_sqrt(double x);

double acos(double x)
{
	return __ieee754_acos(x);
}

double asin(double x)
{
	return __ieee754_asin(x);
}

double atan2(double y, double x)
{
	return __ieee754_atan2(y, x);
}

double cosh(double x)
{
	return __ieee754_cosh(x);
}

double sinh(double x)
{
	return __ieee754_sinh(x);
}

double exp(double x)
{
	return __ieee754_exp(x);
}

double log(double x)
{
	return __ieee754_log(x);
}

double log10(double x)
{
	return __ieee754_log10(x);
}

double pow(double x, double y)
{
	return __ieee754_pow(x, y);
}

double sqrt(double x)
{
	return __ieee754_sqrt(x);
}

int isnan(double x)
{
	return x != x;
}

int isinf(double x)
{
	double_words d;
	d.value = x;
	return (d.part.high & 0x7FFFFFFF) == 0x7FF00000 && d.part.low == 0;
}

int isnormal(double x)
{
	double_words d;
	d.value = x;
	d.part.high &= 0x7FF00000;
	return d.part.high != 0 && d.part.high != 0x7FF00000;
}

double ceil(double x)
{
	return -floor(-x);
}

double trunc(double x)
{
	/* Not x < 0.0, which is not so of the smallest numbers on a CPU that takes them as 0. floor() does not. */
	return copysign(1.0, x) < 0.0 ? -floor(-x) : floor(x);
}

double modf(double x, double *whole)
{
	*whole = trunc(x);
	return isinf(x) ? copysign(0.0, x) : copysign(x - *whole, x);
}

double ldexp(double x, int n)
{
	return scalbn(x, n);
}

double frexp(double x, int *exponent)
{
	double_words d;
	d.value = x;
	*exponent = 0;
	if (x == 0.0 || isnan(x) || isinf(x))
	{
		return x;
	}
	if ((d.part.high & 0x7FF00000) == 0)
	{
		d.value *= 18014398509481984.0;	/* 2 ^ 54, for a denormal number */
		*exponent = -54;
	}
	*exponent += (int)((d.part.high >> 20) & 0x7FF) - 1022;
	d.part.high = (d.part.high & 0x800FFFFF) | 0x3FE00000;
	return d.value;
}

/* Exact, by taking away the largest multiple of y by a power of 2 that will go */
double fmod(double x, double y)
{
	double rest = fabs(x);
	double divisor = fabs(y);
	int rest_exponent;
	int divisor_exponent;
	if (divisor == 0.0 || isinf(x) || isnan(x) || isnan(y))
	{
		return (x * y) / (x * y);
	}
	frexp(divisor, &divisor_exponent);
	while (rest >= divisor)
	{
		double part;
		frexp(rest, &rest_exponent);
		part = scalbn(divisor, rest_exponent - divisor_exponent);
		if (part > rest)
		{
			part = scalbn(divisor, rest_exponent - divisor_exponent - 1);
		}
		rest -= part;
	}
	return copysign(rest, x);
}
