/*
 * api.c - tests the ROM's calls against docs/SPEC-MOS-API.md and docs/SPEC-PROGRAM-INTERFACE.md
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * It is loaded high, at &100000 or as the Makefile says, so that it survives other things being loaded at &8000. The files
 * FOREIGN, WRONGCPU and TOONEW are made by run_tests.py.
 */

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mosapi.h"
#include "machine.h"

/* PiTubeDirect's supervisor is not our ROM */
#if defined(__ARM_EABI__) && !defined(__thumb__)
#define ON_PITUBEDIRECT
#endif

#ifdef __thumb__
#define NOT_LOADED_HERE 0x20040000
#elif defined(__ns32k__)
#define NOT_LOADED_HERE 0x80000
#else
#define NOT_LOADED_HERE 0x100000
#endif
#ifndef MEMORY_START
#define MEMORY_START 0x8000
#endif
#define BLOCK_LENGTH 40000	/* Not a multiple of 256 */

extern const mos_api *mos;

static int bad;

#ifndef ON_PITUBEDIRECT
static jmp_buf before_exception;
static mos_error exception_seen;
#endif

/* Machine code: a function that returns 42, and an instruction that no CPU of the kind has */
#ifdef __m68k__
static const unsigned short returns_42[] = {0x702A, 0x4E75};	/* MOVEQ #42, D0: RTS */
static const unsigned short undefined[] = {0x4AFC, 0x4E75};	/* ILLEGAL: RTS */
#elif defined(__x86_64__)
static const unsigned char returns_42[] = {0xB8, 0x2A, 0, 0, 0, 0xC3};	/* mov eax, 42: ret */
static const unsigned char undefined[] = {0x0F, 0x0B, 0xC3};	/* ud2: ret */
#elif defined(__thumb__)
static const unsigned short returns_42[] = {0x202A, 0x4770};	/* MOVS R0, #42: BX R14 */
static const unsigned short undefined[] = {0xDE00, 0x4770};	/* UDF: BX R14 */
#elif defined(__ns32k__)
static const unsigned char returns_42[] = {0x17, 0xA0, 0, 0, 0, 0x2A, 0x12, 0};	/* MOVD 42, R0: RET 0 */
static const unsigned char undefined[] = {0x06, 0x12, 0};	/* Format 19: RET 0 */
#elif defined(ON_PITUBEDIRECT)
static const unsigned int returns_42[] = {0xE3A0002A, 0xE12FFF1E};	/* MOV R0, #42: BX R14 */
#else
static const unsigned int returns_42[] = {0xE3A0002A, 0xE1B0F00E};	/* MOV R0, #42: MOVS PC, R14 */
static const unsigned int undefined[] = {0xEE000000, 0xE1B0F00E};	/* CDP, for a coprocessor */
#endif

static void check(const char *what, int got, int wanted)
{
	if (got != wanted)
	{
		printf("%s: got %d not %d\n", what, got, wanted);
		bad++;
	}
}

/* For a call that should work: -1 */
static int number(const mos_error *error)
{
	return error == NULL ? -1 : error->number;
}

static void check_table(void)
{
	check("version", mos->version, 3);
	check("size", mos->size, sizeof(mos_api));
	check("memory_start", mos->memory_start, MEMORY_START);
	check("machine", mos->machine, THIS_MACHINE);
	check("abi", mos->abi, THIS_ABI);
	check("loaded high", (unsigned int)check_table >= NOT_LOADED_HERE, 1);
	check("command line", strncmp(mos->command_line, "API HERE\r", 9), 0);
}

/* Runs a copy of some machine code. Each goes to the same place, so that a cache would matter. */
static int run_code(const void *code, unsigned int length)
{
	static int copy[4];
	memcpy(copy, code, length);
	mos->new_code(copy, length);
	#ifdef __thumb__
	return ((int (*)(void))((unsigned int)copy | 1))();
#else
	return ((int (*)(void))copy)();
#endif
}

