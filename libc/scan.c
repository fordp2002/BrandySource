/*
 * scan.c - formatted input
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LONGEST_NUMBER 400

typedef struct
{
	const char *text;	/* Or NULL to read from file */
	FILE *file;
	int count;	/* Of the characters taken */
} input;

static int take(input *in)
{
	int c;
	if (in->text != NULL)
	{
		c = *in->text != '\0' ? *(const unsigned char *)in->text++ : EOF;
	}
	else
	{
		c = fgetc(in->file);
	}
	in->count += c != EOF;
	return c;
}

static void put_back(input *in, int c)
{
	if (c == EOF)
	{
		return;
	}
	in->count--;
	if (in->text != NULL)
	{
		in->text--;
	}
	else
	{
		ungetc(c, in->file);
	}
}

static int next_not_space(input *in)
{
	int c;
	do
	{
		c = take(in);
	}
	while (isspace(c));
	put_back(in, c);
	return c;
}

/* A number that is being collected */
typedef struct
{
	char text[LONGEST_NUMBER + 1];
	int length;
	int room;
	int c;	/* The next character, which is taken from the input but is not in text */
} collected;

static void accept(input *in, collected *n)
{
	n->text[n->length++] = n->c;
	n->c = --n->room > 0 ? take(in) : EOF;
}

static int accept_digits(input *in, collected *n, int base)
{
	int count = 0;
	while (base == 16 ? isxdigit(n->c) : n->c >= '0' && n->c < '0' + base)
	{
		accept(in, n);
		count++;
	}
	return count;
}

static void start_number(input *in, collected *n, int width)
{
	n->length = 0;
	n->room = width > 0 && width < LONGEST_NUMBER ? width : LONGEST_NUMBER;
	n->c = take(in);
	if (n->c == '-' || n->c == '+')
	{
		accept(in, n);
	}
}

/* Both give whether there was a number. If not, what looked like the start of one has been used up. */

static int collect_whole(input *in, collected *n, int width, int *base)
{
	int digits = 0;
	start_number(in, n, width);
	if (n->c == '0' && (*base == 0 || *base == 16))
	{
		accept(in, n);
		digits = 1;
		if (n->c == 'x' || n->c == 'X')
		{
			accept(in, n);
			digits = 0;
			*base = 16;
		}
		else if (*base == 0)
		{
			*base = 8;
		}
	}
	if (*base == 0)
	{
		*base = 10;
	}
	digits += accept_digits(in, n, *base);
	put_back(in, n->c);
	n->text[n->length] = '\0';
	return digits != 0;
}

static int collect_real(input *in, collected *n, int width)
{
	int digits;
	start_number(in, n, width);
	digits = accept_digits(in, n, 10);
	if (n->c == '.')
	{
		accept(in, n);
		digits += accept_digits(in, n, 10);
	}
	if (digits != 0 && (n->c == 'e' || n->c == 'E'))
	{
		accept(in, n);
		if (n->c == '-' || n->c == '+')
		{
			accept(in, n);
		}
		digits = accept_digits(in, n, 10);
	}
	put_back(in, n->c);
	n->text[n->length] = '\0';
	return digits != 0;
}

/* The size of what an argument points to: 'H' for a char, 'h', 'l', 'L' for a long long or long double, or 0 */
static void store_whole(void *to, int size, unsigned long long value)
{
	switch (size)
	{
		case 'H':
			{
				*(char *)to = value;
			}
			break;
		case 'h':
			{
				*(short *)to = value;
			}
			break;
		case 'l':
			{
				*(long *)to = value;
			}
			break;
		case 'L':
			{
				*(long long *)to = value;
			}
			break;
		default:
			{
				*(int *)to = value;
			}
			break;
	}
}

/* Marks the characters of a set such as [a-z], and gives what follows it in the format */
static const char *read_set(const char *format, unsigned char *set)
{
	int value = 1;
	int first = 1;
	if (*format == '^')
	{
		value = 0;
		format++;
	}
	memset(set, !value, 256);
	while (*format != '\0' && (*format != ']' || first))
	{
		int from = *(const unsigned char *)format++;
		int to = from;
		first = 0;
		if (format[0] == '-' && format[1] != ']' && format[1] != '\0')
		{
			to = *(const unsigned char *)(format + 1);
			format += 2;
		}
		while (from <= to)
		{
			set[from++] = value;
		}
	}
	return *format == ']' ? format + 1 : format;
}

