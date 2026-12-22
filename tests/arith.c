/*
 * arith.c - checks the compiler support library and the C library's maths
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Prints a hash of the results of each operation on the same made-up operands. The output on the
 * ARM must be the same as on a PC, where this is built with 'gcc -O0'.
 */

#include <stdio.h>
#include <string.h>

typedef unsigned int uint32;
typedef unsigned long long uint64;

#define COUNT 2000

static uint32 state;
static uint32 hash;

static uint32 next(void)
{
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

/* Doubles have their high word first on the ARM2, and on the 68000, which has the high byte of all else
   first too */
#if (defined(__arm__) && !defined(__ARM_EABI__)) || defined(__m68k__)
#define HIGH 0
#else
#define HIGH 1
#endif

typedef union
{
	double value;
	uint32 word[2];
} double_words;

/* Kind 0 has close exponents, 1 has any, and 2 is a small whole number or fraction. */
static double next_double(int kind)
{
	double_words d;
	uint32 high = next();
	uint32 low = next();
	if (kind == 0)
	{
		high = (high & 0x800FFFFF) | ((1023 - 30 + (next() >> 8) % 60) << 20);
	}
	else if (kind == 1)
	{
		high = (high & 0x800FFFFF) | ((500 + (next() >> 8) % 1000) << 20);
	}
	else
	{
		return (double)((int)high >> (12 + (low & 15))) / 4.0;
	}
	d.word[HIGH] = high;
	d.word[1 - HIGH] = low;
	return d.value;
}

static void add_word(uint32 word)
{
	hash = (hash ^ word) * 16777619;
	hash ^= hash >> 15;
}

static void add_double(double value)
{
	double_words d;
	d.value = value;
	if (value != value)
	{
		add_word(0x7FF80000);	/* All NaNs are alike */
		return;
	}
	add_word(d.word[HIGH]);
	add_word(d.word[1 - HIGH]);
}

static void add_long(uint64 value)
{
	add_word((uint32)(value >> 32));
	add_word((uint32)value);
}

static void test(int operation, int kind)
{
	double a = next_double(kind);
	double b = next_double(kind);
	uint32 i = next() >> (next() & 31);
	uint32 j = (next() >> (next() & 31)) | 1;
	uint64 l = ((uint64)next() << 32 | next()) >> (next() & 63);
	uint64 m = (((uint64)next() << 32 | next()) >> (next() & 63)) | 1;
	switch (operation)
	{
		case 0:
			{
				add_double(a + b);
			}
			break;
		case 1:
			{
				add_double(a - b);
			}
			break;
		case 2:
			{
				add_double(a * b);
			}
			break;
		case 3:
			{
				add_double(a / b);
			}
			break;
		case 4:
			{
				add_word((a < b) + 2 * (a > b) + 4 * (a == b) + 8 * (a <= a) + 16 * (a >= b) + 32 * (a != a));
			}
			break;
		case 5:
			{
				add_double((double)(int)i);
				add_double((double)i);
				add_double((double)(long long)l);
			}
			break;
		case 6:
			{
				double small = a * 0.125;
				if (small < 0.0)
				{
					small = -small;
				}
				while (small > 2147483000.0)
				{
					small *= 0.0001;
				}
				add_word((uint32)(int)small);
				add_word((uint32)(int)-small);
				add_word((uint32)small);
				add_long((uint64)(long long)(small * 1000000.0));
			}
			break;
		case 7:
			{
				add_word(i / j);
				add_word(i % j);
				add_word((uint32)((int)i / (int)j));
				add_word((uint32)((int)i % (int)j));
			}
			break;
		case 8:
			{
				add_long(l / m);
				add_long(l % m);
				add_long((uint64)((long long)l / (long long)m));
				add_long(l * m);
				add_long(l << (i & 63));
				add_long(l >> (i & 63));
				add_long((uint64)((long long)l >> (i & 63)));
				add_word((l < m) + 2 * ((long long)l < (long long)m));
			}
			break;
		case 9:
			{
				float f = (float)(a * 1e-9);
				float g = (float)next_double(0);
				/* A floating point unit can keep more bits until the result goes to memory */
				volatile float sum = f + g;
				volatile float product = f * g;
				volatile float ratio = f / g;
				add_double((double)sum);
				add_double((double)product);
				add_double((double)ratio);
				add_word((f < g) + 2 * (f == g));
			}
			break;
		case 10:
			{
				char text[96];
				unsigned int n;
				sprintf(text, "%.10G %.17g %.3f", a, b, kind == 1 ? 0.5 : a);
				for (n = 0; n < strlen(text); n++)
				{
					add_word((uint32)text[n]);
				}
			}
			break;
	}
}

int main(void)
{
	static const char *const names[] =
	{
		"add",
		"subtract",
		"multiply",
		"divide",
		"compare",
		"to double",
		"from double",
		"divide 32",
		"64-bit",
		"float",
		"printf"
	};
	int operation;
	for (operation = 0; operation < 11; operation++)
	{
		int kind;
		printf("%s", names[operation]);
		for (kind = 0; kind < 3; kind++)
		{
			int n;
			state = 12345 + kind;
			hash = 1;
			for (n = 0; n < (operation == 10 ? COUNT / 10 : COUNT); n++)
			{
				test(operation, kind);
			}
			printf(" %08X", hash);
		}
		printf("\n");
	}
	return 0;
}
