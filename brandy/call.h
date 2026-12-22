/*
 * call.h - CALL and USR to machine code
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef TUBE_CALL_H
#define TUBE_CALL_H

#include "common.h"
#include "basicdefs.h"

void tube_call(int32 address);
void tube_call_code(int32 address, const lvalue variables[], int count);
int32 tube_usr(int32 address);

#endif
