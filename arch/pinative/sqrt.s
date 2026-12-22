@ sqrt.s - square roots by the VFP's own instruction, which rounds as fdlibm does
@
@ Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
@ Licence: GPL-3.0

	.global	__ieee754_sqrt

	.text
@ double __ieee754_sqrt(double x)
__ieee754_sqrt:
	vsqrt.f64	d0, d0
	bx	lr
