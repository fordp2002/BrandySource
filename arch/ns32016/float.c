/*
 * float.c - floating point that the 32081 leaves to software
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * The 32081 has no infinities, NaNs or denormals, and stops at them, as it does if a result is too large or too
 * small or something is divided by 0. Then this obeys the instruction, with the routines that GCC has for CPUs without
 * floating point. So programs have all of IEEE 754, and only the unusual numbers are slow.
 */

/* As start.s puts them on the stack */
typedef struct
{
	unsigned int sp;
	unsigned int fp;
	unsigned int registers[8];	/* R7 first */
	unsigned int floats[8];
	unsigned int pc;
	unsigned short module;
	unsigned short psr;
} float_context;

typedef union
{
	double value;
	unsigned int word[2];	/* The low one first */
} double_bits;

typedef union
{
	float value;
	unsigned int word;
} float_bits;

/* How an instruction uses an operand */
typedef enum
{
	OPERAND_READ,
	OPERAND_WRITE,
	OPERAND_CHANGE
} operand_use;

#define FORMAT_9 0x3E	/* Its first byte: conversions */
#define FORMAT_11 0xBE	/* Arithmetic */

/* The operations of format 9, and those of format 11 */
enum
{
	MOVIF, LFSR, MOVLF, MOVFL, ROUND, TRUNC, SFSR, FLOOR
};
enum
{
	ADD = 0, MOVE = 1, COMPARE = 2, SUBTRACT = 4, NEGATE = 5, DIVIDE = 8, MULTIPLY = 12, ABSOLUTE = 13
};

#define PSR_L 0x04
#define PSR_Z 0x40
#define PSR_N 0x80

#define SIGN 0x80000000U
#define DOUBLE_INFINITY 0x7FF00000U
#define FLOAT_INFINITY 0x7F800000U

/* GCC's, which use no floating point instructions but to move numbers */
double __adddf3(double a, double b);
double __subdf3(double a, double b);
double __muldf3(double a, double b);
double __divdf3(double a, double b);
float __addsf3(float a, float b);
float __subsf3(float a, float b);
float __mulsf3(float a, float b);
float __divsf3(float a, float b);
double __floatsidf(int value);
float __floatsisf(int value);
float __truncdfsf2(double value);
double __extendsfdf2(float value);
int __fixdfsi(double value);

static float_context *context;
static const unsigned char *code;	/* The next byte of the instruction */

static unsigned int *general_register(unsigned int n)
{
	return &context->registers[7 - n];
}

/* Numbers in instructions have their high byte first, and the top bits say how many bytes there are */
static int displacement(void)
{
	int value = *code++;
	if ((value & 0x80) == 0)
	{
		return (value ^ 0x40) - 0x40;
	}
	if ((value & 0x40) == 0)
	{
		value = (value & 0x3F) << 8 | *code++;
		return (value ^ 0x2000) - 0x2000;
	}
	value = (value & 0x3F) << 8 | *code++;
	value = value << 8 | *code++;
	value = value << 8 | *code++;
	return (value ^ 0x20000000) - 0x20000000;
}

/* Where an operand is. mode is its five bits, and index the byte that a scaled mode has. */
static unsigned char *find_operand(unsigned int mode, unsigned int index, int size, int is_float, operand_use use)
{
	static unsigned char constant[8];
	unsigned int base = 0;
	int n;
	if (mode >= 28)
	{
		/* Its base is not pushed or popped */
		return find_operand(index >> 3, 0, size, 0, OPERAND_CHANGE) + (*general_register(index & 7) << (mode - 28));
	}
	if (mode < 8)
	{
		return (unsigned char *)(is_float ? &context->floats[mode] : general_register(mode));
	}
	if (mode < 16)
	{
		return (unsigned char *)(*general_register(mode - 8) + displacement());
	}
	switch (mode)
	{
		case 20:	/* A constant */
			{
				for (n = size - 1; n >= 0; n--)
				{
					constant[n] = *code++;
				}
				return constant;
			}
		case 21:	/* Absolute */
			{
				return (unsigned char *)displacement();
			}
		case 22:	/* External: the module's link table has the address */
			{
				base = ((unsigned int *)(unsigned int)context->module)[1];
				base = *(unsigned int *)(base + 4 * displacement());
				return (unsigned char *)(base + displacement());
			}
		case 23:	/* The top of the stack */
			{
				if (use == OPERAND_WRITE)
				{
					context->sp -= size;
				}
				base = context->sp;
				if (use == OPERAND_READ)
				{
					context->sp += size;
				}
				return (unsigned char *)base;
			}
		case 16:
		case 24:
			{
				base = context->fp;
				break;
			}
		case 17:
		case 25:
			{
				base = context->sp;
				break;
			}
		case 18:
		case 26:
			{
				base = *(unsigned int *)(unsigned int)context->module;
				break;
			}
		case 27:
			{
				base = context->pc;
				break;
			}
	}
	base += displacement();
	if (mode < 24)
	{
		base = *(unsigned int *)base + displacement();
	}
	return (unsigned char *)base;
}

