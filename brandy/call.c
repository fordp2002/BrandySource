/*
 * call.c - CALL and USR to machine code
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Machine code is entered as it is by BBC BASIC on the Archimedes. docs/SPEC-PROGRAM-INTERFACE.md
 * has the registers and the parameter list.
 *
 * Numbers and numeric arrays are passed where they are: variables.c puts the words that the
 * Archimedes has before an array's elements there. Brandy's strings are described in another form,
 * so the code gets information blocks made for the call, and what it did to them is copied back.
 */

#include <string.h>
#include "crt.h"
#include "common.h"
#include "target.h"
#include "basicdefs.h"
#include "errors.h"
#include "lvalue.h"
#include "mos.h"
#include "stack.h"
#include "statement.h"
#include "strings.h"
#include "call.h"
#include "callcode.h"

#define MOST_PARAMETERS 64
#define LONGEST_STRING 255
#define BLOCK_SIZE 5		/* Of a string information block: the address, then the length */
#define REGISTER_VARIABLES 8	/* A% to H% */

/* The Archimedes' numbers for the types of variable */
#define TYPE_BYTE 0
#define TYPE_INTEGER 4
#define TYPE_REAL 8
#define TYPE_STRING 0x80
#define TYPE_DOLLAR 0x81	/* $address */
#define TYPE_ARRAY 0x100	/* Added to the type of the elements */

/* An entry in the parameter list */
typedef struct
{
	void *address;
	unsigned int type;
} call_parameter;

/* A string or a string array, and the information blocks made for it */
typedef struct
{
	basicstring *strings;
	int count;
	byte *blocks;
	basicstring *changed;	/* The new strings, or NIL if the code changed none */
} string_group;

typedef struct
{
	call_parameter list[MOST_PARAMETERS];
	void *arrays[MOST_PARAMETERS];	/* What the entries for arrays point to */
	byte blocks[MOST_PARAMETERS][8];	/* For strings that are not in an array */
	string_group groups[MOST_PARAMETERS];
	int group_count;
} call_state;

static void *get_memory(size_t size)
{
	void *memory = alloc_stackmem(size);

	if (memory == NIL)
	{
		show_error(11, "Not enough memory for CALL");
	}
	return memory;
}

static unsigned int block_address(const byte *block)
{
	unsigned int address;

	memcpy(&address, block, sizeof(address));	/* It can be at an odd address */
	return address;
}

static boolean block_differs(const byte *block, const basicstring *string)
{
	return block[4] != string->stringlen || block_address(block) != (unsigned int)string->stringaddr;
}

/* Returns the information block for a string, if it has one already */
static byte *find_block(const call_state *state, const basicstring *string)
{
	int n;

	for (n = 0; n < state->group_count; n++)
	{
		const string_group *group = &state->groups[n];

		if (string >= group->strings && string < group->strings + group->count)
		{
			return group->blocks + (string - group->strings) * BLOCK_SIZE;
		}
	}
	return NIL;
}

static void make_blocks(call_state *state, basicstring *strings, int count, byte *blocks)
{
	string_group *group = &state->groups[state->group_count];
	int n;

	state->group_count++;
	group->strings = strings;
	group->count = count;
	group->blocks = blocks;
	group->changed = NIL;
	for (n = 0; n < count; n++)
	{
		unsigned int address = (unsigned int)strings[n].stringaddr;

		if (strings[n].stringlen > LONGEST_STRING)
		{
			error(ERR_STRINGLEN);
			return;
		}
		memcpy(blocks, &address, sizeof(address));
		blocks[4] = strings[n].stringlen;
		blocks += BLOCK_SIZE;
	}
}

/* Makes the Archimedes' form of a string array, and returns its address */
static void *convert_string_array(call_state *state, const basicarray *array)
{
	byte *blocks = find_block(state, array->arraystart.stringbase);
	int header = array->dimcount + 2;
	int *words;

	if (blocks != NIL)		/* The same array has been named before */
	{
		return (int *)blocks - header;
	}
	words = get_memory(header * sizeof(int) + array->arrsize * BLOCK_SIZE);
	memcpy(words, array->dimsize, array->dimcount * sizeof(int));
	words[array->dimcount] = 0;
	words[array->dimcount + 1] = array->arrsize;
	make_blocks(state, array->arraystart.stringbase, array->arrsize, (byte *)(words + header));
	return words;
}

/* Arrays are done before anything else, so that an element named as well shares the array's block */
static void convert_array(call_state *state, const lvalue *variable, int entry)
{
	const basicarray *array = *variable->address.arrayaddr;
	void *address;

	if (variable->typeinfo == VAR_STRARRAY)
	{
		state->list[entry].type = TYPE_ARRAY + TYPE_STRING;
		address = convert_string_array(state, array);
	}
	else
	{
		state->list[entry].type = TYPE_ARRAY + (variable->typeinfo == VAR_INTARRAY ? TYPE_INTEGER : TYPE_REAL);
		address = array->arraystart.intbase - (array->dimcount + 2);
	}
	state->arrays[entry] = address;
	state->list[entry].address = &state->arrays[entry];
}

