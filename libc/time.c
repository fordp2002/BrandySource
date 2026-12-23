/*
 * time.c - the date and time
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "crt.h"

#define READ_DATE 14	/* OSWORD */
#define DAY 86400
#define EPOCH_WEEKDAY 4	/* 1 January 1970 was a Thursday */

static const char days[7][10] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char months[12][10] =
{
	"January", "February", "March", "April", "May", "June",
	"July", "August", "September", "October", "November", "December"
};

/* Rounds down, for a divisor above 0 */
static long divide(long a, long b)
{
	return a / b - (a % b < 0);
}

/* Days from 1 January 1970 to a day in March or later of one year, or in the first two months of the next: the leap day
   is then the last. Months are from 0, which is March. */
static long days_to(long year, int month, long day)
{
	return year * 365 + divide(year, 4) - divide(year, 100) + divide(year, 400) + (month * 153 + 2) / 5 + day - 719469;
}

static long days_to_date(long year, int month, long day)
{
	return month >= 2 ? days_to(year, month - 2, day) : days_to(year - 1, month + 10, day);
}

static int two_digits(const char *s)
{
	return (s[0] - '0') * 10 + s[1] - '0';
}

/* The host's own text, such as "Wed,23 Dec 2026.14:05:09". Its clock keeps only the last two digits of the year, and
   its operating system may be too old to put the right ones before them. */
static int read_date(time_t *now)
{
	char block[26];
	struct tm date;
	memset(block, 0, sizeof(block));
	if (mos->osword(READ_DATE, block, 8, 25) != NULL || block[3] != ',' || block[15] != '.')
	{
		return 0;
	}
	for (date.tm_mon = 0; date.tm_mon < 11 && strncasecmp(block + 7, months[date.tm_mon], 3) != 0; date.tm_mon++)
	{
	}
	date.tm_mday = two_digits(block + 4);
	date.tm_year = two_digits(block + 13);
	date.tm_year += date.tm_year < 70 ? 100 : 0;
	date.tm_hour = two_digits(block + 16);
	date.tm_min = two_digits(block + 19);
	date.tm_sec = two_digits(block + 22);
	*now = mktime(&date);
	return 1;
}

time_t time(time_t *result)
{
	time_t now;
	if (!read_date(&now))
	{
		now = (unsigned long)clock() / CLOCKS_PER_SEC;
	}
	if (result != NULL)
	{
		*result = now;
	}
	return now;
}

double difftime(time_t later, time_t earlier)
{
	return (double)later - (double)earlier;
}

/* The host's clock has local time, and nothing says how that differs from any other: so there is only one kind */
struct tm *gmtime(const time_t *time)
{
	static struct tm date;
	long day = divide(*time, DAY);
	long second = *time - day * DAY;
	long year;
	date.tm_hour = second / 3600;
	date.tm_min = second / 60 % 60;
	date.tm_sec = second % 60;
	date.tm_wday = (day % 7 + 7 + EPOCH_WEEKDAY) % 7;
	year = 1970 + divide(day, 366);	/* Perhaps too early */
	while (days_to_date(year + 1, 0, 1) <= day)
	{
		year++;
	}
	date.tm_year = year - 1900;
	date.tm_yday = day - days_to_date(year, 0, 1);
	date.tm_mon = 11;
	while (days_to_date(year, date.tm_mon, 1) > day)
	{
		date.tm_mon--;
	}
	date.tm_mday = day - days_to_date(year, date.tm_mon, 1) + 1;
	date.tm_isdst = 0;
	return &date;
}

struct tm *localtime(const time_t *time)
{
	return gmtime(time);
}

