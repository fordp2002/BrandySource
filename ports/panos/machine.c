/*
 * machine.c - what Panos needs of a machine, from the CoPro ROM's calls
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * panos/machine.h in Panos's source describes the procedures whose names begin with Machine_, and hardware/hardware.h
 * those that begin with hardware_.
 */

#include <stddef.h>
#include "port.h"
#include "disc/filing_open.h"
#include "io/io_keyboard.h"
#include "system/programs.h"

#define ACKNOWLEDGE_ESCAPE 126	/* OSBYTE */
#define READ_KEY 129
#define READ_CLOCK 1	/* OSWORD */
#define WRITE_CLOCK 2
#define READ_DATE 14
#define DATE_IN_BCD 1	/* What to ask OSWORD 14 for */
#define CLOCK_BYTES 5
#define ESCAPE_ERROR 17

/* The clock counts hundredths of a second from 1900, so when it has been set its highest byte is at least this. That
   is in 1980. */
#define LEAST_CLOCK_HIGH 0x3A

/* The 32016's numbers for its exceptions, which Panos has the messages for */
#define TRAP_DIVIDE 6
#define TRAP_UNDEFINED 10

/* Bits that say what is known about the place where that happened */
#define KNOWN_PC 1
#define KNOWN_MODULE 16

/* The program loads anywhere, and an address is what it says */
uint8_t *Machine_Base;

/* Panos's own keyboard, which is not used, would call these */
bool (*io_event)(uint32_t event, uint32_t x, uint32_t y);
void (*io_waiting)(void);

/* ---- Errors ---- */

static mos_error last_error;

result_t keep_error(const mos_error *error)
{
	last_error = *error;
	if (error->number == ESCAPE_ERROR)
	{
		look_for_escape();
	}
	return error->number != 0 ? -(result_t)error->number : -FILING_DISC_ERROR;
}

uint32_t Machine_LastError(char *text, uint32_t size)
{
	uint32_t length = 0;
	while (length < size && last_error.message[length] != '\0')
	{
		text[length] = last_error.message[length];
		length++;
	}
	return length;
}

/* Panos's own text for an error of a filing system, which the Makefile gives this name */
const char *panos_filing_error_text(uint32_t number);

/* The host's own message is better, if this is the error that it is about */
const char *filing_error_text(uint32_t number)
{
	return last_error.number == number && last_error.message[0] != '\0' ? last_error.message : panos_filing_error_text(number);
}

/* The ROM's message ends with the address, in 8 hexadecimal digits */
static address_t exception_address(const char *message)
{
	uint32_t length = String_LengthS(message);
	address_t address = 0;
	uint32_t n;
	for (n = length < 8 ? length : length - 8; n < length; n++)
	{
		uint8_t c = message[n];
		address = address << 4 | (c <= '9' ? c - '0' : c - 'A' + 10);
	}
	return address;
}

/* If a command was running, it ends with the error, unless it has a handler that ends it in some other way. It cannot
   go on from the same place. If this returns, the ROM shows the error and stops Panos. */
void handle_exception(const mos_error *error)
{
	struct environment place = {0};
	uint32_t trap = error->number == DIVISION_BY_ZERO ? TRAP_DIVIDE : TRAP_UNDEFINED;
	mos->on_exception(handle_exception);	/* The next one too */
	tell_program(error);
	if (!programs_running())
	{
		return;
	}
	if (error->number != DIVISION_BY_ZERO && error->number != CPU_EXCEPTION)
	{
		/* One of the host's, that came late */
		program_runner->end(PANOS_ERROR(FACILITY_BBC, -keep_error(error)));
	}
	place.valid = KNOWN_PC | KNOWN_MODULE;
	place.pc = address_in_program(exception_address(error->message));
	place.module = PROGRAMS_MODULE;
	Handler_Signalled(PANOS_ERROR(0, trap), &place);
	program_runner->end(PANOS_ERROR(0, trap));
}

/* A place in a text that is not in it. Acorn's Modula-2 checked for these. */
void System_RangeError(uint32_t kind)
{
	static const char message[] = "Range error";
	(void)kind;
	Debug_Panic(message, sizeof(message) - 1);
}

void Machine_Stop(void)
{
	mos->exit();
}

/* ---- The host's calls ---- */

/* A program that wants to know about Escape is told, and then the BBC can forget it. If not, it waits until
   Panos next reads a key. */
void look_for_escape(void)
{
	if (*mos->escape_flag != 0 && io_event != NULL && io_event(EVENT_ESCAPE, 0, 0))
	{
		int x = 0;
		int y = 0;
		int carry = 0;
		(void)mos->osbyte(ACKNOWLEDGE_ESCAPE, &x, &y, &carry);
	}
}

void Machine_WriteChar(uint8_t c)
{
	mos->oswrch(c);
	look_for_escape();
}

