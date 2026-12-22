/*
 * single.c - turns a float into a double on the Raspberry Pi Pico 2, for programs that have any
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * GCC's library has this beside the arithmetic with doubles that double.S replaces, so both cannot be linked. The rest
 * of the arithmetic with floats is the library's.
 */

typedef unsigned int word;
typedef unsigned long long bits;

typedef union
{
	double value;
	bits all;
} double_bits;

double __aeabi_f2d(word number)		/* A float's own bits, as they come in the same register */
{
	double_bits result;
	word exponent = number >> 23 & 0xFF;
	word fraction = number & 0x7FFFFF;
	if (exponent == 0 && fraction != 0)
	{
		int shift = __builtin_clz(fraction) - 8;
		fraction = fraction << shift & 0x7FFFFF;
		exponent = 1 - shift;
	}
	else if (exponent == 0)
	{
		exponent = 127 - 1023;	/* 0 */
	}
	else if (exponent == 0xFF)
	{
		exponent = 0x7FF + 127 - 1023;
	}
	result.all = (bits)(number & 0x80000000) << 32 | (bits)(exponent + 1023 - 127) << 52 | (bits)fraction << 29;
	return result.value;
}
