/*
 * clibmath.c - checks the C library's mathematical functions, and arithmetic on unusual numbers
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Prints a hash of each function's results for the same made-up arguments, on no more lines than fit on the
 * screen. These must be the same to the last bit as on a PC, where they come from the same fdlibm. To make
 * clibmath.txt there:
 *
 *   gcc -O0 -w -fno-builtin -D__LITTLE_ENDIAN tests/clibmath.c third_party/fdlibm/?_*.c -lm
 *
 * A 68882 has its own functions, so clibmath-fpu.txt is made in another way: see rounded.c.
 *
 *   gcc -O0 -w -fno-builtin -D__LITTLE_ENDIAN -DLIKE_68882 tests/clibmath.c tests/rounded.c \
 *       third_party/fdlibm/{e_atan2,e_pow,s_copysign,s_scalbn}.c -lquadmath -lm
 */

#include <math.h>
#include <stdio.h>

typedef unsigned int uint32;

#if (defined(__arm__) && !defined(__ARM_EABI__)) || defined(__m68k__)
#define HIGH 0
#elif defined(__ILP32__) || defined(__ARM_EABI__)	/* The PC's CPU as a co-processor, and the Pi's */
#define HIGH 1
#else
#define HIGH 1
/* fdlibm's own, not the PC's. The library has these under their usual names. */
double __ieee754_acos(double x);
double __ieee754_asin(double x);
double __ieee754_atan2(double y, double x);
double __ieee754_exp(double x);
double __ieee754_log(double x);
double __ieee754_log10(double x);
double __ieee754_pow(double x, double y);
double __ieee754_sqrt(double x);
#define acos __ieee754_acos
#define asin __ieee754_asin
#define atan2 __ieee754_atan2
#define exp __ieee754_exp
#define log __ieee754_log
#define log10 __ieee754_log10
#define pow __ieee754_pow
#define sqrt __ieee754_sqrt
#endif

#define COUNT 150	/* Arguments of each kind */

typedef union
{
	double value;
	uint32 word[2];
} double_words;

/* The high and low words of zero, the smallest numbers, ones near 1, halves, large ones, infinity and NaN */
static const uint32 special[][2] =
{
	{0x00000000, 0x00000000},
	{0x00000000, 0x00000001},
	{0x00000000, 0x80000000},
	{0x000FFFFF, 0xFFFFFFFF},
	{0x00100000, 0x00000000},
	{0x00100000, 0x00000001},
	{0x3CA00000, 0x00000000},
	{0x3FE00000, 0x00000000},
	{0x3FEFFFFF, 0xFFFFFFFF},
	{0x3FF00000, 0x00000000},
	{0x3FF00000, 0x00000001},
	{0x3FF40000, 0x00000000},
	{0x3FF80000, 0x00000000},
	{0x3FFFFFFF, 0xFFFFFFFE},	/* Times 1.25, this is one bit more than half way */
	{0x40000000, 0x00000000},
	{0x40080000, 0x00000000},
	{0x41DFFFFF, 0xFFC00000},
	{0x43300000, 0x00000001},
	{0x7FE00000, 0x00000000},
	{0x7FEFFFFF, 0xFFFFFFFF},
	{0x7FF00000, 0x00000000},
	{0x7FF80000, 0x00000000},
	{0x7FF00000, 0x00000001}
};

#define SPECIALS (2 * (int)(sizeof(special) / sizeof(special[0])))	/* With each sign */

static uint32 state;
static uint32 hash;

