/*
 * time.h - the host's centisecond clock
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_TIME_H
#define COPRO_TIME_H

#include <stddef.h>

typedef long clock_t;
typedef long time_t;

#define CLOCKS_PER_SEC 100

struct tm
{
	int tm_sec;
	int tm_min;
	int tm_hour;
	int tm_mday;	/* From 1 */
	int tm_mon;	/* From 0 */
	int tm_year;	/* From 1900 */
	int tm_wday;	/* From 0, for Sunday */
	int tm_yday;	/* From 0 */
	int tm_isdst;
};

clock_t clock(void);
time_t time(time_t *now);	/* From the host's clock. If it has none, seconds since the host was started. */
double difftime(time_t later, time_t earlier);
time_t mktime(struct tm *date);
struct tm *gmtime(const time_t *time);	/* The same as localtime() */
struct tm *localtime(const time_t *time);
char *asctime(const struct tm *date);
char *ctime(const time_t *time);
size_t strftime(char *to, size_t size, const char *format, const struct tm *date);

#endif