/* The parts may be out of their ranges, and are put right: the 32nd of January is the 1st of February */
time_t mktime(struct tm *date)
{
	long year = 1900 + date->tm_year + divide(date->tm_mon, 12);
	int month = date->tm_mon - divide(date->tm_mon, 12) * 12;
	time_t result = date->tm_hour * 3600L + date->tm_min * 60L + date->tm_sec;
	long day = days_to_date(year, month, date->tm_mday) + divide(result, DAY);
	if (day < -24855 || day > 24854)
	{
		return -1;	/* Before 14 December 1901 or after 18 January 2038, which a time_t cannot hold */
	}
	result = day * DAY + result - divide(result, DAY) * DAY;
	*date = *gmtime(&result);
	return result;
}

char *asctime(const struct tm *date)
{
	static char text[40];
	sprintf(text, "%.3s %.3s %2d %02d:%02d:%02d %d\n", days[date->tm_wday], months[date->tm_mon], date->tm_mday,
		date->tm_hour, date->tm_min, date->tm_sec, 1900 + date->tm_year);
	return text;
}

char *ctime(const time_t *time)
{
	return asctime(localtime(time));
}

static size_t add(char *to, size_t size, size_t length, const char *text)
{
	size_t n = strlen(text);
	if (length + n < size)
	{
		memcpy(to + length, text, n);
	}
	return length + n;
}

size_t strftime(char *to, size_t size, const char *format, const struct tm *date)
{
	size_t length = 0;
	char text[40];
	int hour = date->tm_hour % 12 == 0 ? 12 : date->tm_hour % 12;
	int year = 1900 + date->tm_year;
	for (; *format != '\0'; format++)
	{
		const char *part = text;
		text[0] = *format;
		text[1] = '\0';
		if (*format == '%' && format[1] != '\0')
		{
			format++;
			switch (*format)
			{
				case 'a':
					{
						sprintf(text, "%.3s", days[date->tm_wday]);
					}
					break;
				case 'A':
					{
						part = days[date->tm_wday];
					}
					break;
				case 'b':
					{
						sprintf(text, "%.3s", months[date->tm_mon]);
					}
					break;
				case 'B':
					{
						part = months[date->tm_mon];
					}
					break;
				case 'c':
					{
						sprintf(text, "%.24s", asctime(date));
					}
					break;
				case 'd':
					{
						sprintf(text, "%02d", date->tm_mday);
					}
					break;
				case 'H':
					{
						sprintf(text, "%02d", date->tm_hour);
					}
					break;
				case 'I':
					{
						sprintf(text, "%02d", hour);
					}
					break;
				case 'j':
					{
						sprintf(text, "%03d", date->tm_yday + 1);
					}
					break;
				case 'm':
					{
						sprintf(text, "%02d", date->tm_mon + 1);
					}
					break;
				case 'M':
					{
						sprintf(text, "%02d", date->tm_min);
					}
					break;
				case 'p':
					{
						part = date->tm_hour < 12 ? "AM" : "PM";
					}
					break;
				case 'S':
					{
						sprintf(text, "%02d", date->tm_sec);
					}
					break;
				case 'U':
					{
						sprintf(text, "%02d", (date->tm_yday + 7 - date->tm_wday) / 7);
					}
					break;
				case 'w':
					{
						sprintf(text, "%d", date->tm_wday);
					}
					break;
				case 'W':
					{
						sprintf(text, "%02d", (date->tm_yday + 7 - (date->tm_wday + 6) % 7) / 7);
					}
					break;
				case 'x':
					{
						sprintf(text, "%02d/%02d/%02d", date->tm_mon + 1, date->tm_mday, year % 100);
					}
					break;
				case 'X':
					{
						sprintf(text, "%02d:%02d:%02d", date->tm_hour, date->tm_min, date->tm_sec);
					}
					break;
				case 'y':
					{
						sprintf(text, "%02d", year % 100);
					}
					break;
				case 'Y':
					{
						sprintf(text, "%d", year);
					}
					break;
				case 'Z':
					{
						part = "";
					}
					break;
				default:
					{
						text[0] = *format;	/* For %% too */
					}
					break;
			}
		}
		length = add(to, size, length, part);
	}
	if (length >= size)
	{
		return 0;
	}
	to[length] = '\0';
	return length;
}
