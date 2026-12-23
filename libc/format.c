/*
 * format.c - formatted output
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Doubles are converted exactly, with a decimal number long enough for any of them, and rounded
 * to the nearest digit, with halves to even.
 */

#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

typedef unsigned int uint32;

typedef struct
{
	char *buffer;	/* Or NULL to write to file */
	size_t size;
	size_t count;
	FILE *file;
} output;

/* Flags of a conversion */
#define LEFT 1
#define PLUS 2
#define SPACE 4
#define ALTERNATE 8
#define ZERO 16
#define UPPER 32

typedef struct
{
	int flags;
	int width;
	int precision;	/* Or -1 */
} conversion;

/*
 * A decimal number. Each word is four digits. word[POINT] is the first after the point. The words
 * from first up to, but not including, last are in use, and the others are not set.
 */
#define BASE 10000
#define POINT 80
#define WORDS (POINT + 272)

typedef struct
{
	uint32 word[WORDS];
	int first;
	int last;
} decimal;

static const uint32 powers[] =
{
	1,
	10,
	100,
	1000,
	10000
};

/* Sets d to mantissa * 2 ^ exponent. */
static void set_decimal(decimal *d, unsigned long long mantissa, int exponent)
{
	int i;
	d->first = POINT;
	d->last = POINT;
	while (exponent < 0 && mantissa != 0 && ((uint32)mantissa & 1) == 0)
	{
		mantissa >>= 1;
		exponent++;
	}
	while (mantissa != 0)
	{
		unsigned long long rest = mantissa / BASE;
		d->word[--d->first] = (uint32)mantissa - (uint32)rest * BASE;
		mantissa = rest;
	}
	while (exponent > 0)
	{
		int shift = exponent > 16 ? 16 : exponent;
		uint32 carry = 0;
		for (i = d->last - 1; i >= d->first; i--)
		{
			uint32 value = (d->word[i] << shift) + carry;
			carry = value / BASE;
			d->word[i] = value - carry * BASE;
		}
		while (carry != 0)
		{
			uint32 rest = carry / BASE;
			d->word[--d->first] = carry - rest * BASE;
			carry = rest;
		}
		exponent -= shift;
	}
	while (exponent < 0)
	{
		int shift = exponent < -16 ? 16 : -exponent;
		uint32 mask = ((uint32)1 << shift) - 1;
		uint32 rest = 0;
		for (i = d->first; i < d->last; i++)
		{
			uint32 value = rest * BASE + d->word[i];
			d->word[i] = value >> shift;
			rest = value & mask;
		}
		while (rest != 0)
		{
			uint32 value = rest * BASE;
			d->word[d->last++] = value >> shift;
			rest = value & mask;
		}
		while (d->first < d->last && d->word[d->first] == 0)
		{
			d->first++;
		}
		exponent += shift;
	}
}

/* The digit that stands for 10 ^ position */
static int digit_at(const decimal *d, int position)
{
	int i = POINT - 1 - (position >> 2);
	if (i < d->first || i >= d->last)
	{
		return 0;
	}
	return d->word[i] / powers[position & 3] % 10;
}

/* The position of the first digit that is not 0. The number must not be 0. */
static int leading_position(const decimal *d)
{
	int position = (POINT - 1 - d->first) * 4;
	uint32 value = d->word[d->first];
	while (value >= 10)
	{
		value /= 10;
		position++;
	}
	return position;
}

/* Rounds so that nothing is left below the digit at the position given. */
static void round_decimal(decimal *d, int position)
{
	int i = POINT - 1 - (position >> 2);
	uint32 unit = powers[position & 3];
	uint32 low;
	uint32 half;
	int above;	/* Whether what is dropped is above, at, or below a half: 1, 0 or -1 */
	int j;
	if (i >= d->last)
	{
		return;	/* Nothing below it */
	}
	if (i < d->first - 1)
	{
		d->last = d->first;	/* All of it is below a half */
		return;
	}
	if (i == d->first - 1)
	{
		d->word[--d->first] = 0;
	}
	if (unit == 1)
	{
		/* What is dropped starts with the next word. */
		low = i + 1 < d->last ? d->word[i + 1] : 0;
		half = BASE / 2;
		j = i + 2;
	}
	else
	{
		low = d->word[i] % unit;
		half = unit / 2;
		j = i + 1;
	}
	above = low > half ? 1 : low == half ? 0 : -1;
	while (above == 0 && j < d->last)
	{
		if (d->word[j++] != 0)
		{
			above = 1;
		}
	}
	d->word[i] -= d->word[i] % unit;
	d->last = i + 1;
	if (above > 0 || (above == 0 && (d->word[i] / unit) % 2 != 0))
	{
		d->word[i] += unit;
		while (d->word[i] >= BASE)
		{
			d->word[i] -= BASE;
			if (i == d->first)
			{
				d->word[--d->first] = 0;
			}
			d->word[--i]++;
		}
	}
	while (d->first < d->last && d->word[d->first] == 0)
	{
		d->first++;
	}
}

