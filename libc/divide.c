/*
 * divide.c - small functions for whole numbers, and searching
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <stdlib.h>

long labs(long n)
{
	return n < 0 ? -n : n;
}

div_t div(int number, int divisor)
{
	div_t result;
	result.quot = number / divisor;
	result.rem = number - result.quot * divisor;
	return result;
}

ldiv_t ldiv(long number, long divisor)
{
	ldiv_t result;
	result.quot = number / divisor;
	result.rem = number - result.quot * divisor;
	return result;
}

long atol(const char *s)
{
	return strtol(s, NULL, 10);
}

void *bsearch(const void *key, const void *array, size_t count, size_t size, int (*compare)(const void *, const void *))
{
	const char *base = array;
	while (count != 0)
	{
		size_t half = count / 2;
		const char *middle = base + half * size;
		int order = compare(key, middle);
		if (order == 0)
		{
			return (void *)middle;
		}
		if (order > 0)
		{
			base = middle + size;
			half = count - half - 1;
		}
		count = half;
	}
	return NULL;
}
