/*
 * time.h - the host's centisecond clock
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_TIME_H
#define COPRO_TIME_H

typedef long clock_t;
typedef long time_t;

#define CLOCKS_PER_SEC 100

clock_t clock(void);
time_t time(time_t *now);	/* Seconds since the host was started, as it has no calendar */

#endif
