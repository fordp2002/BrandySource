/*
 * strtod.c - numbers with a decimal point, from text
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * The result is always the double nearest to the number, however many digits it has.
 */

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int uint32;

/*
 * A number that is not 0, as words of four digits. The decimal point is after the first "point" of them, which can be
 * fewer than none, or more than there are. Digits too far down to be kept only set "more".
 */
#define BASE 10000
#define WORDS 210	/* No two doubles need more than 767 digits to tell which is nearer */

typedef struct
{
	uint32 word[WORDS];
	int count;
	int point;
	int more;
} decimal;

static void add_word(decimal *d, uint32 word)
{
	if (d->count < WORDS)
	{
		d->word[d->count++] = word;
	}
	else if (word != 0)
	{
		d->more = 1;
	}
}

static void put_in_front(decimal *d, uint32 word)
{
	if (d->count == WORDS)
	{
		d->more |= d->word[--d->count] != 0;
	}
	memmove(d->word + 1, d->word, d->count * sizeof(uint32));
	d->word[0] = word;
	d->count++;
	d->point++;
}

/* Times 2 ^ shift, which is at most 16 */
static void double_it(decimal *d, int shift)
{
	uint32 carry = 0;
	int i;
	for (i = d->count - 1; i >= 0; i--)
	{
		uint32 value = (d->word[i] << shift) + carry;
		carry = value / BASE;
		d->word[i] = value - carry * BASE;
	}
	while (carry != 0)
	{
		put_in_front(d, carry % BASE);
		carry /= BASE;
	}
	while (d->count > 1 && d->word[d->count - 1] == 0)
	{
		d->count--;
	}
}

static void halve_it(decimal *d, int shift)
{
	uint32 mask = ((uint32)1 << shift) - 1;
	uint32 rest = 0;
	int zeros = 0;
	int i;
	for (i = 0; i < d->count; i++)
	{
		uint32 value = rest * BASE + d->word[i];
		d->word[i] = value >> shift;
		rest = value & mask;
	}
	while (rest != 0)
	{
		uint32 value = rest * BASE;
		if (d->count == WORDS)
		{
			d->more = 1;
			break;
		}
		add_word(d, value >> shift);
		rest = value & mask;
	}
	while (d->word[zeros] == 0)
	{
		zeros++;
	}
	d->count -= zeros;
	d->point -= zeros;
	memmove(d->word, d->word + zeros, d->count * sizeof(uint32));
}

static double make_double(uint32 high, uint32 low)
{
	union
	{
		double value;
		uint32 word[2];
	} bits;
#if (defined(__arm__) && !defined(__ARM_EABI__)) || defined(__m68k__)
	bits.word[0] = high;	/* Doubles have their high word first on the ARM2 and the 68000. */
	bits.word[1] = low;
#else
	bits.word[1] = high;
	bits.word[0] = low;
#endif
	return bits.value;
}

/* The nearest double, and of two as near, the one that is even */
static double nearest_double(decimal *d)
{
	int exponent = 0;	/* The number is d * 2 ^ exponent */
	int bits = 53;
	int i;
	int above;	/* What is after the point, against a half: 1, 0 or -1 */
	unsigned long long mantissa = 0;
	uint32 high;
	if (d->point > 80)
	{
		errno = ERANGE;
		return make_double(0x7FF00000, 0);
	}
	if (d->point < -84)
	{
		errno = ERANGE;
		return 0.0;
	}
	/* To at least a half, and less than 1 */
	while (d->point > 0)
	{
		int shift = d->point > 1 ? 16 : 1;
		while (shift < 16 && d->word[0] >> shift != 0)
		{
			shift++;
		}
		halve_it(d, shift);
		exponent += shift;
	}
	while (d->point < 0)
	{
		double_it(d, 13);	/* Less than BASE, so it stays less than 1 */
		exponent -= 13;
	}
	while (d->word[0] < BASE / 2)
	{
		double_it(d, 1);
		exponent--;
	}
	if (exponent > 1024)
	{
		errno = ERANGE;
		return make_double(0x7FF00000, 0);
	}
	if (exponent < -1021)
	{
		bits -= -1021 - exponent;	/* Too small to have them all */
		if (bits < 0)
		{
			errno = ERANGE;
			return 0.0;
		}
	}
	for (i = bits; i > 0; i -= 16)
	{
		double_it(d, i > 16 ? 16 : i);
	}
	for (i = 0; i < d->point; i++)
	{
		mantissa = mantissa * BASE + (i < d->count ? d->word[i] : 0);
	}
	above = -1;
	if (d->point >= 0 && d->point < d->count)
	{
		uint32 first = d->word[d->point];
		above = first > BASE / 2 ? 1 : first < BASE / 2 ? -1 : d->count > d->point + 1 || d->more;
	}
	if (above > 0 || (above == 0 && ((uint32)mantissa & 1) != 0))
	{
		mantissa++;
	}
	high = mantissa >> 32;
	if (bits == 53)
	{
		high += (uint32)(exponent + 1021) << 20;	/* The top bit of the mantissa adds the last 1 */
	}
	if (high >= 0x7FF00000 || high < 0x00100000)
	{
		errno = ERANGE;
	}
	return make_double(high, mantissa);
}

