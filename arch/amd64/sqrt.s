# sqrt.s - square roots by the CPU's own instruction, which rounds as fdlibm does
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
# Licence: GPL-3.0

	.globl	__ieee754_sqrt

	.text
# double __ieee754_sqrt(double x)
__ieee754_sqrt:
	sqrtsd	%xmm0, %xmm0
	ret
