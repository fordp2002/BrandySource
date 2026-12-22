/*
 * int64.c - the 64-bit integer routines GCC calls for the ARM2
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Nothing here may use a 64-bit operation that GCC would turn into a call to the same routine.
 */

typedef long long int64;
typedef unsigned long long uint64;
typedef unsigned int uint32;

typedef union
{
	int64 value;
	struct
	{
		uint32 low;
		uint32 high;
	} part;
} two_words;

/* Doubles have their high word first on the ARM2, though not on the PC where this is tested. */
typedef union
{
	double value;
	struct
	{
#ifdef __arm__
		uint32 high;
		uint32 low;
#else
		uint32 low;
		uint32 high;
#endif
	} part;
} double_words;

/* The full product of two words */
static uint64 multiply(uint32 a, uint32 b)
{
	two_words result;
	uint32 a_low = a & 0xFFFF;
	uint32 a_high = a >> 16;
	uint32 b_low = b & 0xFFFF;
	uint32 b_high = b >> 16;
	uint32 low = a_low * b_low;
	uint32 middle = a_high * b_low + (low >> 16);	/* Cannot overflow */
	uint32 middle2 = a_low * b_high + (middle & 0xFFFF);
	result.part.low = (middle2 << 16) | (low & 0xFFFF);
	result.part.high = a_high * b_high + (middle >> 16) + (middle2 >> 16);
	return result.value;
}

int64 __muldi3(int64 a, int64 b)
{
	two_words x;
	two_words y;
	two_words result;
	x.value = a;
	y.value = b;
	result.value = multiply(x.part.low, y.part.low);
	if ((x.part.high | y.part.high) != 0)
	{
		result.part.high += x.part.high * y.part.low + x.part.low * y.part.high;
	}
	return result.value;
}

int64 __negdi2(int64 a)
{
	two_words x;
	x.value = a;
	x.part.low = -x.part.low;
	x.part.high = ~x.part.high + (x.part.low == 0);
	return x.value;
}

int64 __ashldi3(int64 a, int shift)
{
	two_words x;
	x.value = a;
	if (shift >= 32)
	{
		x.part.high = x.part.low << (shift - 32);
		x.part.low = 0;
	}
	else if (shift > 0)
	{
		x.part.high = (x.part.high << shift) | (x.part.low >> (32 - shift));
		x.part.low <<= shift;
	}
	return x.value;
}

int64 __lshrdi3(int64 a, int shift)
{
	two_words x;
	x.value = a;
	if (shift >= 32)
	{
		x.part.low = x.part.high >> (shift - 32);
		x.part.high = 0;
	}
	else if (shift > 0)
	{
		x.part.low = (x.part.low >> shift) | (x.part.high << (32 - shift));
		x.part.high >>= shift;
	}
	return x.value;
}

int64 __ashrdi3(int64 a, int shift)
{
	two_words x;
	x.value = a;
	if (shift >= 32)
	{
		x.part.low = (int)x.part.high >> (shift - 32);
		x.part.high = (int)x.part.high >> 31;
	}
	else if (shift > 0)
	{
		x.part.low = (x.part.low >> shift) | (x.part.high << (32 - shift));
		x.part.high = (int)x.part.high >> shift;
	}
	return x.value;
}

/* These return 0, 1 or 2 for less, equal or greater. */
int __cmpdi2(int64 a, int64 b)
{
	two_words x;
	two_words y;
	x.value = a;
	y.value = b;
	if (x.part.high != y.part.high)
	{
		return (int)x.part.high < (int)y.part.high ? 0 : 2;
	}
	if (x.part.low != y.part.low)
	{
		return x.part.low < y.part.low ? 0 : 2;
	}
	return 1;
}

int __ucmpdi2(uint64 a, uint64 b)
{
	two_words x;
	two_words y;
	x.value = a;
	y.value = b;
	if (x.part.high != y.part.high)
	{
		return x.part.high < y.part.high ? 0 : 2;
	}
	if (x.part.low != y.part.low)
	{
		return x.part.low < y.part.low ? 0 : 2;
	}
	return 1;
}

static int leading_zeros(uint32 x)
{
	int n = 0;
	if (x == 0)
	{
		return 32;
	}
	if (x < 0x10000)
	{
		n += 16;
		x <<= 16;
	}
	if (x < 0x1000000)
	{
		n += 8;
		x <<= 8;
	}
	if (x < 0x10000000)
	{
		n += 4;
		x <<= 4;
	}
	while ((int)x > 0)
	{
		n++;
		x <<= 1;
	}
	return n;
}

static int leading_zeros_64(two_words x)
{
	return x.part.high != 0 ? leading_zeros(x.part.high) : 32 + leading_zeros(x.part.low);
}

extern int __div0(void);		/* What to do about a divisor of 0 */

