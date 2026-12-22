/*
 * double.S - arithmetic with doubles on the Raspberry Pi Pico 2, by its double-precision coprocessor
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * These take the place of GCC's library's. The sequences of instructions are Raspberry Pi's, which round correctly, but
 * take the smallest numbers (denormals) as 0. Interrupts here never use the coprocessor, so nothing saves its registers.
 */

	.syntax	unified
	.thumb

#include "../../third_party/pico-sdk/dcp_instr.inc.S"
#include "../../third_party/pico-sdk/dcp_canned.inc.S"

	.macro	function name
	.section .text.\name, "ax"
	.balign	4
	.global	\name
	.thumb_func
\name:
	.endm

/* Returns 1 if the condition is true, otherwise 0. RCMP sets the flags, and only V if a number is NaN. */
	.macro	answer true, false
	ADD0
	RCMP	apsr_nzcv
	ite	\true
	mov\true	r0, #1
	mov\false	r0, #0
	bx	lr
	.endm

function __aeabi_drsub
	eor	r1, r1, #0x80000000
	b	__aeabi_dadd

/* The linker keeps these two together, as they are in one section */
function __aeabi_dadd
	dcp_dadd_m r0,r1,r0,r1,r2,r3
	bx	lr
	.global	__aeabi_dsub
	.thumb_func
__aeabi_dsub:
	eor	r3, r3, #0x80000000
	b	__aeabi_dadd

function __aeabi_dmul
	push	{r4, lr}
	dcp_dmul_m r0,r1,r0,r1,r2,r3,r0,r1,r2,r3,r4,r12,r14
	pop	{r4, pc}

function __aeabi_ddiv
	dcp_ddiv_m r0,r1,r0,r1,r2,r3,r0,r1,r2,r3,r12
	bx	lr

function __ieee754_sqrt
	dcp_dsqrt_m r0,r1,r0,r1,r0,r1,r2,r3,r12
	bx	lr

function __aeabi_dcmplt
	WXUP	r2, r3
	WYUP	r0, r1
	b	1f
	.global	__aeabi_dcmpgt
	.thumb_func
__aeabi_dcmpgt:
	WXUP	r0, r1
	WYUP	r2, r3
1:
	answer	hi, ls

function __aeabi_dcmple
	WXUP	r2, r3
	WYUP	r0, r1
	b	1f
	.global	__aeabi_dcmpge
	.thumb_func
__aeabi_dcmpge:
	WXUP	r0, r1
	WYUP	r2, r3
1:
	answer	hs, lo

function __aeabi_dcmpeq
	WXUP	r0, r1
	WYUP	r2, r3
	answer	eq, ne

function __aeabi_dcmpun
	WXUP	r0, r1
	WYUP	r2, r3
	answer	vs, vc

function __aeabi_i2d
	dcp_int2double_m r0,r1,r0
	bx	lr

function __aeabi_ui2d
	dcp_uint2double_m r0,r1,r0
	bx	lr

function __aeabi_d2iz
	dcp_double2int_m r0,r0,r1
	bx	lr

function __aeabi_d2uiz
	dcp_double2uint_m r0,r0,r1
	bx	lr

/* 64-bit integers. The high word times 2^32 and the low word are exact, so only their sum is rounded. */
function __aeabi_l2d
	push	{r0, lr}
	mov	r0, r1
	bl	__aeabi_i2d
1:
	pop	{r2}
	cbz	r1, 2f			/* Its exponent is not to be changed if it is 0 */
	add	r1, r1, #32 << 20
2:
	push	{r0, r1}
	mov	r0, r2
	bl	__aeabi_ui2d
	pop	{r2, r3}
	bl	__aeabi_dadd
	pop	{pc}
	.global	__aeabi_ul2d
	.thumb_func
__aeabi_ul2d:
	push	{r0, lr}
	mov	r0, r1
	bl	__aeabi_ui2d
	b	1b
