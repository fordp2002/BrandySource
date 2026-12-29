/*
 * running.c - running programs without the interpreter of 32016 code, in place of Panos's programs/running*.c
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * programs/running.h describes these procedures. Those that are about programs in 32016 code have nothing to do. programs.c
 * has what loads the programs that we do run.
 */

#include <stddef.h>
#include "disc/filing.h"
#include "native/run.h"
#include "panos/way_out.h"
#include "programs/running.h"
#include "programs/running_private.h"
#include "system/prompt.h"
#include "system/system.h"

void (*running_serve_events)(struct environment *place);
uint32_t running_panos_module;

/* ---- Ending a program ---- */

struct level
{
	way_out_t way_out;
};

static struct level current;
static result_t ending;

result_t running_protect(result_t (*procedure)(const void *argument), const void *argument)
{
	const struct level caller = current;
	result_t result;
	if (WAY_OUT_SET(current.way_out) == 0)
	{
		result = procedure(argument);
	}
	else
	{
		result = ending;
	}
	current = caller;
	return result;
}

void running_end(result_t error)
{
	ending = error;
	WAY_OUT_TAKE(current.way_out);
}

/* ---- What Panos's procedures call, when they are for a program ---- */

/* link_directory.c copies what it gives to a program's own procedure to the program's stack, for 32016 code cannot reach
   Panos's. This is instead of that stack. */
#define COPIES_SIZE 2048

static uint32_t copies[COPIES_SIZE / 4];

struct cpu running_cpu =
{
	.sp = 0
};

address_t running_push(const void *from, uint32_t size)
{
	if (running_cpu.sp == 0)
	{
		running_cpu.sp = ADDRESS_OF(copies) + COPIES_SIZE;
	}
	if (running_cpu.sp - ADDRESS_OF(copies) < size + 4)
	{
		System_RangeError(0);
	}
	running_cpu.sp = (running_cpu.sp - size) & ~3;
	if (from != NULL)
	{
		bytes_copy(AT(running_cpu.sp), from, size);
	}
	return running_cpu.sp;
}

address_t running_push_text(const char *text, uint32_t length)
{
	address_t address = running_push(NULL, length + 1);
	char *to = AT(address);
	bytes_copy((uint8_t *)to, (const uint8_t *)text, length);
	to[length] = '\0';
	return address;
}

/* The program's procedure is in C, and those here have 3 or 4 arguments */
uint32_t running_call(address_t procedure, const uint32_t *arguments, uint32_t count, enum running_level level)
{
	(void)level;
	if (count == 3)
	{
		return ((uint32_t (*)(uint32_t, uint32_t, uint32_t))AT(procedure))(arguments[0], arguments[1], arguments[2]);
	}
	return ((uint32_t (*)(uint32_t, uint32_t, uint32_t, uint32_t))AT(procedure))(arguments[0], arguments[1], arguments[2],
		arguments[3]);
}

/* ---- What only 32016 code needs ---- */

/* programs.c does not give a program the procedures that would use these three */
driver_t running_driver(address_t procedure)
{
	(void)procedure;
	return NULL;
}

void running_signal(result_t error, uint32_t second)
{
	(void)error;
	(void)second;
}

uint32_t cpu_load(const struct cpu *cpu, uint32_t address)
{
	(void)cpu;
	(void)address;
	return 0;
}

void running_start(void)
{
}

bool running_is_active(void)
{
	return false;
}

result_t running_run_program(address_t entry, const struct program_request *request)
{
	(void)entry;
	return Program_Error(PROGRAM_WRONG_FILE, request->file.text, request->file.count);
}

void running_call_procedure(address_t procedure)
{
	(void)procedure;
}

address_t running_own_procedure(void (*procedure)(void))
{
	(void)procedure;
	return NIL;
}

const struct module *running_module(uint32_t number)
{
	(void)number;
	return NULL;
}

void running_get_caller(struct environment *place, uint32_t arguments)
{
	(void)place;
	(void)arguments;
}

void running_resume(const struct environment *place)
{
	(void)place;
}

result_t running_call_condition_handler(address_t handler, uint32_t request, uint32_t reason, struct environment *place,
	struct environment *cause)
{
	(void)handler;
	(void)request;
	(void)reason;
	(void)place;
	(void)cause;
	return CONDITION_NOT_HANDLED;
}

void running_call_event_handler(address_t handler, const uint32_t *data, uint32_t handle, struct environment *interrupted)
{
	(void)handler;
	(void)data;
	(void)handle;
	(void)interrupted;
}

/* ---- Commands that need what is left out ---- */

/* For the command "discs", which cannot tell what is in the BBC's drives */
const char *discs_kind(int number)
{
	return number == 0 ? "The BBC's ADFS" : NULL;
}

/* These have Acorn's compilers make native code, and those compilers are 32016 programs */
static void explain(void)
{
	prompt_put("Acorn's compilers do not run here\n");
}

void command_native(const char *argument)
{
	(void)argument;
	explain();
}

void command_back_end(const char *argument)
{
	(void)argument;
	explain();
}

void command_link(const char *argument)
{
	(void)argument;
	explain();
}
