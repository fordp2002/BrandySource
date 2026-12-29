/*
 * addresses.h - lets Panos take addresses of 32 bits from programs
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * A 32016 has addresses of 24 bits, so Panos ignores the highest byte of those that programs give it. The memory of the
 * Pico 2 begins at &20000000. panos.mk includes this at the start of the files that have the limit.
 */

#include "cpu/cpu.h"

/* This is the name of a constant there */
#define CPU_ADDRESS_BITS 0xFFFFFFFF
