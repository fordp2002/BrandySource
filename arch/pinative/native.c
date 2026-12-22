/*
 * native.c - the calls in mosapi.h, made with those of PiTubeDirect's Native ARM co-processor
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * On the other co-processors a ROM has these calls. PiTubeDirect's supervisor has Acorn's SWIs instead, so
 * each program brings this with it. The supervisor gives every error to an error handler, whichever way the
 * SWI is called. The handler goes back to the call under way, which returns the error, as the ROM's do.
 */

#include <setjmp.h>
#include <string.h>
#include "mosapi.h"

#define LOAD_ADDRESS 0x8000
#define COMMAND_LENGTH 255
#define LARGEST_BLOCK 255	/* Of OSWORD */
#define BAD_COMMAND 254
#define READ_HIGH_ORDER 130	/* OSBYTE: the top half of this machine's addresses, 0 as in our ROMs */

/* SWIs */
#define OS_ReadC 0x04
#define OS_CLI 0x05
#define OS_Byte 0x06
#define OS_Word 0x07
#define OS_File 0x08
#define OS_Args 0x09
#define OS_BGet 0x0A
#define OS_BPut 0x0B
#define OS_GBPB 0x0C
#define OS_Find 0x0D
#define OS_ReadLine 0x0E
#define OS_ChangeEnvironment 0x40
#define OS_SynchroniseCodeAreas 0x6E

/* Handlers, for OS_ChangeEnvironment */
#define ERROR_HANDLER 6
#define ESCAPE_HANDLER 9

/* The parts of the CPU's identity register that say which it is */
#define CPU_PART(identity) ((identity) >> 4 & 0xFFF)
#define ARM1176 0xB76		/* The first Pi and the Zero */
#define CORTEX_A7 0xC07		/* The first Pi 2 */

/* As OS_ChangeEnvironment has it, in R1 to R3 */
typedef struct
{
	unsigned int address;
	unsigned int r12;
	unsigned int buffer;
} handler;

/* Kept at the end of memory. If one program starts another, the first is lost, so the second must not put
   back the first's handlers when it ends, but those from before it. It finds them here. */
typedef struct
{
	unsigned int magic;
	handler error;
	handler escape;
} saved_handlers;

/* What the supervisor writes before it calls the error handler */
typedef struct
{
	void *address;
	unsigned int number;
	char message[252];
} error_buffer;

/* In calls.s */
int native_call(int number, unsigned int registers[6]);
void native_write(int c);
void native_exit(void) __attribute__((noreturn));
void error_handler(void);
void escape_handler(void);

volatile unsigned char escape_flag;

static char command[COMMAND_LENGTH + 1];
static error_buffer supervisor_error;
static mos_error last_error;
static saved_handlers *saved;
static void (*exception_handler)(const mos_error *error);	/* The program's */

/* An error comes as an interrupt. If no call is under way it is kept for the next. */
static jmp_buf call_context;
static volatile unsigned char call_active;
static volatile unsigned char error_pending;

static const mos_error *take_error(void)
{
	call_active = 0;
	error_pending = 0;
	return &last_error;
}

/* Every call is between these two */
#define BEGIN_CALL() if (error_pending || setjmp(call_context) != 0) { return take_error(); } call_active = 1
#define END_CALL() call_active = 0; return NULL

static void set_handler(int number, const handler *new, handler *old)
{
	unsigned int r[6] = {number, new->address, new->r12, new->buffer, 0, 0};
	native_call(OS_ChangeEnvironment, r);
	if (old != NULL)
	{
		old->address = r[1];
		old->r12 = r[2];
		old->buffer = r[3];
	}
}

static void api_exit(void)
{
	call_active = 0;
	set_handler(ESCAPE_HANDLER, &saved->escape, NULL);
	set_handler(ERROR_HANDLER, &saved->error, NULL);
	saved->magic = 0;
	native_exit();
}