result_t Machine_OSByte(uint32_t a, uint32_t *x, uint32_t *y, uint32_t *carry)
{
	int x_register = *x & 0xFF;
	int y_register = *y & 0xFF;
	int carry_flag = 0;
	const mos_error *error;
	look_for_escape();
	if (a == READ_KEY && io_waiting != NULL)
	{
		io_waiting();
	}
	error = mos->osbyte(a, &x_register, &y_register, &carry_flag);
	if (error != NULL)
	{
		return PANOS_ERROR(FACILITY_BBC, -keep_error(error));
	}
	look_for_escape();
	*x = x_register & 0xFF;
	*y = y_register & 0xFF;
	*carry = carry_flag;
	return 0;
}

/* How many bytes each call sends and gets: those of brandy/kernel.c */
result_t Machine_OSWord(uint32_t a, uint8_t *block)
{
	static const uint8_t to_send[] =
	{
		0, 0, 5, 0, 5, 4, 5, 8, 14, 4, 1, 1, 5, 0, 8, 25, 16, 13, 0, 8, 128
	};
	static const uint8_t to_receive[] =
	{
		0, 5, 0, 5, 0, 5, 0, 0, 0, 5, 9, 5, 0, 8, 25, 1, 13, 13, 128, 8, 128
	};
	int send = 16;
	int receive = 16;
	const mos_error *error;
	if (a < sizeof(to_send))
	{
		send = to_send[a];
		receive = to_receive[a];
	}
	else if (a >= 128)
	{
		send = block[0];
		receive = block[1];
	}
	error = mos->osword(a, block, send, receive);
	return error != NULL ? PANOS_ERROR(FACILITY_BBC, -keep_error(error)) : 0;
}

/* Panos calls this for an address that no 32016 has. On a Pico 2 that can be one of our own. Any other is in the BBC's
   memory, which is on the other side of the Tube, so Panos says that it is not there. */
uint8_t *Machine_IOMemory(address_t address, uint32_t length)
{
	bool is_own = address >= mos->memory_start && address < mos->memory_limit && length <= mos->memory_limit - address;
	return is_own ? AT(address) : NULL;
}

address_t Machine_StackPointer(void)
{
	return stack_bottom;
}

/* ---- The clock ---- */

void Machine_ReadClock(struct time_stamp *stamp)
{
	uint8_t block[CLOCK_BYTES] = {0};
	(void)mos->osword(READ_CLOCK, block, 0, CLOCK_BYTES);
	stamp->low = block[0] | (uint32_t)block[1] << 8 | (uint32_t)block[2] << 16 | (uint32_t)block[3] << 24;
	stamp->high = block[4];
}

void Machine_SetClock(const struct time_stamp *stamp)
{
	uint8_t block[CLOCK_BYTES];
	int n;
	for (n = 0; n < 4; n++)
	{
		block[n] = stamp->low >> (8 * n);
	}
	block[4] = stamp->high;
	(void)mos->osword(WRITE_CLOCK, block, CLOCK_BYTES, 0);
}

static uint32_t from_bcd(uint8_t value)
{
	return (value >> 4) * 10 + (value & 0x0F);
}

/* A Model B has no such clock, and leaves the block as it was. Panos refuses a date that makes no sense. */
void start_clock(void)
{
	uint8_t block[24] = {DATE_IN_BCD};
	struct time_stamp stamp;
	uint32_t year;
	Machine_ReadClock(&stamp);
	if (stamp.high >= LEAST_CLOCK_HIGH || mos->osword(READ_DATE, block, 8, sizeof(block)) != NULL)
	{
		return;
	}
	/* Year, month, day, day of the week, hour, minute and second. Panos counts years from 1900. */
	year = from_bcd(block[0]);
	if (TimeAndDate_BinaryTimeOfParts(&stamp, year + (year < 80 ? 100 : 0), from_bcd(block[1]), from_bcd(block[2]),
		from_bcd(block[4]), from_bcd(block[5]), from_bcd(block[6]), 0) >= 0)
	{
		Machine_SetClock(&stamp);
	}
}

/* ---- Files that are open ---- */

result_t Machine_ReadFile(uint32_t file, uint32_t offset, uint32_t length, void *to, uint32_t *done)
{
	return filing_open_read(file, offset, length, to, done);
}

result_t Machine_WriteFile(uint32_t file, uint32_t offset, uint32_t length, const void *from)
{
	return filing_open_write(file, offset, length, from);
}

result_t Machine_FileLength(uint32_t file, uint32_t *length)
{
	return filing_open_length(file, length);
}

/* Everything that is written goes to the disc at once */
result_t Machine_FlushFile(uint32_t file)
{
	(void)file;
	return 0;
}

result_t Machine_CloseFile(uint32_t file)
{
	return filing_open_close(file);
}

/* ---- What is left of the hardware ---- */

/* Nothing that Panos keeps is changed by an interrupt */
void hardware_hold_interrupts(void)
{
}

void hardware_allow_interrupts(void)
{
}

/* An error is reported without the address, as only the CPU's own code could find it */
bool hardware_find_caller(struct environment *place, const void *frame, uint32_t count)
{
	(void)place;
	(void)frame;
	(void)count;
	return false;
}

_Noreturn void hardware_stop(void)
{
	mos->exit();
	for (;;)
	{
	}
}

/* For the command "crash". Some CPUs give an answer. */
void hardware_fail(void)
{
	static volatile int number = 100;
	static volatile int zero;
	number = number / zero;	/* GCC would not divide a 1 */
}
