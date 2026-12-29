/*
 * start.c - starts Panos, in place of its own system/system.c
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include "port.h"
#include "cpu/cpu.h"
#include "panos/command.h"
#include "panos/port_devices.h"
#include "panos/program_private.h"
#include "panos/random.h"
#include "panos/store_device.h"
#include "system/programs.h"

#define GLOBAL_STRINGS_SIZE 4096
#define LEAST_STACK 0x6000	/* The most that was seen in use is 12 KB */
#define MODULE_SIZE 16	/* An entry in the 32016's module table */

const mos_api *mos;
address_t stack_bottom;

static void put(const char *s)
{
	while (*s != '\0')
	{
		Console_Put((uint8_t)*s++);
	}
}

/* Panos has all the memory between its own end and the stack, which is a sixteenth of the whole, but at least 24 KB. Its
   procedures take only addresses of 24 bits from programs, as that is what a 32016 has, so any memory above is not used.
   The Pico 2 is different: see addresses.h.
   Only 32016 programs have modules, so the table that Panos insists on has room for one. */
static void start_store(address_t program_end)
{
	static uint8_t modules[2 * MODULE_SIZE];
	uint32_t limit = mos->memory_limit > CPU_ADDRESS_BITS ? CPU_ADDRESS_BITS + 1 : mos->memory_limit;
	uint32_t stack_size = (limit - mos->memory_start) / 16;
	stack_bottom = limit - (stack_size < LEAST_STACK ? LEAST_STACK : stack_size);
	Store_Initialise(ADDRESS_OF(modules), ADDRESS_OF(modules + sizeof(modules)), program_end, stack_bottom);
}

/* A file !Panos on the disc can change where programs are looked for */
static void set_path(void)
{
	static const char name[] = "CLI$Path";
	static const char path[] = "@,pc:";
	(void)GlobalString_SetGlobalString(name, sizeof(name) - 1, path, sizeof(path) - 1);
	(void)Program_SetKnownCommandsPath(path, sizeof(path) - 1);
}

/* Called by crt0.s, as the C library's own is in other programs. program_end is where Panos and its data end. */
void copro_main(const mos_api *api, char *program_end)
{
	mos = api;
	mos->on_exception(handle_exception);
	Error_Initialise();
	start_store(ADDRESS_OF(program_end));
	IO_Initialise();
	(void)start_filing();
	Error_LoadTexts();	/* From $.!PError */
	GlobalString_Initialise(GLOBAL_STRINGS_SIZE);
	programs_start();
	Random_Initialise();
	Program_Initialise();
	(void)Loader_PushEnvironment();
	pc_device_start();
	(void)StoreDevice_Start();
	Ports_Start();
	start_clock();
	Device_ResetConsole();
	put("Panos 1.40 in C, on the Universal CoPro " CPU_NAME "\n");
	put("Type .help for its own commands, pc:dir pc: for more, and .quit to leave\n\n");
	set_path();
	Command_Initialise();
	(void)Command_Main();
	mos->exit();
	for (;;)
	{
	}
}