#ifndef ON_PITUBEDIRECT		/* PiTubeDirect's supervisor stops until BREAK is pressed */
static void see_exception(const mos_error *error)
{
	exception_seen = *error;
	longjmp(before_exception, 1);
}

static void check_exceptions(void)
{
#ifndef __arm__
	volatile int zero = 0;
#endif
	check("new code", run_code(returns_42, sizeof(returns_42)), 42);
	mos->on_exception(see_exception);
	if (setjmp(before_exception) == 0)
	{
		run_code(undefined, sizeof(undefined));
		check("undefined instruction", 0, 1);
	}
	check("its number", exception_seen.number, 255);
	check("its message", strstr(exception_seen.message, "nstruction near &") != NULL, 1);
#ifndef __arm__
	mos->on_exception(see_exception);
	if (setjmp(before_exception) == 0)
	{
		check("division by 0", 7 / zero, 1);	/* GCC does not divide for 1 / zero */
	}
	check("division's number", exception_seen.number, DIVISION_BY_ZERO);
#endif
#ifdef __m68k__
	/* Before the 68020 a number cannot be read at an odd address, and on no CPU can an instruction */
	mos->on_exception(see_exception);
	if (setjmp(before_exception) == 0)
	{
		const volatile unsigned char *bytes = (const volatile unsigned char *)0x9001 + zero;
		int value = *(const volatile int *)bytes;
		check("no odd addresses", mos->cpu >= 68020, 1);
		check("odd address", value, bytes[0] << 24 | bytes[1] << 16 | bytes[2] << 8 | bytes[3]);
	}
	else
	{
		check("odd addresses", mos->cpu < 68020, 1);
		check("odd address's message", strncmp(exception_seen.message, "Address error near &0", 21), 0);
	}
	exception_seen.message[0] = '\0';
	mos->on_exception(see_exception);
	if (setjmp(before_exception) == 0)
	{
		((void (*)(void))(0x9001 + zero))();
	}
	check("odd code's message", strncmp(exception_seen.message, "Address error near &0", 21), 0);
#endif
	check("code after exceptions", run_code(returns_42, sizeof(returns_42)), 42);
	mos->on_exception(NULL);
}
#endif

static void check_osbyte(void)
{
	int x = 1;
	int y = 77;
	int carry = 88;
	check("osbyte 0", number(mos->osbyte(0, &x, &y, &carry)), -1);
	check("y kept", y, 77);
	check("carry kept", carry, 88);
	check("osbyte 130", number(mos->osbyte(130, &x, &y, &carry)), -1);
	check("130's x", x, 0);
	check("130's y", y, 0);
}

static void check_osword(void)
{
	unsigned char block[5] = {1, 2, 3, 4, 5};
	check("osword 0", number(mos->osword(0, block, 5, 5)), 254);
	check("osword 1", number(mos->osword(1, block, 0, 5)), -1);
	check("clock's top byte", block[4], 0);
}

/* The event for a full buffer brings the character that did not fit. If the ROM lost its place among
   an event's bytes it would take that character, &C0, for an Escape. */
static void check_events(void)
{
	unsigned char block[5];
	int x = 1;
	int y = 0;
	int carry;
	int n;
	check("events on", number(mos->osbyte(14, &x, &y, &carry)), -1);
	for (n = 0; n < 200; n++)
	{
		x = 0;
		y = 0xC0;
		check("fill the buffer", number(mos->osbyte(138, &x, &y, &carry)), -1);
		check("clock", number(mos->osword(1, block, 0, 5)), -1);
	}
	check("no Escape", *mos->escape_flag, 0);
	x = 1;
	check("events off", number(mos->osbyte(13, &x, &y, &carry)), -1);
	x = 0;
	check("empty the buffer", number(mos->osbyte(21, &x, &y, &carry)), -1);
}