static void print(const char *s)
{
	while (*s != '\0')
	{
		native_write(*s++);
	}
}

/* Called by error_handler. The supervisor cannot go back to where the program was if it was not in a call.
   Then the BBC is late with an error from the program's output, for instance if the disc of a *SPOOL file is
   full, and it is treated as an exception. */
void native_error(void)
{
	void (*handler)(const mos_error *error) = exception_handler;
	last_error.number = supervisor_error.number;
	memcpy(last_error.message, supervisor_error.message, sizeof(supervisor_error.message));
	last_error.message[sizeof(supervisor_error.message) - 1] = '\0';
	if (call_active)
	{
		longjmp(call_context, 1);
	}
	exception_handler = NULL;
	if (handler != NULL)
	{
		handler(&last_error);
	}
	print("\n\r");
	print(last_error.message);
	print("\n\r");
	api_exit();
}

/* If the BBC is slow, this waits for it, and an error from an earlier character can come then */
static void api_oswrch(int c)
{
	if (setjmp(call_context) != 0)
	{
		call_active = 0;
		error_pending = 1;
		return;
	}
	call_active = 1;
	native_write(c);
	call_active = 0;
}

static const mos_error *api_osrdch(int *c, int *escape)
{
	unsigned int r[6] = {0};
	BEGIN_CALL();
	*escape = native_call(OS_ReadC, r);
	*c = r[0] & 0xFF;
	END_CALL();
}

/* If the command is another program over this one, it does not come back */
static const mos_error *api_oscli(const char *line)
{
	unsigned int r[6] = {(unsigned int)line};
	BEGIN_CALL();
	native_call(OS_CLI, r);
	END_CALL();
}

static const mos_error *api_osbyte(int a, int *x, int *y, int *carry)
{
	unsigned int r[6] = {a, *x, *y};
	int c;
	if (a == READ_HIGH_ORDER)
	{
		*x = 0;
		*y = 0;
		*carry = 0;
		return NULL;
	}
	BEGIN_CALL();
	c = native_call(OS_Byte, r);
	*x = r[1] & 0xFF;
	if (a >= 128)
	{
		*y = r[2] & 0xFF;
		*carry = c;
	}
	END_CALL();
}

/* The supervisor chooses the lengths, by the number of the call. They may not be those given here. */
static const mos_error *api_osword(int a, void *block, int send_length, int receive_length)
{
	unsigned int copy[LARGEST_BLOCK / 4 + 1];
	unsigned int r[6] = {a, (unsigned int)copy};
	if (a == 0)
	{
		static const mos_error error = {BAD_COMMAND, "Bad command"};
		return &error;
	}
	BEGIN_CALL();
	memset(copy, 0, sizeof(copy));
	memcpy(copy, block, send_length);
	native_call(OS_Word, r);
	memcpy(block, copy, receive_length);
	END_CALL();
}

static const mos_error *api_read_line(char *buffer, int max_length, int min_char, int max_char, int *length, int *escape)
{
	unsigned int r[6] = {(unsigned int)buffer, max_length, min_char, max_char};
	int n = 0;
	BEGIN_CALL();
	*escape = native_call(OS_ReadLine, r);
	/* The length in R1 counts the CR, which it does not on RISC OS */
	while (!*escape && buffer[n] != '\r')
	{
		n++;
	}
	*length = n;
	END_CALL();
}

static const mos_error *api_osfile(int *a, const char *name, mos_file *block)
{
	unsigned int r[6] = {*a, (unsigned int)name, block->load, block->exec, block->start, block->end};
	BEGIN_CALL();
	native_call(OS_File, r);
	*a = r[0] & 0xFF;
	block->load = r[2];
	block->exec = r[3];
	block->start = r[4];
	block->end = r[5];
	END_CALL();
}