static double read_double(const unsigned char *from)
{
	double_bits bits;
	bits.word[0] = ((const unsigned int *)from)[0];
	bits.word[1] = ((const unsigned int *)from)[1];
	return bits.value;
}

static void write_double(unsigned char *to, double value)
{
	double_bits bits;
	bits.value = value;
	((unsigned int *)to)[0] = bits.word[0];
	((unsigned int *)to)[1] = bits.word[1];
}

static float read_float(const unsigned char *from)
{
	float_bits bits;
	bits.word = *(const unsigned int *)from;
	return bits.value;
}

static void write_float(unsigned char *to, float value)
{
	float_bits bits;
	bits.value = value;
	*(unsigned int *)to = bits.word;
}

/* As a whole number that is in order when the numbers are, apart from a NaN. Both zeros are 0. */
static long long order(double value)
{
	double_bits bits;
	long long size;
	bits.value = value;
	size = (long long)(bits.word[1] & ~SIGN) << 32 | bits.word[0];
	return bits.word[1] & SIGN ? -size : size;
}

static int is_nan(long long ordered)
{
	const long long infinity = (long long)DOUBLE_INFINITY << 32;
	return ordered > infinity || ordered < -infinity;
}

/* GCC's compiler looks at L after a comparison. It is set if one of them is not a number. */
static void compare(double first, double second)
{
	const long long a = order(first);
	const long long b = order(second);
	unsigned int psr = context->psr & ~(PSR_N | PSR_Z | PSR_L);
	if (is_nan(a) || is_nan(b))
	{
		psr |= PSR_L;
	}
	else if (a == b)
	{
		psr |= PSR_Z;
	}
	else if (a > b)
	{
		psr |= PSR_N;
	}
	context->psr = psr;
}

/* The nearest whole number there is, so the greatest if value is too large. It is 0 for a NaN. If value is not too
   large, it is so small that it is between -1 and 1, or the 32081 would have done this. */
static int to_integer(double value, int operation)
{
	const long long ordered = order(value);
	if (is_nan(ordered))
	{
		return 0;
	}
	return operation == FLOOR && ordered < 0 && ordered > -((long long)0x3FF00000 << 32) ? -1 : __fixdfsi(value);
}

static double arithmetic_double(int operation, double a, double b)
{
	switch (operation)
	{
		case ADD:
			{
				return __adddf3(b, a);
			}
		case SUBTRACT:
			{
				return __subdf3(b, a);
			}
		case MULTIPLY:
			{
				return __muldf3(b, a);
			}
		default:
			{
				return __divdf3(b, a);
			}
	}
}

static float arithmetic_float(int operation, float a, float b)
{
	switch (operation)
	{
		case ADD:
			{
				return __addsf3(b, a);
			}
		case SUBTRACT:
			{
				return __subsf3(b, a);
			}
		case MULTIPLY:
			{
				return __mulsf3(b, a);
			}
		default:
			{
				return __divsf3(b, a);
			}
	}
}