static uint32 next(void)
{
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

static double make_double(uint32 high, uint32 low)
{
	double_words d;
	d.word[HIGH] = high;
	d.word[1 - HIGH] = low;
	return d.value;
}

static double special_double(int n)
{
	return make_double(special[n / 2][0] | (uint32)(n & 1) << 31, special[n / 2][1]);
}

/* With an exponent from lowest to highest, as a power of 2 */
static double random_double(int lowest, int highest)
{
	uint32 sign_and_top = next() & 0x800FFFFF;
	uint32 exponent = 1023 + lowest + (next() >> 8) % (highest - lowest + 1);
	return make_double(sign_and_top | exponent << 20, next());
}

/* With bits set at one end or both ends only, so that many results are at or near half way between two
   others, and must be rounded with care. bits is how many are at the top. */
static double awkward_double(int bits, int lowest, int highest)
{
	double_words d;
	int ends = next() >> 8;
	d.value = random_double(lowest, highest);
	d.word[HIGH] = (d.word[HIGH] & 0xFFF00000) | (ends & 7) << (20 - bits + (ends >> 3) % (bits - 2));
	d.word[1 - HIGH] = 0;
	if (ends & 0x100)
	{
		d.word[HIGH] |= 0xFFFFF >> bits;
		d.word[1 - HIGH] = 0xFFFFFFFF;
	}
	if (ends & 0x200)
	{
		d.word[1 - HIGH] ^= ends >> 10 & 3;
	}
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
	if ((d.word[HIGH] & 0x7FFFFFFF) > 0x7FF00000 || ((d.word[HIGH] & 0x7FFFFFFF) == 0x7FF00000 && d.word[1 - HIGH] != 0))
	{
		add_word(0x7FF80000);	/* All NaNs are alike */
		return;
	}
	add_word(d.word[HIGH]);
	add_word(d.word[1 - HIGH]);
}

typedef struct
{
	const char *name;
	double (*function)(double x);
	int lowest;	/* Of the exponents to try */
	int highest;
} one_argument;

static const one_argument functions[] =
{
	{"sqrt", sqrt, -1022, 1023},
	{"sin", sin, -30, 40},
	{"cos", cos, -30, 40},
	{"tan", tan, -30, 40},
	{"asin", asin, -30, -1},
	{"acos", acos, -30, -1},
	{"atan", atan, -30, 70},
	{"exp", exp, -30, 9},
	{"log", log, -1022, 1023},
	{"log10", log10, -1022, 1023},
	{"floor", floor, -2, 54},
	{"ceil", ceil, -2, 54},
	{"trunc", trunc, -2, 54}
};

static double add(double x, double y)
{
	return x + y;
}

static double subtract(double x, double y)
{
	return x - y;
}

static double multiply(double x, double y)
{
	return x * y;
}

static double divide(double x, double y)
{
	return x / y;
}

static double compare(double x, double y)
{
	return (x < y) + 2 * (x <= y) + 4 * (x == y) + 8 * (x != y) + 16 * (x >= y) + 32 * (x > y);
}

typedef struct
{
	const char *name;
	double (*function)(double x, double y);
	int lowest;
	int highest;
} two_arguments;

static const two_arguments functions_of_two[] =
{
	{"add", add, -1022, -1010},	/* So that many results are denormal */
	{"subtract", subtract, -1022, -1010},
	{"multiply", multiply, -540, -500},
	{"divide", divide, -1022, 1023},
	{"compare", compare, -1, 0},
	{"atan2", atan2, -40, 40},
	{"pow", pow, -6, 6},
	{"fmod", fmod, -20, 40}
};

/* The parts of a number, and putting them together */
static void add_parts(double x)
{
	double whole;
	int exponent;
	add_double(frexp(x, &exponent));
	if (exponent > -2000 && exponent < 2000)
	{
		add_word(exponent);
	}
	add_double(modf(x, &whole));
	add_double(whole);
	add_double(fabs(x));
	add_double(copysign(3.0, x));
	add_double(copysign(x, -1.0));
	add_double(ldexp(x, 5));
	add_double(ldexp(x, -1040));
	add_double(scalbn(x, 2000));
	add_word((isnan(x) != 0) + 2 * (isinf(x) != 0) + 4 * (isnormal(x) != 0) + 8 * (isfinite(x) != 0));
}

/* Arithmetic in single precision */
#ifdef LIKE_68882
/* The 68882's single multiplication and division have their result's 24 bits even if it is too small to have
   so many in memory, where it is rounded again */
static float single(double exact)
{
	int exponent;
	float bits = frexp(exact, &exponent);
	return ldexp(bits, exponent);
}
#endif

static void add_singles(double x, double y)
{
	volatile float a = x;
	volatile float b = y;
	volatile float sum = a + b;
	volatile float difference = a - b;
#ifdef LIKE_68882
	volatile float product = single((double)a * b);
	volatile float ratio = single((double)a / b);
#else
	volatile float product = a * b;
	volatile float ratio = a / b;
#endif
	add_double(sum);
	add_double(difference);
	add_double(product);
	add_double(ratio);
	add_word((a < b) + 2 * (a <= b) + 4 * (a == b) + 8 * (a >= b) + 16 * (a > b));
}

static void start(const char *name)
{
	printf("%s", name);
	state = 12345;
	hash = 1;
}

/* Prints the hash so far, and starts another */
static void show(void)
{
	printf(" %08X", hash);
	hash = 1;
}

int main(void)
{
	int f;
	int n;
	int m;
	for (f = 0; f < (int)(sizeof(functions) / sizeof(functions[0])); f++)
	{
		const one_argument *it = &functions[f];
		start(it->name);
		for (n = 0; n < SPECIALS; n++)
		{
			add_double(it->function(special_double(n)));
		}
		show();
		for (n = 0; n < COUNT; n++)
		{
			add_double(it->function(random_double(it->lowest, it->highest)));
		}
		show();
		printf("\n");
	}
	for (f = 0; f < (int)(sizeof(functions_of_two) / sizeof(functions_of_two[0])); f++)
	{
		const two_arguments *it = &functions_of_two[f];
		start(it->name);
		for (n = 0; n < SPECIALS; n++)
		{
			for (m = 0; m < SPECIALS; m++)
			{
				add_double(it->function(special_double(n), special_double(m)));
			}
		}
		show();
		for (n = 0; n < COUNT; n++)
		{
			double x = random_double(it->lowest, it->highest);
			add_double(it->function(x, random_double(it->lowest, it->highest)));
		}
		for (n = 0; n < COUNT; n++)
		{
			double x = awkward_double(5, -4, 4);
			add_double(it->function(x, awkward_double(5, -4, 4)));
		}
		/* Sums of numbers with exponents about 32 apart, where a word of the smaller goes */
		for (n = 0; it->function == add && n < 4 * COUNT; n++)
		{
			double x = random_double(0, 0);
			double y = random_double(-29 - n % 8, -29 - n % 8);
			add_double(x + y);
			add_double(y - x);
			x = x < 0 ? -1.0 : 1.0;		/* Less a little, a power of 2 loses the bit at its top */
			add_double(x + y);
			add_double(y - x);
		}
		show();
		printf("\n");
	}
	start("single");
	for (n = 0; n < SPECIALS; n++)
	{
		for (m = 0; m < SPECIALS; m++)
		{
			add_singles(special_double(n), special_double(m));
		}
	}
	show();
	for (n = 0; n < COUNT; n++)
	{
		double x = random_double(-75, 65);
		add_singles(x, random_double(-75, 65));
		x = awkward_double(5, -75, -60);	/* Products and ratios that are often denormal, or near it */
		add_singles(x, awkward_double(5, -75, -60));
		add_singles(x, awkward_double(5, 60, 75));
		/* Exact numbers with few bits, whose products are often half way */
		x = (int)(next() >> 8) % 8192;
		add_singles(x, (int)(next() >> 8) % 8192);
	}
	show();
	printf("\n");
	start("parts");
	for (n = 0; n < SPECIALS; n++)
	{
		add_parts(special_double(n));
	}
	show();
	for (n = 0; n < COUNT; n++)
	{
		add_parts(random_double(-1022, 1023));
	}
	show();
	printf("\n");
	return 0;
}