/* The conversions c, s and [ */
static int scan_text(input *in, int kind, const unsigned char *set, int width, char *to)
{
	int count = 0;
	int c = EOF;
	if (width == 0)
	{
		width = kind == 'c' ? 1 : 0x7FFFFFFF;
	}
	while (count < width && (c = take(in)) != EOF)
	{
		if (kind == 's' ? isspace(c) : kind == '[' && !set[c])
		{
			put_back(in, c);
			break;
		}
		if (to != NULL)
		{
			*to++ = c;
		}
		count++;
	}
	if (to != NULL && kind != 'c')
	{
		*to = '\0';
	}
	return kind == 'c' ? count == width : count != 0;
}

static int scan_all(input *in, const char *format, va_list arguments)
{
	unsigned char set[256];
	collected number;
	int done = 0;	/* What has been stored */
	int any = 0;	/* Whether any conversion has worked, stored or not */
	int c;
	while ((c = *(const unsigned char *)format++) != '\0')
	{
		int keep = 1;
		int width = 0;
		int size = 0;
		int base = 10;
		int good;
		void *to = NULL;
		if (isspace(c))
		{
			next_not_space(in);
			continue;
		}
		if (c != '%' || *format == '%')
		{
			int got;
			if (c == '%')
			{
				format++;
				next_not_space(in);
			}
			got = take(in);
			if (got != c)
			{
				put_back(in, got);
				return got == EOF && !any ? EOF : done;
			}
			continue;
		}
		if (*format == '*')
		{
			keep = 0;
			format++;
		}
		while (isdigit(*(const unsigned char *)format))
		{
			width = width * 10 + *format++ - '0';
		}
		while (*format == 'h' || *format == 'l' || *format == 'L' || *format == 'z')
		{
			size = *format == size ? (size == 'h' ? 'H' : 'L') : *format;
			format++;
		}
		c = *(const unsigned char *)format;
		if (c == '\0')
		{
			break;
		}
		format++;
		if (c == '[')
		{
			format = read_set(format, set);
		}
		if (keep)
		{
			to = va_arg(arguments, void *);
		}
		if (c == 'n')
		{
			if (keep)
			{
				store_whole(to, size, in->count);
			}
			continue;
		}
		if (c == 'c' || c == '[')
		{
			int next = take(in);
			put_back(in, next);
			if (next == EOF)
			{
				return any ? done : EOF;
			}
		}
		else if (next_not_space(in) == EOF)
		{
			return any ? done : EOF;
		}
		switch (c)
		{
			case 'c':
			case 's':
			case '[':
				{
					good = scan_text(in, c, set, width, to);
				}
				break;
			case 'e':
			case 'E':
			case 'f':
			case 'g':
			case 'G':
				{
					good = collect_real(in, &number, width);
					if (good && keep)
					{
						double value = strtod(number.text, NULL);
						if (size == 'l')
						{
							*(double *)to = value;
						}
						else if (size == 'L')
						{
							*(long double *)to = value;
						}
						else
						{
							*(float *)to = value;
						}
					}
				}
				break;
			case 'd':
			case 'i':
			case 'o':
			case 'p':
			case 'u':
			case 'x':
			case 'X':
				{
					base = c == 'i' ? 0 : c == 'o' ? 8 : c == 'd' || c == 'u' ? 10 : 16;
					good = collect_whole(in, &number, width, &base);
					if (good && keep)
					{
						int is_signed = c == 'd' || c == 'i';
						store_whole(to, size, is_signed ? (unsigned long long)strtoll(number.text, NULL, base)
							: strtoull(number.text, NULL, base));
					}
				}
				break;
			default:
				{
					return done;	/* There is no such conversion */
				}
		}
		if (!good)
		{
			return done;
		}
		any = 1;
		done += keep;
	}
	return done;
}

int vsscanf(const char *text, const char *format, va_list arguments)
{
	input in;
	in.text = text;
	in.file = NULL;
	in.count = 0;
	return scan_all(&in, format, arguments);
}

int vfscanf(FILE *file, const char *format, va_list arguments)
{
	input in;
	in.text = NULL;
	in.file = file;
	in.count = 0;
	return scan_all(&in, format, arguments);
}

int sscanf(const char *text, const char *format, ...)
{
	va_list arguments;
	int result;
	va_start(arguments, format);
	result = vsscanf(text, format, arguments);
	va_end(arguments);
	return result;
}

int fscanf(FILE *file, const char *format, ...)
{
	va_list arguments;
	int result;
	va_start(arguments, format);
	result = vfscanf(file, format, arguments);
	va_end(arguments);
	return result;
}
