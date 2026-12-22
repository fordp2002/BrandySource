/*
 * flush.c - makes a PC's CPU take the smallest numbers (denormals) as 0
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The first Raspberry Pi and the Zero do this. Built with arith.c or clibmath.c on a PC, as those files say, it
 * makes arith-flush.txt or clibmath-flush.txt.
 *
 * clibmath.c also needs libc/math.c, for some functions go by a number's bits and some do not, and this library's
 * may differ from the PC's in that. It takes this file's square root and not fdlibm's, for the Pi's is an
 * instruction:
 *
 *   gcc -O0 -w -fno-builtin -D__LITTLE_ENDIAN -Ilibc/include -Wl,--allow-multiple-definition tests/clibmath.c \
 *       tests/flush.c libc/math.c third_party/fdlibm/?_*.c
 */

#include <emmintrin.h>

#define FLUSH_RESULTS 0x8000
#define FLUSH_OPERANDS 0x0040

static void __attribute__((constructor)) flush(void)
{
	_mm_setcsr(_mm_getcsr() | FLUSH_RESULTS | FLUSH_OPERANDS);
}

double __ieee754_sqrt(double x)
{
	__m128d value = _mm_set_sd(x);
	return _mm_cvtsd_f64(_mm_sqrt_sd(value, value));
}