/* f, operation and the modes are as in the instruction. The last has its index byte above it. */
static int format_11(int is_float, int operation, unsigned int mode_1, unsigned int mode_2)
{
	const int size = is_float ? 4 : 8;
	const unsigned char *from = find_operand(mode_1 & 31, mode_1 >> 8, size, 1, OPERAND_READ);
	const double a = is_float ? 0 : read_double(from);
	const float a_float = is_float ? read_float(from) : 0;
	unsigned char *to;
	switch (operation)
	{
		case NEGATE:
		case ABSOLUTE:
		case MOVE:
			{
				unsigned int low = *(const unsigned int *)from;
				unsigned int high = is_float ? low : ((const unsigned int *)from)[1];
				high = operation == NEGATE ? high ^ SIGN : operation == ABSOLUTE ? high & ~SIGN : high;
				to = find_operand(mode_2 & 31, mode_2 >> 8, size, 1, OPERAND_WRITE);
				if (!is_float)
				{
					*(unsigned int *)to = low;
				}
				*(unsigned int *)(to + size - 4) = high;
				return 1;
			}
		case COMPARE:
			{
				to = find_operand(mode_2 & 31, mode_2 >> 8, size, 1, OPERAND_READ);
				if (is_float)
				{
					compare(__extendsfdf2(a_float), __extendsfdf2(read_float(to)));
				}
				else
				{
					compare(a, read_double(to));
				}
				return 1;
			}
		case ADD:
		case SUBTRACT:
		case MULTIPLY:
		case DIVIDE:
			{
				to = find_operand(mode_2 & 31, mode_2 >> 8, size, 1, OPERAND_CHANGE);
				if (is_float)
				{
					write_float(to, arithmetic_float(operation, a_float, read_float(to)));
				}
				else
				{
					write_double(to, arithmetic_double(operation, a, read_double(to)));
				}
				return 1;
			}
	}
	return 0;
}

/* length is that of the whole number, less one */
static int format_9(int length, int is_float, int operation, unsigned int mode_1, unsigned int mode_2)
{
	const int from_size = operation == MOVLF ? 8 : is_float || operation == MOVFL ? 4 : 8;
	const unsigned char *from;
	unsigned char *to;
	int value;
	if (operation == MOVIF || operation == LFSR || operation == SFSR)
	{
		return 0;	/* These cannot fail */
	}
	from = find_operand(mode_1 & 31, mode_1 >> 8, from_size, 1, OPERAND_READ);
	if (operation == MOVLF)
	{
		const float result = __truncdfsf2(read_double(from));
		write_float(find_operand(mode_2 & 31, mode_2 >> 8, 4, 1, OPERAND_WRITE), result);
		return 1;
	}
	if (operation == MOVFL)
	{
		const double result = __extendsfdf2(read_float(from));
		write_double(find_operand(mode_2 & 31, mode_2 >> 8, 8, 1, OPERAND_WRITE), result);
		return 1;
	}
	value = to_integer(is_float ? __extendsfdf2(read_float(from)) : read_double(from), operation);
	to = find_operand(mode_2 & 31, mode_2 >> 8, length + 1, 0, OPERAND_WRITE);
	switch (length)
	{
		case 0:
			{
				*to = value;
				break;
			}
		case 1:
			{
				*(unsigned short *)to = value;
				break;
			}
		default:
			{
				*(unsigned int *)to = value;
				break;
			}
	}
	return 1;
}

/* Called by start.s. Returns 0 if the instruction is not one of the 32081's. */
int float_trap(float_context *stacked)
{
	const unsigned char *start = (const unsigned char *)stacked->pc;
	const unsigned int bits = start[1] | start[2] << 8;
	unsigned int mode_1 = bits >> 11;
	unsigned int mode_2 = bits >> 6 & 31;
	int done = 0;
	context = stacked;
	code = start + 3;
	if (mode_1 >= 28)
	{
		mode_1 |= *code++ << 8;
	}
	if (mode_2 >= 28)
	{
		mode_2 |= *code++ << 8;
	}
	if (start[0] == FORMAT_11 && (bits & 2) == 0)
	{
		done = format_11(bits & 1, bits >> 2 & 15, mode_1, mode_2);
	}
	else if (start[0] == FORMAT_9)
	{
		done = format_9(bits & 3, bits >> 2 & 1, bits >> 3 & 7, mode_1, mode_2);
	}
	if (done)
	{
		stacked->pc = (unsigned int)code;
	}
	return done;
}
