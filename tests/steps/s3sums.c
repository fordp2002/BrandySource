/*
 * s3sums.c - whole numbers and floating point, with nothing worked out by the compiler
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <math.h>
#include <stdio.h>

static volatile int seven = 7;
static volatile unsigned int large = 4000000000U;
static volatile long long longer = 1234567890123LL;
static volatile double two = 2;

int main(void)
{
	printf("%d %d %d\n", -100 / seven, -100 % seven, seven << 20);
	printf("%u %u\n", large / 7, large % 7);
	printf("%lld %lld\n", longer * seven, longer / seven);
	printf("%.6f %.6f %.6f\n", sqrt(two), two / seven, sin(two));
	printf("%d %d\n", (int)(two * 1.75), two / 3 < 0.7);
	return 0;
}
