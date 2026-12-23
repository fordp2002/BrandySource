/*
 * setjmp.h - jumps between functions
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_SETJMP_H
#define COPRO_SETJMP_H

#ifdef __HAVE_68881__
/* As for the 68000 below, and FP2 to FP7 */
typedef int jmp_buf[31];
#elif defined(__m68k__)
/* D2 to D7, A2 to A7 and the return address */
typedef int jmp_buf[13];
#elif defined(__x86_64__)
/* RBX, RBP, R12 to R15, RSP and the return address */
typedef long long jmp_buf[8];
#elif defined(__ns32k__)
/* R3 to R7, FP, the stack pointer, the return address and F4 to F7 */
typedef int jmp_buf[12];
#elif defined(__ARM_EABI__)
/* R4 to R11, the stack pointer, the return address and D8 to D15 */
typedef int jmp_buf[26];
#else
/* The ARM's v1 to v6, sl, fp, sp and the return address */
typedef int jmp_buf[10];
#endif
typedef jmp_buf sigjmp_buf;

int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int value) __attribute__((noreturn));
#define sigsetjmp(env, save) setjmp(env)
#define siglongjmp(env, value) longjmp((env), (value))

#endif
