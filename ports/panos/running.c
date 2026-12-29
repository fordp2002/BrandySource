/*
 * running.c - running programs without the interpreter of 32016 code, in place of Panos's programs/running*.c
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * So far the only programs are the commands that are a part of Panos, in its directory system. programs/running.h
 * describes these procedures. Those that are about programs in 32016 code have nothing to do.
 */

#include <stddef.h>
#include "disc/filing.h"
#include "native/run.h"
#include "panos/way_out.h"
#include "programs/running.h"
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

/* ---- Programs from files ---- */

/* Panos asks before it takes a file for 32016 code, so this keeps all of them from that */
bool native_is_program(const void *file, uint32_t length)
{
	(void)file;
	(void)length;
	return true;
}

result_t native_run(result_t *ended, const void *file, uint32_t length, const struct program_request *request)
{
	(void)ended;
	(void)file;
	(void)length;
	return Program_Error(PROGRAM_WRONG_FILE, request->file.text, request->file.count);
}

/* ---- What only 32016 code needs ---- */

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
