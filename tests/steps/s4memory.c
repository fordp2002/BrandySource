/*
 * s4memory.c - sorts numbers in memory from malloc, and gives it back
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT 1000
#define ROUNDS 5

static int compare(const void *a, const void *b)
{
	int left = *(const int *)a;
	int right = *(const int *)b;
	return (left > right) - (left < right);
}

/* Returns whether all is well */
static int sort_some(void)
{
	int *numbers = malloc(COUNT * sizeof(int));
	int *copy = malloc(COUNT * sizeof(int));
	int right = numbers != NULL && copy != NULL;
	int n;
	if (right)
	{
		for (n = 0; n < COUNT; n++)
		{
			numbers[n] = n * 7919 % COUNT;	/* Each number once, as 7919 is a prime */
		}
		memcpy(copy, numbers, COUNT * sizeof(int));
		qsort(copy, COUNT, sizeof(int), compare);
		for (n = 0; n < COUNT; n++)
		{
			right = right && copy[n] == n && numbers[n] == n * 7919 % COUNT;
		}
	}
	free(copy);
	free(numbers);
	return right;
}

int main(void)
{
	int right = 0;
	int n;
	for (n = 0; n < ROUNDS; n++)
	{
		right += sort_some();
	}
	printf("%d of %d sorts are right\n", right, ROUNDS);
	return 0;
}