static const mos_error *api_osargs(int *a, int handle, unsigned int *value)
{
	unsigned int r[6] = {*a, handle, *value};
	BEGIN_CALL();
	native_call(OS_Args, r);
	*a = r[0] & 0xFF;
	*value = r[2];
	END_CALL();
}

static const mos_error *api_osbget(int handle, int *byte, int *eof)
{
	unsigned int r[6] = {0, handle};
	BEGIN_CALL();
	*eof = native_call(OS_BGet, r);
	*byte = r[0] & 0xFF;
	END_CALL();
}

static const mos_error *api_osbput(int handle, int byte)
{
	unsigned int r[6] = {byte, handle};
	BEGIN_CALL();
	native_call(OS_BPut, r);
	END_CALL();
}

static const mos_error *api_osgbpb(int a, mos_gbpb *block, int *eof)
{
	unsigned int r[6] = {a, block->handle, block->address, block->count, block->pointer};
	BEGIN_CALL();
	*eof = native_call(OS_GBPB, r);
	block->handle = r[1];
	block->address = r[2];
	block->count = r[3];
	block->pointer = r[4];
	END_CALL();
}

static const mos_error *api_osfind(int mode, const char *name, int *handle)
{
	unsigned int r[6] = {mode, mode == 0 ? (unsigned int)*handle : (unsigned int)name};
	BEGIN_CALL();
	native_call(OS_Find, r);
	if (mode != 0)
	{
		*handle = r[0] & 0xFF;
	}
	END_CALL();
}

static void api_new_code(void *address, unsigned int length)
{
	unsigned int r[6] = {1, (unsigned int)address, (unsigned int)address + length};
	native_call(OS_SynchroniseCodeAreas, r);
}

static void api_on_exception(void (*handler)(const mos_error *error))
{
	exception_handler = handler;
}

static mos_api api =
{
	MOS_API_VERSION,
	sizeof(mos_api),
	0,
	command,
	&escape_flag,
	api_exit,
	api_oswrch,
	api_osrdch,
	api_oscli,
	api_osbyte,
	api_osword,
	api_read_line,
	api_osfile,
	api_osargs,
	api_osbget,
	api_osbput,
	api_osgbpb,
	api_osfind,
	LOAD_ADDRESS,
	MACHINE_ARM,
	ABI_STANDARD,
	0,
	FEATURE_FPU | FEATURE_MMU | FEATURE_CACHE,
	api_new_code,
	api_on_exception
};

/* Called by crt0.s with the command, the memory it kept for the handlers and the CPU's identity register */
const mos_api *native_start(const char *line, saved_handlers *reserved, unsigned int identity)
{
	const handler for_errors = {(unsigned int)error_handler, 1, (unsigned int)&supervisor_error};
	const handler for_escape = {(unsigned int)escape_handler, 1, 1};
	handler old_error;
	handler old_escape;
	int n = 0;
	while (n < COMMAND_LENGTH && (unsigned char)line[n] >= ' ')
	{
		command[n] = line[n];
		n++;
	}
	command[n] = '\r';
	saved = reserved;
	set_handler(ESCAPE_HANDLER, &for_escape, &old_escape);
	set_handler(ERROR_HANDLER, &for_errors, &old_error);
	if (saved->magic != PROGRAM_MAGIC || old_error.address >= (unsigned int)reserved)
	{
		saved->magic = PROGRAM_MAGIC;
		saved->error = old_error;
		saved->escape = old_escape;
	}
	api.memory_limit = (unsigned int)reserved;
	api.cpu = CPU_PART(identity) == ARM1176 ? 6 : CPU_PART(identity) == CORTEX_A7 ? 7 : 8;
	return &api;
}

/* What GCC's division does about a divisor of 0. Brandy has its own __div0(), which gives BASIC's error. */
int __attribute__((weak)) __div0(void)
{
	return 0;
}

int __aeabi_idiv0(int result)
{
	return __div0();
}

long long __aeabi_ldiv0(long long result)
{
	return __div0();
}
