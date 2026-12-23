# sqrt.s - the 32081 has no square root, so all are worked out by fdlibm
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0

	.globl	___ieee754_sqrt

	.text
___ieee754_sqrt:
	br	___ieee754_sqrt_any