static void put(output *out, int c)
{
	if (out->buffer == NULL)
	{
		fputc(c, out->file);
	}
	else if (out->count + 1 < out->size)
	{
		out->buffer[out->count] = c;
	}
	out->count++;
}

static void put_repeated(output *out, int c, int count)
{
	while (count-- > 0)
	{
		put(out, c);
	}
}

static void put_block(output *out, const char *s, int length)
{
	while (length-- > 0)
	{
		put(out, *s++);
	}
}

/* Writes what goes before a number of the given length: spaces, its prefix, and zeros. */
static void put_start(output *out, const conversion *c, const char *prefix, int length)
{
	int padding = c->width - length - (int)strlen(prefix);
	if ((c->flags & (LEFT | ZERO)) == 0)
	{
		put_repeated(out, ' ', padding);
	}
	put_block(out, prefix, strlen(prefix));
	if ((c->flags & (LEFT | ZERO)) == ZERO)
	{
		put_repeated(out, '0', padding);
	}
}

static void put_end(output *out, const conversion *c, const char *prefix, int length)
{
	if ((c->flags & LEFT) != 0)
	{
		put_repeated(out, ' ', c->width - length - (int)strlen(prefix));
	}
}

static const char *sign_prefix(const conversion *c, int negative)
{
	if (negative)
	{
		return "-";
	}
	return (c->flags & PLUS) != 0 ? "+" : (c->flags & SPACE) != 0 ? " " : "";
}

static void put_integer(output *out, conversion *c, unsigned long long value, int base, const char *prefix)
{
	char digits[24];
	char *p = digits + sizeof(digits);
	const char *letters = (c->flags & UPPER) != 0 ? "0123456789ABCDEF" : "0123456789abcdef";
	int length;
	int zeros = 0;
	while ((value >> 32) != 0)
	{
		unsigned long long rest = value / base;
		*--p = letters[(uint32)value - (uint32)rest * base];
		value = rest;
	}
	if (value != 0)
	{
		uint32 small = value;
		while (small != 0)
		{
			uint32 rest = small / base;
			*--p = letters[small - rest * base];
			small = rest;
		}
	}
	length = digits + sizeof(digits) - p;
	if (c->precision < 0)
	{
		zeros = length == 0;
	}
	else
	{
		zeros = c->precision > length ? c->precision - length : 0;
		c->flags &= ~ZERO;
	}
	if (base == 8 && (c->flags & ALTERNATE) != 0 && zeros == 0)
	{
		zeros = 1;
	}
	put_start(out, c, prefix, length + zeros);
	put_repeated(out, '0', zeros);
	put_block(out, p, length);
	put_end(out, c, prefix, length + zeros);
}

static void put_text(output *out, conversion *c, const char *s, int length)
{
	c->flags &= ~ZERO;
	put_start(out, c, "", length);
	put_block(out, s, length);
	put_end(out, c, "", length);
}

static void split_double(double value, int *negative, int *exponent, unsigned long long *mantissa)
{
	union
	{
		double value;
		uint32 word[2];
	} bits;
	uint32 high;
	uint32 low;
	bits.value = value;
#if (defined(__arm__) && !defined(__ARM_EABI__)) || defined(__m68k__)
	high = bits.word[0];	/* Doubles have their high word first on the ARM2 and the 68000. */
	low = bits.word[1];
#else
	high = bits.word[1];
	low = bits.word[0];
#endif
	*negative = high >> 31;
	*exponent = (high >> 20) & 0x7FF;
	*mantissa = ((unsigned long long)(high & 0xFFFFF) << 32) | low;
}

