/*
 * signal.h - what to do when the program is interrupted, or fails
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_SIGNAL_H
#define COPRO_SIGNAL_H

typedef int sig_atomic_t;
typedef void (*copro_signal_handler)(int number);

#define SIG_DFL ((copro_signal_handler)0)	/* Stop the program */
#define SIG_IGN ((copro_signal_handler)1)
#define SIG_ERR ((copro_signal_handler)-1)

#define SIGINT 2	/* Escape, pressed while the program reads stdin */
#define SIGILL 4	/* An instruction the CPU does not have */
#define SIGABRT 6	/* abort() */
#define SIGFPE 8	/* Division by 0, on a CPU that stops for it */
#define SIGSEGV 11	/* The CPU's other exceptions, such as a bad address */
#define SIGTERM 15	/* Only from raise() */

copro_signal_handler signal(int number, copro_signal_handler handler);
int raise(int number);

#endif