static void check_files(void)
{
	char data[10] = "abcdefghi";
	mos_file file = {0x1234, 0x5678, 0, 0};
	mos_gbpb block;
	unsigned int value = 0;
	int handle = 0;
	int byte;
	int eof;
	int a = 0;
	int x;
	int y;
	int carry;
	file.start = (unsigned int)data;
	file.end = (unsigned int)data + 5;
	check("save", number(mos->osfile(&a, "APIFILE", &file)), -1);
	a = 5;
	check("details", number(mos->osfile(&a, "APIFILE", &file)), -1);
	check("a file", a, 1);
	check("load", file.load, 0x1234);
	check("exec", file.exec, 0x5678);
	check("length", file.start, 5);
	a = 5;
	check("no details", number(mos->osfile(&a, "NOSUCH", &file)), -1);
	check("no file", a, 0);
	a = 255;
	check("load missing", number(mos->osfile(&a, "NOSUCH", &file)), 214);
	check("open missing", number(mos->osfind(0x40, "NOSUCH", &handle)), -1);
	check("its handle", handle, 0);
	check("open", number(mos->osfind(0x40, "APIFILE", &handle)), -1);
	memset(data, 0, sizeof(data));
	block.handle = handle;
	block.address = (unsigned int)data;
	block.count = 9;
	block.pointer = 0;
	a = 3;
	check("osgbpb", number(mos->osgbpb(a, &block, &eof)), -1);
	check("its data", memcmp(data, "abcde", 6), 0);
	check("not read", block.count, 4);
	check("address", block.address - (unsigned int)data, 5);
	check("pointer", block.pointer, 5);
	check("osgbpb's eof", eof, 1);
	check("osbget at the end", number(mos->osbget(handle, &byte, &eof)), -1);
	check("osbget's eof", eof, 1);
	check("osbget past the end", number(mos->osbget(handle, &byte, &eof)), 223);
	check("osbput to input", number(mos->osbput(handle, 'x')), 193);
	check("close", number(mos->osfind(0, NULL, &handle)), -1);
	check("osbget when closed", number(mos->osbget(handle, &byte, &eof)), 222);
	check("open to change", number(mos->osfind(0xC0, "APIFILE", &handle)), -1);
	x = 'z';
	y = handle;
	check("fast osbput", number(mos->osbyte(157, &x, &y, &carry)), -1);
	check("osbput", number(mos->osbput(handle, 'y')), -1);
	a = 0;
	check("osargs 0", number(mos->osargs(&a, handle, &value)), -1);
	check("position", value, 2);
	value = 0;
	a = 1;
	check("osargs 1", number(mos->osargs(&a, handle, &value)), -1);
	check("osbget", number(mos->osbget(handle, &byte, &eof)), -1);
	check("its byte", byte, 'z');
	check("its eof", eof, 0);
	a = 2;
	check("osargs 2", number(mos->osargs(&a, handle, &value)), -1);
	check("length of open file", value, 5);
	check("close again", number(mos->osfind(0, NULL, &handle)), -1);
	a = 6;
	check("delete", number(mos->osfile(&a, "APIFILE", &file)), -1);
	check("a file deleted", a, 1);
}

static unsigned char pattern(unsigned int n)
{
	return n ^ (n >> 8) * 7;
}

static int is_pattern(const unsigned char *block)
{
	unsigned int n;
	for (n = 0; n < BLOCK_LENGTH; n++)
	{
		if (block[n] != pattern(n))
		{
			return 0;
		}
	}
	return 1;
}