/* Whether the text starts with a word, in capitals or not */
static int starts_with(const char *s, const char *word)
{
	return strncasecmp(s, word, strlen(word)) == 0;
}

double strtod(const char *s, char **end)
{
	const char *p = s;
	const char *last = s;	/* What will be *end */
	double value = 0.0;
	int negative;
	while (isspace(*(const unsigned char *)p))
	{
		p++;
	}
	negative = *p == '-';
	if (*p == '-' || *p == '+')
	{
		p++;
	}
	if (starts_with(p, "INF"))
	{
		value = make_double(0x7FF00000, 0);
		last = p + (starts_with(p, "INFINITY") ? 8 : 3);
	}
	else if (starts_with(p, "NAN"))
	{
		value = make_double(0x7FF80000, 0);
		last = p + 3;
	}
	else
	{
		decimal d;
		const char *digits = p;
		const char *q;
		int before = 0;	/* Digits before the point, less any zeros after it and before the others */
		int seen_point = 0;
		int any = 0;
		int exponent = 0;
		uint32 word = 0;
		int filled;
		d.count = 0;
		d.more = 0;
		for (;; p++)
		{
			if (*p == '.' && !seen_point)
			{
				seen_point = 1;
			}
			else if (isdigit(*(const unsigned char *)p))
			{
				if (!any)
				{
					digits = p;
				}
				any = 1;
				if (*digits == '0')
				{
					digits = p;	/* Still only zeros */
				}
				if (*digits == '0')
				{
					before -= seen_point;
				}
				else
				{
					before += !seen_point;
				}
			}
			else
			{
				break;
			}
		}
		if (any)
		{
			last = p;
			if (tolower(*(const unsigned char *)p) == 'e')
			{
				int down;
				q = p + 1;
				down = *q == '-';
				if (*q == '-' || *q == '+')
				{
					q++;
				}
				if (isdigit(*(const unsigned char *)q))
				{
					while (isdigit(*(const unsigned char *)q))
					{
						exponent = exponent < 100000000 ? exponent * 10 + *q - '0' : exponent;
						q++;
					}
					exponent = down ? -exponent : exponent;
					last = q;
				}
			}
			if (*digits != '0')
			{
				before += exponent;
				d.point = before >= 0 ? (before + 3) / 4 : -(-before / 4);
				filled = d.point * 4 - before;	/* Zeros in front, to make up the first four digits */
				for (; digits < p; digits++)
				{
					if (*digits != '.')
					{
						word = word * 10 + *digits - '0';
						if (++filled == 4)
						{
							add_word(&d, word);
							word = 0;
							filled = 0;
						}
					}
				}
				while (filled != 0 && filled < 4)
				{
					word *= 10;
					filled++;
				}
				add_word(&d, word);
				while (d.count > 1 && d.word[d.count - 1] == 0)
				{
					d.count--;
				}
				value = nearest_double(&d);
			}
		}
	}
	if (end != NULL)
	{
		*end = (char *)last;
	}
	return negative && last != s ? copysign(value, -1.0) : value;
}

double atof(const char *s)
{
	return strtod(s, NULL);
}
