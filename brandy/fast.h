/*
 * fast.h - short ways to do what Matrix Brandy does most often
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Brandy does its arithmetic with 64 bits, and calls a function for each value that goes on or
 * comes off its stack. On these CPUs both cost much more than the arithmetic does. These work on
 * the stack directly, when the values fit in 32 bits or are floating point, and give the same
 * results as the functions in stack.c. When they return FALSE they have changed nothing.
 */

#ifndef FAST_H
#define FAST_H

#include "tokens.h"
#include "stack.h"

#define FAST static __inline__ __attribute__((always_inline, unused))
#define SELDOM __attribute__((noinline))	/* So that its registers are not saved when it is not used */

extern byte ateol[];
extern void check_ateol(void);

/* Most statements end properly, so only one that does not needs the function */
FAST void fast_check_ateol(void)
{
	if (!ateol[*basicvars.current])
	{
		check_ateol();
	}
}

#ifdef __m68k__
/* The number after a token, lowest byte first. The 68000 is slow at shifts by more than 8,
   and cannot read four bytes at any address. */
FAST int32 fast_offset(const byte *token)
{
	int32 value;
#ifdef __HAVE_68881__
	__asm__
	(
		"move.l	1(%1), %0\n\t"
		"rol.w	#8, %0\n\t"
		"swap	%0\n\t"
		"rol.w	#8, %0"
		: "=d" (value)
		: "a" (token), "m" (*(const byte (*)[5])token)
		: "cc"
	);
#else
	__asm__
	(
		"move.b	4(%1), %0\n\t"
		"lsl.w	#8, %0\n\t"
		"move.b	3(%1), %0\n\t"
		"swap	%0\n\t"
		"move.b	2(%1), %0\n\t"
		"lsl.w	#8, %0\n\t"
		"move.b	1(%1), %0"
		: "=&d" (value)
		: "a" (token), "m" (*(const byte (*)[5])token)
		: "cc"
	);
#endif
	return value;
}

#undef GET_ADDRESS
#define GET_ADDRESS(p, type) (CAST(basicvars.workspace + fast_offset(p), type))
#endif

FAST void fast_push_int(int32 value)
{
	stack_int *item = (stack_int *)(basicvars.stacktop.bytesp - ALIGNSIZE(stack_int));
	item->itemtype = STACK_INT;
	item->intvalue = value;
	basicvars.stacktop.intsp = item;
}

/* As push_varyint() does, 0 to 255 is pushed as a byte */
FAST void fast_push_varyint(int32 value)
{
	if ((uint32)value < 256)
	{
		stack_uint8 *item = (stack_uint8 *)(basicvars.stacktop.bytesp - ALIGNSIZE(stack_uint8));
		item->itemtype = STACK_UINT8;
		item->uint8value = value;
		basicvars.stacktop.uint8sp = item;
	}
	else
	{
		fast_push_int(value);
	}
}

FAST void fast_push_float(float64 *value)
{
	stack_float *item = (stack_float *)(basicvars.stacktop.bytesp - ALIGNSIZE(stack_float));
	item->itemtype = STACK_FLOAT;
	item->floatvalue = *value;
	basicvars.stacktop.floatsp = item;
}

/* Reads a whole number of up to 32 bits, and returns where the item below it is, or NULL if it is
   something else */
FAST byte *fast_read_int(byte *top, int32 *value)
{
	stackitem type = ((stack_int *)top)->itemtype;
	if (type == STACK_INT)
	{
		*value = ((stack_int *)top)->intvalue;
		return top + ALIGNSIZE(stack_int);
	}
	if (type == STACK_UINT8)
	{
		*value = ((stack_uint8 *)top)->uint8value;
		return top + ALIGNSIZE(stack_uint8);
	}
	return NULL;
}

FAST boolean fast_pop_int(int32 *value)
{
	byte *next = fast_read_int(basicvars.stacktop.bytesp, value);
	if (next == NULL)
	{
		return FALSE;
	}
	basicvars.stacktop.bytesp = next;
	return TRUE;
}

/* Takes both operands off the stack */
FAST boolean fast_pop_ints(int32 *left, int32 *right)
{
	byte *next = fast_read_int(basicvars.stacktop.bytesp, right);
	if (next == NULL)
	{
		return FALSE;
	}
	next = fast_read_int(next, left);
	if (next == NULL)
	{
		return FALSE;
	}
	basicvars.stacktop.bytesp = next;
	return TRUE;
}

/* If the right operand is a whole number and the left one is floating point, takes the right one off */
FAST boolean fast_int_and_float(int32 *right)
{
	byte *next = fast_read_int(basicvars.stacktop.bytesp, right);
	if (next == NULL || ((stack_float *)next)->itemtype != STACK_FLOAT)
	{
		return FALSE;
	}
	basicvars.stacktop.bytesp = next;
	return TRUE;
}

/* Whether what a condition gave is not 0 */
FAST boolean fast_pop_truth(void)
{
	int32 value;
	return fast_pop_int(&value) ? value != 0 : pop_anynum64() != 0;
}

/* If both operands are floating point, returns the left one, which is left on the stack, and
   takes off the right one. Its value stays readable just below. */
FAST stack_float *fast_two_floats(void)
{
	stack_float *right = basicvars.stacktop.floatsp;
	stack_float *left = (stack_float *)((byte *)right + ALIGNSIZE(stack_float));
	if (right->itemtype != STACK_FLOAT || left->itemtype != STACK_FLOAT)
	{
		return NULL;
	}
	basicvars.stacktop.floatsp = left;
	return left;
}

#define FAST_RIGHT(left) ((stack_float *)((byte *)(left) - ALIGNSIZE(stack_float)))->floatvalue

#define FAST_COMPARE_INTS(operator) \
	{ \
		int32 left; \
		int32 right; \
		if (fast_pop_ints(&left, &right)) \
		{ \
			fast_push_int(left operator right ? BASTRUE : BASFALSE); \
			return; \
		} \
	}

#define FAST_COMPARE_FLOATS(operator) \
	{ \
		stack_float *left = fast_two_floats(); \
		if (left != NULL) \
		{ \
			int32 result = left->floatvalue operator FAST_RIGHT(left) ? BASTRUE : BASFALSE; \
			basicvars.stacktop.bytesp += ALIGNSIZE(stack_float); \
			fast_push_int(result); \
			return; \
		} \
	}

#endif