/* A block large enough to be sent in every way that the filing system has */
static void check_blocks(void)
{
	unsigned char *block = malloc(BLOCK_LENGTH);
	mos_file file;
	mos_gbpb part;
	int handle = 0;
	int eof;
	int a = 0;
	unsigned int n;
	for (n = 0; n < BLOCK_LENGTH; n++)
	{
		block[n] = pattern(n);
	}
	file.load = 0;
	file.exec = 0;
	file.start = (unsigned int)block;
	file.end = (unsigned int)block + BLOCK_LENGTH;
	check("save a block", number(mos->osfile(&a, "BLOCK", &file)), -1);
	memset(block, 0, BLOCK_LENGTH);
	file.load = (unsigned int)block;
	file.exec = 0;	/* To this address, not the file's own */
	a = 255;
	check("load a block", number(mos->osfile(&a, "BLOCK", &file)), -1);
	check("loaded", is_pattern(block), 1);
	check("open for output", number(mos->osfind(0x80, "BLOCK2", &handle)), -1);
	part.handle = handle;
	part.address = (unsigned int)block;
	part.count = BLOCK_LENGTH;
	part.pointer = 0;
	check("write a block", number(mos->osgbpb(2, &part, &eof)), -1);
	check("close output", number(mos->osfind(0, NULL, &handle)), -1);
	memset(block, 0, BLOCK_LENGTH);
	check("open for input", number(mos->osfind(0x40, "BLOCK2", &handle)), -1);
	part.handle = handle;
	part.address = (unsigned int)block;
	part.count = BLOCK_LENGTH;
	part.pointer = 0;
	check("read a block", number(mos->osgbpb(4, &part, &eof)), -1);
	check("read", is_pattern(block), 1);
	check("close input", number(mos->osfind(0, NULL, &handle)), -1);
	free(block);
}

/* The files that check_blocks() made are in the directory, and every name is right */
static void check_names(void)
{
	unsigned char names[4 * 11];
	mos_gbpb block;
	int found = 0;
	int wrong = 0;
	int eof = 0;
	block.pointer = 0;
	while (!eof)
	{
		const unsigned char *name = names;
		unsigned int count;
		block.handle = 0;
		block.address = (unsigned int)names;
		block.count = 4;
		if (mos->osgbpb(8, &block, &eof) != NULL)
		{
			wrong++;
			break;
		}
		for (count = 4 - block.count; count != 0; count--)
		{
			int length = name[0];
			int n;
			if (length == 0 || length > 10)
			{
				wrong++;
				break;
			}
			for (n = 1; n <= length; n++)
			{
				wrong += name[n] < ' ' || name[n] > '~';
			}
			found += length >= 5 && memcmp(name + 1, "BLOCK", 5) == 0 && (length == 5 || name[6] == ' ' || name[6] == '2');
			name += length + 1;
		}
	}
	check("names that are wrong", wrong, 0);
	check("names found", found, 2);
}

/* None of these is a program that this ROM can enter. */
static void check_foreign(void)
{
	int y = 0;
	int carry;
	int x = 255;
	check("no such command", number(mos->oscli("NOSUCH")), 254);
#ifndef ON_PITUBEDIRECT		/* PiTubeDirect's enters whatever it is given */
	check("other processor", number(mos->oscli("FOREIGN")), 254);
	check("wrong cpu", number(mos->oscli("WRONGCPU")), 254);
	check("too new", number(mos->oscli("TOONEW")), 254);
#endif
	check("which rom", number(mos->osbyte(187, &x, &y, &carry)), -1);	/* The ROM that holds BASIC */
	check("osbyte 142", number(mos->osbyte(142, &x, &y, &carry)), THIS_ABI == ABI_STANDARD && THIS_MACHINE == MACHINE_ARM ? 249 : 254);
}

int main(int argc, char *argv[])
{
	check("argc", argc, 2);
	check_table();
#ifdef ON_PITUBEDIRECT
	check("new code", run_code(returns_42, sizeof(returns_42)), 42);
#else
	check_exceptions();
#endif
	check_osbyte();
	check_osword();
	check_events();
	check_files();
	check_blocks();
	check_names();
	check_foreign();
	printf("BAD %d\n", bad);
	return bad != 0;
}