/* The conversions e, f and g */
static void put_double(output *out, conversion *c, double value, int kind)
{
	decimal d;
	unsigned long long mantissa;
	const char *prefix;
	int negative;
	int exponent;
	int decimals = c->precision < 0 ? 6 : c->precision;
	int leading = 0;	/* The position of the first digit */
	int scientific = kind == 'e';
	int length;
	int position;
	split_double(value, &negative, &exponent, &mantissa);
	prefix = sign_prefix(c, negative);
	if (exponent == 0x7FF)
	{
		const char *name = mantissa != 0 ? "nan" : "inf";
		if ((c->flags & UPPER) != 0)
		{
			name = mantissa != 0 ? "NAN" : "INF";
		}
		c->flags &= ~ZERO;
		put_start(out, c, prefix, 3);
		put_block(out, name, 3);
		put_end(out, c, prefix, 3);
		return;
	}
	if (exponent == 0)
	{
		exponent = 1;
	}
	else
	{
		mantissa |= 1ULL << 52;
	}
	set_decimal(&d, mantissa, exponent - 1075);
	if (kind == 'g' && decimals == 0)
	{
		decimals = 1;
	}
	if (mantissa != 0)
	{
		if (kind == 'f')
		{
			round_decimal(&d, -decimals);
		}
		else
		{
			round_decimal(&d, leading_position(&d) - decimals + (kind == 'g'));
		}
		if (d.first < d.last)
		{
			leading = leading_position(&d);
		}
	}
	if (kind == 'g')
	{
		scientific = leading < -4 || leading >= decimals;
		decimals = scientific ? decimals - 1 : decimals - 1 - leading;
		if ((c->flags & ALTERNATE) == 0)
		{
			while (decimals > 0 && digit_at(&d, (scientific ? leading : 0) - decimals) == 0)
			{
				decimals--;
			}
		}
	}
	length = decimals + (decimals > 0 || (c->flags & ALTERNATE) != 0);
	if (scientific)
	{
		length += leading <= -100 || leading >= 100 ? 6 : 5;
		position = leading;
	}
	else
	{
		position = leading > 0 ? leading : 0;
		length += position + 1;
	}
	put_start(out, c, prefix, length);
	for (;;)
	{
		put(out, '0' + digit_at(&d, position));
		if (position == (scientific ? leading : 0))
		{
			if (decimals > 0 || (c->flags & ALTERNATE) != 0)
			{
				put(out, '.');
			}
			break;
		}
		position--;
	}
	while (decimals-- > 0)
	{
		put(out, '0' + digit_at(&d, --position));
	}
	if (scientific)
	{
		uint32 size = leading < 0 ? -leading : leading;
		put(out, (c->flags & UPPER) != 0 ? 'E' : 'e');
		put(out, leading < 0 ? '-' : '+');
		if (size >= 100)
		{
			put(out, '0' + size / 100);
		}
		put(out, '0' + size / 10 % 10);
		put(out, '0' + size % 10);
	}
	put_end(out, c, prefix, length);
}

static int flag_value(int c)
{
	switch (c)
	{
		case '-':
			{
				return LEFT;
			}
		case '+':
			{
				return PLUS;
			}
		case ' ':
			{
				return SPACE;
			}
		case '#':
			{
				return ALTERNATE;
			}
		case '0':
			{
				return ZERO;
			}
		default:
			{
				return 0;
			}
	}
}

/* Copies the text up to the next conversion, and returns where that starts, after its %. */
static const char *copy_text(output *out, const char *format)
{
	while (*format != '\0')
	{
		if (*format == '%')
		{
			return format + 1;
		}
		put(out, *format++);
	}
	return NULL;
}