static void convert_variable(call_state *state, const lvalue *variable, int entry)
{
	call_parameter *parameter = &state->list[entry];

	/* An address used with an indirection operator is in the same place as the others' pointers */
	parameter->address = variable->address.charaddr;
	switch (variable->typeinfo)
	{
		case VAR_INTBYTEPTR:
		{
			parameter->type = TYPE_BYTE;
		}
		break;

		case VAR_INTWORD:
		case VAR_INTWORDPTR:
		{
			parameter->type = TYPE_INTEGER;
		}
		break;

		case VAR_FLOAT:
		case VAR_FLOATPTR:
		{
			parameter->type = TYPE_REAL;
		}
		break;

		case VAR_DOLSTRPTR:
		{
			parameter->type = TYPE_DOLLAR;
		}
		break;

		default:	/* VAR_STRINGDOL */
		{
			parameter->type = TYPE_STRING;
			parameter->address = find_block(state, variable->address.straddr);
			if (parameter->address == NIL)
			{
				parameter->address = state->blocks[entry];
				make_blocks(state, variable->address.straddr, 1, state->blocks[entry]);
			}
		}
		break;
	}
}

/* Makes new strings from the blocks that have changed. The old ones stay for now, because the
   code may have exchanged blocks, as when it sorts an array. */
static void copy_strings(string_group *group)
{
	int n;

	for (n = 0; n < group->count && !block_differs(group->blocks + n * BLOCK_SIZE, &group->strings[n]); n++)
	{
	}
	if (n == group->count)
	{
		return;
	}
	group->changed = get_memory(group->count * sizeof(basicstring));
	for (n = 0; n < group->count; n++)
	{
		const byte *block = group->blocks + n * BLOCK_SIZE;
		basicstring string = group->strings[n];

		if (block_differs(block, &string))
		{
			unsigned int address = block_address(block);

			string.stringlen = block[4];
			if (string.stringlen > 0 && (address < mos->memory_start || address > mos->memory_limit - string.stringlen))
			{
				show_error(242, "CALL gave a string a bad address");
				return;
			}
			string.stringaddr = alloc_string(string.stringlen);
			memcpy(string.stringaddr, (const char *)address, string.stringlen);
		}
		group->changed[n] = string;
	}
}

static void replace_strings(string_group *group)
{
	int n;

	for (n = 0; group->changed != NIL && n < group->count; n++)
	{
		if (group->changed[n].stringaddr != group->strings[n].stringaddr)
		{
			free_string(group->strings[n]);
			group->strings[n] = group->changed[n];
		}
	}
}

/* Returns whether the code came back with V set */
static int run_code(int32 address, const call_parameter *list, int count, unsigned int *result)
{
	unsigned int registers[12];
	int n;

	/* Below its workspace is Brandy itself */
	if (address % CODE_ALIGNMENT != 0 || (unsigned int)address < (unsigned int)basicvars.workspace
		|| (unsigned int)address >= mos->memory_limit)
	{
		show_error(242, "Machine code cannot be at that address");
		return 0;
	}
	for (n = 0; n < REGISTER_VARIABLES; n++)
	{
		registers[n] = basicvars.staticvars[A_PERCENT + n].varentry.varinteger;
	}
	registers[8] = (unsigned int)mos;
	registers[9] = (unsigned int)list;
	registers[10] = count;
	registers[11] = (unsigned int)basicvars.stringwork;
	mos->new_code(basicvars.workspace, mos->memory_limit - (unsigned int)basicvars.workspace);
	return enter_code(registers, address, result);
}

void tube_call_code(int32 address, const lvalue variables[], int count)
{
	call_state state;
	byte *stack_top = basicvars.stacktop.bytesp;
	unsigned int result;
	int failed;
	int n;

	state.group_count = 0;
	for (n = 0; n < count; n++)
	{
		if ((variables[n].typeinfo & VAR_ARRAY) != 0)
		{
			convert_array(&state, &variables[n], count - 1 - n);
		}
	}
	for (n = 0; n < count; n++)
	{
		if ((variables[n].typeinfo & VAR_ARRAY) == 0)
		{
			convert_variable(&state, &variables[n], count - 1 - n);
		}
	}
	failed = run_code(address, state.list, count, &result);
	for (n = 0; n < state.group_count; n++)
	{
		copy_strings(&state.groups[n]);
	}
	for (n = 0; n < state.group_count; n++)
	{
		replace_strings(&state.groups[n]);
	}
	basicvars.stacktop.bytesp = stack_top;
	/* Code can leave V set by accident, and then the result can be anything */
	if (failed && result % CODE_ALIGNMENT == 0 && result >= LOWEST_ERROR && result < mos->memory_limit)
	{
		show_error(*(code_error_number *)result, (char *)result + sizeof(code_error_number));
	}
}

/* CALL, from its address on. basicvars.current is after the address. */
void tube_call(int32 address)
{
	lvalue variables[MOST_PARAMETERS];
	int count = 0;

	while (*basicvars.current == ',')
	{
		if (count == MOST_PARAMETERS)
		{
			show_error(31, "Too many variables for CALL");
			return;
		}
		basicvars.current++;
		get_lvalue(&variables[count]);
		switch (variables[count].typeinfo)
		{
			case VAR_UINT8:
			case VAR_INTLONG:
			case VAR_INT64PTR:
			case VAR_UINT8ARRAY:
			case VAR_INT64ARRAY:
			{
				error(ERR_UNSUITABLEVAR);
				return;
			}
			break;
		}
		count++;
	}
	check_ateol();
	if (count == 0)
	{
		mos_call(address, 0, NIL);	/* It can be one of the 6502's addresses for the operating system */
	}
	else
	{
		tube_call_code(address, variables, count);
	}
}

int32 tube_usr(int32 address)
{
	unsigned int result = 0;

	run_code(address, NIL, 0, &result);
	return result;
}
