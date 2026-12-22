/*
 * api.c - tests the ROM's calls against docs/SPEC-MOS-API.md and docs/SPEC-PROGRAM-INTERFACE.md
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * It is loaded at &100000, so that it survives other things being loaded at &8000. The files
 * FOREIGN, WRONGCPU and TOONEW are made by run_tests.py.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mosapi.h"
#include "machine.h"

#define NOT_LOADED_HERE 0x100000

extern const mos_api *mos;

static int bad;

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
	check("version", mos->version, 2);
	check("size", mos->size, sizeof(mos_api));
	check("memory_start", mos->memory_start, 0x8000);
	check("machine", mos->machine, THIS_MACHINE);
	check("abi", mos->abi, THIS_ABI);
	check("loaded high", (unsigned int)check_table >= NOT_LOADED_HERE, 1);
	check("command line", strncmp(mos->command_line, "API HERE\r", 9), 0);
}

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

/* None of these is a program that this ROM can enter. */
static void check_foreign(void)
{
	int y = 0;
	int carry;
	int x = 255;
	check("no such command", number(mos->oscli("NOSUCH")), 254);
	check("other processor", number(mos->oscli("FOREIGN")), 254);
	check("wrong cpu", number(mos->oscli("WRONGCPU")), 254);
	check("too new", number(mos->oscli("TOONEW")), 254);
	check("which rom", number(mos->osbyte(187, &x, &y, &carry)), -1);	/* The ROM that holds BASIC */
	check("osbyte 142", number(mos->osbyte(142, &x, &y, &carry)), 254);
}

int main(int argc, char *argv[])
{
	check("argc", argc, 2);
	check_table();
	check_osbyte();
	check_osword();
	check_events();
	check_files();
	check_foreign();
	printf("BAD %d\n", bad);
	return bad != 0;
}