static uint64 divide(uint64 dividend, uint64 divisor, uint64 *remainder)
{
	two_words n;
	two_words d;
	two_words q;
	n.value = dividend;
	d.value = divisor;
	q.part.low = 0;
	q.part.high = 0;
	if (divisor == 0)
	{
		*remainder = dividend;
		return __div0();
	}
	if ((n.part.high | d.part.high) == 0)
	{
		q.part.low = n.part.low / d.part.low;
		n.part.low -= q.part.low * d.part.low;
	}
	else if (d.part.high == 0 && d.part.low < 0x10000)
	{
		/* Long division by a 16-bit digit, as when printing in decimal */
		uint32 digit = d.part.low;
		uint32 part;
		uint32 low;
		uint32 middle;
		q.part.high = n.part.high / digit;
		part = ((n.part.high - q.part.high * digit) << 16) | (n.part.low >> 16);
		middle = part / digit;
		part = ((part - middle * digit) << 16) | (n.part.low & 0xFFFF);
		low = part / digit;
		q.part.low = (middle << 16) | low;
		n.part.high = 0;
		n.part.low = part - low * digit;
	}
	else
	{
		int shift = leading_zeros_64(d) - leading_zeros_64(n);
		if (shift >= 0)
		{
			d.value = __ashldi3(d.value, shift);
			do
			{
				q.part.high = (q.part.high << 1) | (q.part.low >> 31);
				q.part.low <<= 1;
				if (n.part.high > d.part.high || (n.part.high == d.part.high && n.part.low >= d.part.low))
				{
					n.value -= d.value;
					q.part.low |= 1;
				}
				d.part.low = (d.part.low >> 1) | (d.part.high << 31);
				d.part.high >>= 1;
			}
			while (--shift >= 0);
		}
	}
	*remainder = n.value;
	return q.value;
}

uint64 __udivdi3(uint64 a, uint64 b)
{
	uint64 remainder;
	return divide(a, b, &remainder);
}

uint64 __umoddi3(uint64 a, uint64 b)
{
	uint64 remainder;
	divide(a, b, &remainder);
	return remainder;
}

int64 __divdi3(int64 a, int64 b)
{
	uint64 remainder;
	int64 result = divide(a < 0 ? -a : a, b < 0 ? -b : b, &remainder);
	return (a < 0) != (b < 0) ? -result : result;
}

int64 __moddi3(int64 a, int64 b)
{
	uint64 remainder;
	divide(a < 0 ? -a : a, b < 0 ? -b : b, &remainder);
	return a < 0 ? -(int64)remainder : (int64)remainder;
}

/* Rounds to the nearest double, and halves to even. */
double __floatdidf(int64 a)
{
	two_words x;
	double_words result;
	uint32 sign = 0;
	int shift;
	x.value = a;
	if (x.part.high == (uint32)((int)x.part.low >> 31))
	{
		return (int)x.part.low;		/* It fits in a word, which is much quicker */
	}
	if (a < 0)
	{
		sign = 0x80000000;
		x.value = -a;
	}
	shift = leading_zeros_64(x);
	x.value = __ashldi3(x.value, shift);
	/* The top bit of x is now the hidden bit, and the lowest 11 bits do not fit. Adding the
	   mantissa to the exponent carries properly if rounding overflows. */
	result.part.high = sign + ((uint32)(1023 + 63 - shift - 1) << 20) + (x.part.high >> 11);
	result.part.low = (x.part.high << 21) | (x.part.low >> 11);
	if ((x.part.low & 0x400) != 0 && ((x.part.low & 0xBFF) != 0))
	{
		result.part.low++;
		if (result.part.low == 0)
		{
			result.part.high++;
		}
	}
	return result.value;
}

/* Truncates towards zero; what does not fit gives the nearest that does, and a NaN gives 0. */
uint64 __fixunsdfdi(double a)
{
	double_words d;
	two_words x;
	int exponent;
	d.value = a;
	exponent = (int)((d.part.high >> 20) & 0x7FF) - 1023;
	if ((int)d.part.high < 0 || exponent < 0)
	{
		return 0;
	}
	if (exponent > 63)
	{
		x.part.high = 0xFFFFFFFF;
		x.part.low = 0xFFFFFFFF;
		if (exponent == 1024 && ((d.part.high & 0xFFFFF) | d.part.low) != 0)
		{
			x.part.high = 0;
			x.part.low = 0;
		}
		return x.value;
	}
	x.part.high = 0x80000000 | (d.part.high << 11) | (d.part.low >> 21);
	x.part.low = d.part.low << 11;
	return __lshrdi3(x.value, 63 - exponent);
}

int64 __fixdfdi(double a)
{
	double_words d;
	two_words x;
	int negative;
	d.value = a;
	if ((d.part.high & 0x7FF00000) < (uint32)(1023 + 31) << 20)
	{
		return (int)a;
	}
	negative = d.part.high >> 31;
	d.part.high &= 0x7FFFFFFF;
	x.value = __fixunsdfdi(d.value);
	if ((int)x.part.high < 0)
	{
		x.part.high = negative ? 0x80000000 : 0x7FFFFFFF;
		x.part.low = negative ? 0 : 0xFFFFFFFF;
		return x.value;
	}
	return negative ? -x.value : x.value;
}