static void format_all(output *out, const char *format, va_list arguments)
{
	while ((format = copy_text(out, format)) != NULL)
	{
		conversion c;
		int longs = 0;	/* Less than 0 for each h */
		int kind;
		c.flags = 0;
		c.width = 0;
		c.precision = -1;
		while (flag_value(*format) != 0)
		{
			c.flags |= flag_value(*format++);
		}
		if (*format == '*')
		{
			c.width = va_arg(arguments, int);
			format++;
			if (c.width < 0)
			{
				c.flags |= LEFT;
				c.width = -c.width;
			}
		}
		while (*format >= '0' && *format <= '9')
		{
			c.width = c.width * 10 + *format++ - '0';
		}
		if (*format == '.')
		{
			format++;
			c.precision = 0;
			if (*format == '*')
			{
				c.precision = va_arg(arguments, int);
				format++;
			}
			while (*format >= '0' && *format <= '9')
			{
				c.precision = c.precision * 10 + *format++ - '0';
			}
		}
		while (*format == 'l' || *format == 'h' || *format == 'L' || *format == 'z')
		{
			longs += *format == 'l' ? 1 : *format == 'h' ? -1 : 0;
			format++;
		}
		kind = *format;
		if (kind == '\0')
		{
			return;
		}
		format++;
		switch (kind)
		{
			case 'd':
			case 'i':
				{
					long long value = longs >= 2 ? va_arg(arguments, long long) : va_arg(arguments, int);
					if (longs < 0)
					{
						value = longs == -1 ? (short)value : (signed char)value;
					}
					put_integer(out, &c, value < 0 ? -(unsigned long long)value : (unsigned long long)value, 10, sign_prefix(&c, value < 0));
				}
				break;
			case 'u':
			case 'o':
			case 'x':
			case 'X':
				{
					unsigned long long value = longs >= 2 ? va_arg(arguments, unsigned long long) : va_arg(arguments, unsigned int);
					const char *prefix = "";
					if (longs < 0)
					{
						value &= longs == -1 ? 0xFFFF : 0xFF;
					}
					if (kind == 'X')
					{
						c.flags |= UPPER;
					}
					if ((kind == 'x' || kind == 'X') && value != 0 && (c.flags & ALTERNATE) != 0)
					{
						prefix = kind == 'x' ? "0x" : "0X";
					}
					put_integer(out, &c, value, kind == 'u' ? 10 : kind == 'o' ? 8 : 16, prefix);
				}
				break;
			case 'p':
				{
					put_integer(out, &c, (size_t)va_arg(arguments, void *), 16, "0x");
				}
				break;
			case 'c':
				{
					char character = va_arg(arguments, int);
					put_text(out, &c, &character, 1);
				}
				break;
			case 's':
				{
					const char *s = va_arg(arguments, const char *);
					if (s == NULL)
					{
						s = "(null)";
					}
					put_text(out, &c, s, c.precision < 0 ? strlen(s) : strnlen(s, c.precision));
				}
				break;
			case 'e':
			case 'f':
			case 'g':
				{
					put_double(out, &c, va_arg(arguments, double), kind);
				}
				break;
			case 'E':
			case 'F':
			case 'G':
				{
					c.flags |= UPPER;
					put_double(out, &c, va_arg(arguments, double), kind + 0x20);
				}
				break;
			default:
				{
					put(out, kind);	/* %% and anything unknown */
				}
				break;
		}
	}
}

int vsnprintf(char *buffer, size_t size, const char *format, va_list arguments)
{
	char none;
	output out;
	out.buffer = size == 0 ? &none : buffer;
	out.size = size;
	out.count = 0;
	out.file = NULL;
	format_all(&out, format, arguments);
	if (size != 0)
	{
		buffer[out.count < size ? out.count : size - 1] = '\0';
	}
	return out.count;
}

int vsprintf(char *buffer, const char *format, va_list arguments)
{
	return vsnprintf(buffer, 0x7FFFFFFF, format, arguments);
}

int vfprintf(FILE *file, const char *format, va_list arguments)
{
	output out;
	out.buffer = NULL;
	out.size = 0;
	out.count = 0;
	out.file = file;
	format_all(&out, format, arguments);
	return out.count;
}

int vprintf(const char *format, va_list arguments)
{
	return vfprintf(stdout, format, arguments);
}

int snprintf(char *buffer, size_t size, const char *format, ...)
{
	va_list arguments;
	int length;
	va_start(arguments, format);
	length = vsnprintf(buffer, size, format, arguments);
	va_end(arguments);
	return length;
}

int sprintf(char *buffer, const char *format, ...)
{
	va_list arguments;
	int length;
	va_start(arguments, format);
	length = vsprintf(buffer, format, arguments);
	va_end(arguments);
	return length;
}

int fprintf(FILE *file, const char *format, ...)
{
	va_list arguments;
	int length;
	va_start(arguments, format);
	length = vfprintf(file, format, arguments);
	va_end(arguments);
	return length;
}

int printf(const char *format, ...)
{
	va_list arguments;
	int length;
	va_start(arguments, format);
	length = vfprintf(stdout, format, arguments);
	va_end(arguments);
	return length;
}
