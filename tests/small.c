/*
 * small.c - starts Brandy as if the co-processor had only 512 KB
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * The CoPro ROM keeps the limit in RAM, where a program finds it, and works it out again when a program ends. So
 * this one does not end, but has the ROM load Brandy over it. This does not work on PiTubeDirect, where each program finds the limit for itself.
 */

#include <stdio.h>
#include "crt.h"

#define SIZE 0x80000

int main(void)
{
	((mos_api *)mos)->memory_limit = mos->memory_start / SIZE * SIZE + SIZE;
	mos->oscli("BRANDY\r");
	puts("Not started");
	return 1;
}
