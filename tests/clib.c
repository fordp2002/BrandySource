/*
 * clib.c - tests the C library, apart from its mathematical functions
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 *   CLIB                        the tests, which leave a file open at the end
 *   CLIB AGAIN "TWO WORDS" X    that exit() closed the file, and the command line
 *   CLIB ABORT                  abort()
 *
 * To check on a PC that what it expects is right: gcc -w -fno-builtin -funsigned-char tests/clib.c
 */

#ifdef __linux__
#define _GNU_SOURCE
#endif

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define AREA 96	/* Bytes that blocks are moved about in */
#define BLOCKS 40
#define FILE_LENGTH 1000	/* Several of the library's buffers, and not a whole number of them */

static int bad;
static unsigned int state = 12345;

static unsigned int next(void)
{
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state >> 4;
}

static void check(const char *what, long got, long wanted)
{
	if (got != wanted)
	{
		printf("%s: got %ld not %ld\n", what, got, wanted);
		bad++;
	}
}

static void check_text(const char *what, const char *got, const char *wanted)
{
	if (strcmp(got, wanted) != 0)
	{
		printf("%s: got '%s' not '%s'\n", what, got, wanted);
		bad++;
	}
}

static int sign(int n)
{
	return (n > 0) - (n < 0);
}

/* The compiler's own idea of each type, against the headers */
static void check_types(void)
{
	volatile char character = (char)0xFF;
	volatile int all_ones = character;
	volatile unsigned int word = 0x12345678;
	check("CHAR_MIN", CHAR_MIN, all_ones < 0 ? -128 : 0);
	check("CHAR_MAX", CHAR_MAX, all_ones < 0 ? 127 : 255);
	check("INT_MIN", INT_MIN, (int)(1U << 31));
	check("size_t", sizeof(size_t), sizeof(sizeof(int)));
	check("ptrdiff_t", sizeof(ptrdiff_t), sizeof(void *));
	check("intptr_t", sizeof(intptr_t), sizeof(void *));
	check("int64_t", sizeof(int64_t), 8);
	check("int16_t", sizeof(int16_t), 2);
	check("word", word >> 8 & 0xFF, 0x56);
}

/* Every small length and position, against moving one byte at a time */
static void check_blocks(void)
{
	static unsigned char from[AREA + 8];
	static unsigned char got[AREA + 8];
	static unsigned char wanted[AREA + 8];
	int a;
	int b;
	int n;
	int i;
	int wrong_copy = 0;
	int wrong_move = 0;
	int wrong_set = 0;
	int wrong_compare = 0;
	for (i = 0; i < AREA; i++)
	{
		from[i] = next();
	}
	for (a = 0; a < 8; a++)
	{
		for (b = 0; b < 8; b++)
		{
			for (n = 0; n <= 40; n += n < 20 ? 1 : 5)
			{
				memset(got, 0xAA, AREA);
				memset(wanted, 0xAA, AREA);
				for (i = 0; i < n; i++)
				{
					wanted[a + i] = from[b + i];
				}
				wrong_copy += memcpy(got + a, from + b, n) != got + a;
				for (i = 0; i < AREA; i++)
				{
					wrong_copy += got[i] != wanted[i];
				}
				/* The same block, overlapping itself both ways */
				for (i = 0; i < AREA; i++)
				{
					got[i] = from[i];
					wanted[i] = from[i];
				}
				for (i = 0; i < n; i++)
				{
					wanted[a + i] = from[b + i];
				}
				wrong_move += memmove(got + a, got + b, n) != got + a;
				for (i = 0; i < AREA; i++)
				{
					wrong_move += got[i] != wanted[i];
				}
			}
		}
		for (n = 0; n <= 40; n++)
		{
			for (i = 0; i < AREA; i++)
			{
				got[i] = from[i];
			}
			wrong_set += memset(got + a, 0x1C3, n) != got + a;
			for (i = 0; i < AREA; i++)
			{
				wrong_set += got[i] != (i >= a && i < a + n ? 0xC3 : from[i]);
			}
			memcpy(got, from, AREA);
			wrong_compare += memcmp(got + a, from + a, n) != 0;
			got[a + n] ^= 0x80;
			wrong_compare += memcmp(got + a, from + a, n) != 0;
			wrong_compare += sign(memcmp(got + a, from + a, n + 1)) != (got[a + n] > from[a + n] ? 1 : -1);
		}
	}
	check("memcpy", wrong_copy, 0);
	check("memmove", wrong_move, 0);
	check("memset", wrong_set, 0);
	check("memcmp", wrong_compare, 0);
	check("memchr", (char *)memchr("abc\xE9z", 0xE9, 5) != NULL, 1);
	check("memchr, too far", memchr("abcd", 'd', 3) == NULL, 1);
}

static void check_strings(void)
{
	char text[40];
	const char *s = "one two one";
	char *copy;
	check("strlen", strlen(s), 11);
	check("strnlen", strnlen(s, 5) * 100 + strnlen("ab", 5), 502);
	memset(text, 'x', sizeof(text));
	check("strncpy", strncpy(text, "abc", 6) == text && memcmp(text, "abc\0\0\0x", 7) == 0, 1);
	strncpy(text, "defghi", 3);
	check_text("strncpy, short", text, "def");
	strcpy(text, "one");
	strcat(text, " two");
	strncat(text, " three", 4);
	check_text("strcat", text, "one two thr");
	check("strcmp", strcmp("abc", "abc"), 0);
	check("strcmp, less", sign(strcmp("abc", "abd")), -1);
	check("strcmp, longer", sign(strcmp("abcd", "abc")), 1);
	check("strcmp, high", sign(strcmp("\xE9", "z")), 1);
	check("strncmp", strncmp("abcd", "abce", 3), 0);
	check("strncmp, high", sign(strncmp("a\xE9", "az", 2)), 1);
	check("strncmp, end", strncmp("ab", "ab", 9), 0);
	check("strcasecmp", strcasecmp("HeLLo[", "hEllO["), 0);
	check("strcasecmp, less", sign(strcasecmp("Hello", "help")), -1);
	check("strncasecmp", strncasecmp("HELP", "help me", 4), 0);
	check("strchr", strchr(s, 't') - s, 4);
	check("strchr, end", strchr(s, 0) - s, 11);
	check("strchr, high", strchr("a\xE9", 0xE9) != NULL, 1);
	check("strchr, none", strchr(s, 'q') == NULL, 1);
	check("strrchr", strrchr(s, 'o') - s, 8);
	check("strrchr, none", strrchr(s, 'q') == NULL, 1);
	check("strrchr, empty", strrchr("", 'q') == NULL, 1);
	check("strstr", strstr(s, "two") - s, 4);
	check("strstr, empty", strstr(s, "") - s, 0);
	check("strstr, none", strstr(s, "twos") == NULL, 1);
	check("strstr, end", strstr(s, "onee") == NULL, 1);
	check("strpbrk", strpbrk(s, "xyzw") - s, 5);
	check("strpbrk, none", strpbrk(s, "xyz") == NULL, 1);
	copy = strdup(s);
	check("strdup", copy != s && strcmp(copy, s) == 0, 1);
	free(copy);
	check("strerror", strlen(strerror(ENOENT)) > 0, 1);
}

static void check_characters(void)
{
	int c;
	int wrong = 0;
	int counts = 0;
	for (c = 0; c < 128; c++)
	{
		int upper = c >= 65 && c <= 90;
		int lower = c >= 97 && c <= 122;
		int digit = c >= 48 && c <= 57;
		wrong += (isupper(c) != 0) != upper;
		wrong += (islower(c) != 0) != lower;
		wrong += (isalpha(c) != 0) != (upper || lower);
		wrong += (isdigit(c) != 0) != digit;
		wrong += (isalnum(c) != 0) != (upper || lower || digit);
		wrong += (isprint(c) != 0) != (c >= 32 && c != 127);
		wrong += (iscntrl(c) != 0) != (c < 32 || c == 127);
		wrong += toupper(c) != (lower ? c - 32 : c);
		wrong += tolower(c) != (upper ? c + 32 : c);
		counts += (isspace(c) != 0) + 100 * (isxdigit(c) != 0) + 10000 * (ispunct(c) != 0) + 1000000 * (isgraph(c) != 0);
	}
	check("characters", wrong, 0);
	check("other characters", counts, 94322206);
	check("EOF", isalpha(EOF) || isdigit(EOF) || isspace(EOF), 0);
}

static void check_one_number(const char *text, int base, long long wanted, int length, int error)
{
	char *end;
	errno = 0;
	if (strtoll(text, &end, base) != wanted || end - text != length || errno != error)
	{
		errno = 0;
		printf("strtoll %s: got %lld", text, strtoll(text, &end, base));
		printf(", %d characters, error %d\n", (int)(end - text), errno);
		bad++;
	}
}

static void check_numbers(void)
{
	char *end;
	check_one_number("123", 10, 123, 3, 0);
	check_one_number("  -45x", 10, -45, 5, 0);
	check_one_number("+7", 0, 7, 2, 0);
	check_one_number("0x1Fg", 0, 31, 4, 0);
	check_one_number("0x1F", 16, 31, 4, 0);
	check_one_number("0xg", 16, 0, 1, 0);
	check_one_number("017", 0, 15, 3, 0);
	check_one_number("08", 0, 0, 1, 0);
	check_one_number("1012", 2, 5, 3, 0);
	check_one_number("Zz", 36, 1295, 2, 0);
	check_one_number("x", 10, 0, 0, 0);
	check_one_number(" -", 10, 0, 0, 0);
	check_one_number("", 10, 0, 0, 0);
	check_one_number("123456789012345678", 10, 123456789012345678LL, 18, 0);
	check_one_number("9223372036854775807", 10, 0x7FFFFFFFFFFFFFFFLL, 19, 0);
	check_one_number("-9223372036854775808", 10, -0x7FFFFFFFFFFFFFFFLL - 1, 20, 0);
	check_one_number("9223372036854775808", 10, 0x7FFFFFFFFFFFFFFFLL, 19, ERANGE);
	check_one_number("-99999999999999999999999", 10, -0x7FFFFFFFFFFFFFFFLL - 1, 24, ERANGE);
	check("strtoull", strtoull("0xFEDCBA9876543210", &end, 0) == 0xFEDCBA9876543210ULL && *end == 0, 1);
	errno = 0;
	check("strtoull, largest", strtoull("18446744073709551616", NULL, 10) == ~0ULL && errno == ERANGE, 1);
	check("strtol", strtol("-2147483648", NULL, 10) == -2147483647L - 1, 1);
	check("strtoul", strtoul("4294967295", NULL, 10) == 4294967295UL, 1);
#ifndef __linux__
	errno = 0;
	check("strtol, too large", strtol("2147483648", NULL, 10), 2147483647);
	check("its error", errno, ERANGE);
	errno = 0;
	check("strtol, too small", strtol("-2147483649", NULL, 10) == LONG_MIN && errno == ERANGE, 1);
	errno = 0;
	check("strtoul, too large", strtoul("4294967296", NULL, 10) == ULONG_MAX && errno == ERANGE, 1);
#endif
	check("atoi", atoi(" -32768 "), -32768);
	check("abs", abs(-5) + abs(5), 10);
}

/* Formats with arguments of every size, one after another, as the 68000 has them on the stack in 2 or 4 bytes
   and the ARM partly in registers */
static void check_format(const char *wanted, const char *format, ...)
{
	char text[400];
	va_list arguments;
	va_list again;
	int length;
	va_start(arguments, format);
	va_copy(again, arguments);
	length = vsnprintf(text, sizeof(text), format, arguments);
	va_end(arguments);
	check_text(format, text, wanted);
	check(format, length, strlen(wanted));
	memset(text, 'x', sizeof(text));
	check(format, vsnprintf(text, 5, format, again), length);
	va_end(again);
	check(format, strncmp(text, wanted, 4) == 0 && text[length < 4 ? length : 4] == '\0' && text[5] == 'x', 1);
}

static void check_formats(void)
{
	char text[20];
	check_format("plain", "plain");
	check_format("1 -2 3", "%d %i %u", 1, -2, 3);
	check_format("a 12345678901234 b 2.5 c", "%c %lld %c %g %c", 'a', 12345678901234LL, 'b', 2.5, 'c');
	check_format("-9223372036854775808 18446744073709551615", "%lld %llu", -0x7FFFFFFFFFFFFFFFLL - 1, ~0ULL);
	check_format("1 -2 3 4", "%hd %ld %lu %zu", 1, -2L, 3UL, (size_t)4);
	check_format("   42|42   |00042|+42| 42", "%5d|%-5d|%05d|%+d|% d", 42, 42, 42, 42, 42);
	check_format("  -42|-0042|  0042|-42 ", "%5d|%05d|%6.4d|%-4d", -42, -42, 42, -42);
	check_format("ff FF 0xff 0XFF 377 0377", "%x %X %#x %#X %o %#o", 255, 255, 255, 255, 255, 255);
	check_format("fedcba9876543210", "%llx", 0xFEDCBA9876543210ULL);
	check_format("|0", "%.0d|%d", 0, 0);
	check_format("abc|  abc|abc  |ab|", "%s|%5s|%-5s|%.2s|%s", "abc", "abc", "abc", "abc", "");
	check_format("   7|7   |07", "%*d|%-*d|%.*d", 4, 7, 4, 7, 2, 7);
	check_format("100%", "%d%%", 100);
	check_format("3.141593 3.14 3 3.", "%f %.2f %.0f %#.0f", 3.14159265358979, 3.14159265358979, 3.14159265358979, 3.14159265358979);
	check_format("  -1.50|-1.50  |-01.50|+1.5", "%7.2f|%-7.2f|%06.2f|%+.1f", -1.5, -1.5, -1.5, 1.5);
	check_format("1.500000e+10 1.50E-10 0.000000e+00", "%e %.2E %e", 1.5e10, 1.5e-10, 0.0);
	check_format("0.0001 1e-05 100000 1e+06 0.5 1.00000", "%g %g %g %g %g %#g", 0.0001, 0.00001, 100000.0, 1000000.0, 0.5, 1.0);
	check_format("0 2 2 4 -0", "%.0f %.0f %.0f %.0f %.0f", 0.5, 1.5, 2.5, 3.5, -0.5);
	check_format("0.1000000000000000055511151231257827", "%.34f", 0.1);
	check_format("1.7976931348623157e+308 4.9406564584124654e-324", "%.17g %.17g", 1.7976931348623157e308, 4.9406564584124654e-324);
	check_format("9.9999999999999992e+22 1e+23", "%.17g %.15g", 1e23, 1e23);
	check_format("inf -INF   nan", "%f %E %5g", 1e300 * 1e300, -1e300 * 1e300, 0.0 * (1e300 * 1e300) < 1 ? 0.0 : __builtin_nan(""));
	check("sprintf", sprintf(text, "%d-%s", 12, "ab"), 5);
	check_text("sprintf's text", text, "12-ab");
	check("snprintf of 0", snprintf(NULL, 0, "%d", 12345), 5);
	check("snprintf, exact", snprintf(text, 5, "%d", 1234) == 4 && strcmp(text, "1234") == 0, 1);
}

/* Takes, changes and gives back blocks at random, each filled with its own number */
static void check_memory(void)
{
	static unsigned char *block[BLOCKS];
	static unsigned int size[BLOCKS];
	int n;
	int wrong = 0;
	int misplaced = 0;
	unsigned int i;
	unsigned char *zeros;
#ifndef __linux__
	size_t largest = largest_free_block();
#endif
	for (n = 0; n < 1500; n++)
	{
		int b = next() % BLOCKS;
		unsigned int wanted = 1 + next() % (next() % 8 == 0 ? 3000 : 60);
		unsigned int kept = 0;
		for (i = 0; i < size[b]; i++)
		{
			wrong += block[b][i] != b;
		}
		if (next() % 3 == 0)
		{
			free(block[b]);
			block[b] = NULL;
			wanted = 0;
		}
		else if (block[b] != NULL && next() % 2 == 0)
		{
			kept = wanted < size[b] ? wanted : size[b];
			block[b] = realloc(block[b], wanted);
		}
		else
		{
			free(block[b]);
			block[b] = malloc(wanted);
		}
		for (i = 0; i < kept; i++)
		{
			wrong += block[b][i] != b;
		}
		size[b] = wanted;
		if (wanted != 0)
		{
			misplaced += ((size_t)block[b] & 7) != 0;
			memset(block[b], b, wanted);
		}
	}
	for (n = 0; n < BLOCKS; n++)
	{
		for (i = 0; i < size[n]; i++)
		{
			wrong += block[n][i] != n;
		}
		free(block[n]);
	}
	check("memory", wrong, 0);
	check("blocks at a multiple of 8", misplaced, 0);
	zeros = calloc(30, 7);
	for (i = 0; i < 210; i++)
	{
		wrong += zeros[i] != 0;
	}
	check("calloc", wrong, 0);
	check("realloc to 0", realloc(zeros, 0) == NULL, 1);
	free(NULL);
	zeros = realloc(NULL, 10);
	check("realloc of nothing", zeros != NULL, 1);
	free(zeros);
	check("calloc, too large", calloc((size_t)-1 / 4, 8) == NULL, 1);
	errno = 0;
	check("malloc, too large", malloc((size_t)-1 / 2) == NULL && errno == ENOMEM, 1);
	check("malloc, much too large", malloc((size_t)-3) == NULL, 1);
#ifndef __linux__
	check("all given back", largest_free_block(), largest);
	zeros = malloc(largest);
	check("all of it", zeros != NULL && largest_free_block() == 0, 1);
	check("no more", malloc(1) == NULL, 1);
	free(zeros);
#endif
}

typedef struct
{
	short key;
	char rest[5];	/* For an odd size, but for padding */
} record;

static int compare_records(const void *a, const void *b)
{
	return ((const record *)a)->key - ((const record *)b)->key;
}

static int compare_bytes(const void *a, const void *b)
{
	return *(const unsigned char *)a - *(const unsigned char *)b;
}

static void check_sorting(void)
{
	static record records[200];
	unsigned char bytes[3] = {3, 1, 2};
	int count;
	int n;
	int wrong = 0;
	int first;
	for (count = 0; count <= 200; count += count < 5 ? 1 : 65)
	{
		int before = 0;
		int after = 0;
		for (n = 0; n < count; n++)
		{
			records[n].key = next() % 100 - 50;
			records[n].rest[4] = records[n].key;
			before += records[n].key * records[n].key;
		}
		qsort(records, count, sizeof(record), compare_records);
		for (n = 0; n < count; n++)
		{
			after += records[n].key * records[n].key;
			wrong += records[n].rest[4] != (char)records[n].key;
			wrong += n > 0 && records[n].key < records[n - 1].key;
		}
		wrong += before != after;
	}
	qsort(bytes, 3, 1, compare_bytes);
	check("qsort", wrong, 0);
	check("qsort of bytes", bytes[0] * 100 + bytes[1] * 10 + bytes[2], 123);
	srand(7);
	first = rand();
	n = rand();
	srand(7);
	check("rand", rand() == first && rand() == n && n != first && first >= 0 && first <= RAND_MAX, 1);
}

static jmp_buf place;

static double use_doubles(double a)
{
	double b = a + 1.0;
	double c = b * 3.0;
	double d = c - a;
	double e = d * b;
	double f = e + c;
	double g = f * d;
	int n;
	for (n = 0; n < 5; n++)
	{
		a += b * c;
		b -= d * e;
		c += f;
		d *= 0.5;
		e += g;
		f -= a;
		g += 1.0;
	}
	return a + b + c + d + e + f + g;
}

static int jump(int depth, int value)
{
	if (depth == 1)
	{
		longjmp(place, value);
	}
	use_doubles(depth);
	return depth == 0 ? 0 : jump(depth - 1, value) + depth;
}

/* Enough variables to fill the registers that a function must keep */
static void check_jumps(int a, int b)
{
	int c = a + b;
	int d = a * 3;
	int e = b * 5;
	int f = a - b;
	double s = a / 2.0;
	double t = b / 4.0;
	double u = c / 8.0;
	double v = d / 16.0;
	double w = e / 32.0;
	double x = f / 64.0;
	char *p = "p";
	char *q = "q";
	char *r = "r";
	int value;
	volatile int times = 0;
	value = setjmp(place);
	times++;
	if (times == 1)
	{
		check("setjmp", value, 0);
		jump(20, 1234);
	}
	if (times == 2)
	{
		check("longjmp", value, 1234);
		jump(3, 0);
	}
	check("longjmp of 0", value, 1);
	check("times", times, 3);
	check("numbers kept", a + 10 * b + 100 * c + 1000 * d + 10000 * e + 100000 * f, 1 + 20 + 300 + 3000 + 100000 - 100000);
	check("doubles kept", s * 64.0 + t * 128.0 + u * 256.0 + v * 512.0 + w * 1024.0 + x * 2048.0,
		a * 32 + b * 32 + c * 32 + d * 32 + e * 32 + f * 32);
	check("addresses kept", *p * 10000 + *q * 100 + *r, 'p' * 10000 + 'q' * 100 + 'r');
}

static void check_time(void)
{
	clock_t start = clock();
	clock_t taken;
	time_t now;
#ifndef __linux__
	usleep(200000);
	taken = clock() - start;
	check("usleep", taken >= 20 && taken < 25, 1);
	start = clock();
	sleep(1);
	taken = clock() - start;
	check("sleep", taken >= 100 && taken < 105, 1);
	check("getenv", getenv("PATH") == NULL, 1);
#endif
	check("time", time(&now) == now, 1);
	check("system", system("NOSUCH") != 0, 1);
}

static int file_byte(int n)
{
	return (n * 7 ^ n >> 8) & 0xFF;
}

static void check_files(void)
{
	static unsigned char data[FILE_LENGTH + 10];
	char line[20];
	FILE *file;
	FILE *other;
	int n;
	int wrong = 0;
	remove("CTEST");
	errno = 0;
	check("fopen, no file", fopen("CTEST", "r") == NULL && errno == ENOENT, 1);
	check("fopen to change, no file", fopen("CTEST", "r+") == NULL, 1);
	errno = 0;
	check("remove, no file", remove("CTEST") != 0 && errno == ENOENT, 1);

	file = fopen("CTEST", "wb");
	for (n = 0; n < FILE_LENGTH; n++)
	{
		data[n] = file_byte(n);
	}
	check("fputc", fputc(data[0], file), data[0]);
	check("fwrite", fwrite(data + 1, 3, 333, file), 333);
	check("ftell", ftell(file), FILE_LENGTH);
	check("fclose", fclose(file), 0);

	file = fopen("CTEST", "rb");
	memset(data, 0, sizeof(data));
	check("fgetc", fgetc(file), file_byte(0));
	check("ftell after 1", ftell(file), 1);
	check("fread", fread(data + 1, 10, 200, file), 99);	/* 999 bytes, so the last is a part */
	for (n = 1; n < FILE_LENGTH; n++)
	{
		wrong += data[n] != file_byte(n);
	}
	check("fread's data", wrong, 0);
	check("feof", feof(file) != 0, 1);
	check("fgetc at the end", fgetc(file), EOF);
	check("ferror", ferror(file), 0);
	check("fseek", fseek(file, 300, SEEK_SET), 0);
	check("feof after fseek", feof(file), 0);
	check("byte 300", fgetc(file), file_byte(300));
	fseek(file, 255, SEEK_CUR);
	check("byte 556", fgetc(file), file_byte(556));
	fseek(file, -1, SEEK_END);
	check("last byte", fgetc(file), file_byte(FILE_LENGTH - 1));
	check("feof before it is met", feof(file), 0);
	rewind(file);
	check("rewind", ftell(file) == 0 && fgetc(file) == file_byte(0), 1);
	other = fopen("CTEST", "rb");
	check("open twice", other != NULL && other != file && fgetc(other) == file_byte(0) && fgetc(file) == file_byte(1), 1);
	fclose(file);
	check("the other", fgetc(other), file_byte(1));
	fclose(other);

	/* Changing a file, going between reading and writing */
	file = fopen("CTEST", "r+b");
	fseek(file, 400, SEEK_SET);
	check("fputs", fputs("HELLO", file) >= 0, 1);
	fseek(file, 0, SEEK_CUR);
	check("after it", fgetc(file), file_byte(405));
	fseek(file, 399, SEEK_SET);
	check("before it", fgetc(file), file_byte(399));
	check("it", fread(line, 1, 5, file) == 5 && memcmp(line, "HELLO", 5) == 0, 1);
	fseek(file, 0, SEEK_END);
	check("its length", ftell(file), FILE_LENGTH);
	fclose(file);

	file = fopen("CTEST", "a");
	fputc('!', file);
	fclose(file);
	file = fopen("CTEST", "r");
	fseek(file, -2, SEEK_END);
	check("append", fgetc(file) == file_byte(FILE_LENGTH - 1) && fgetc(file) == '!' && fgetc(file) == EOF, 1);
	fclose(file);

	/* Lines, one longer than the buffer it is read into, and the last without an end */
	file = fopen("CTEST", "w+");
	check("fprintf", fprintf(file, "%s\n%d\n", "first", 22), 9);
	fputs("a line that is long\n\nlast", file);
	check("fflush", fflush(file), 0);
	rewind(file);
	check("fgets", fgets(line, 12, file) == line, 1);
	check_text("line 1", line, "first\n");
	fgets(line, 12, file);
	check_text("line 2", line, "22\n");
	fgets(line, 12, file);
	check_text("line 3", line, "a line that");
	fgets(line, 12, file);
	check_text("line 3's end", line, " is long\n");
	fgets(line, 12, file);
	check_text("line 4", line, "\n");
	fgets(line, 12, file);
	check_text("line 5", line, "last");
	check("no more lines", fgets(line, 12, file) == NULL, 1);
	file = freopen("CTEST", "w", file);
	check("freopen", file != NULL && ftell(file) == 0, 1);
	fclose(file);
	file = fopen("CTEST", "r");
	check("empty", fgetc(file), EOF);
	check("write to a file for reading", fputc('x', file) == EOF || fflush(file) == EOF, 1);
	check("its ferror", ferror(file) != 0, 1);
	fclose(file);
	check("remove", remove("CTEST"), 0);
}

int main(int argc, char *argv[])
{
	FILE *file;
	int n;
	if (argc > 1 && strcmp(argv[1], "ABORT") == 0)
	{
		abort();
	}
	if (argc > 1)
	{
		char line[20];
		check("arguments", argc, 4);
		check_text("argument 2", argv[2], "TWO WORDS");
		check_text("argument 3", argv[3], "X");
		check("the end of them", argv[4] == NULL, 1);
		file = fopen("CLEFT", "r");
		check("closed by exit()", file != NULL && fgets(line, 20, file) != NULL, 1);
		check_text("what was in it", line, "left open");
		fclose(file);
		remove("CLEFT");
		printf("AGAIN %d\n", bad);
		return 0;
	}
	check_types();
	check_blocks();
	check_strings();
	check_characters();
	check_numbers();
	check_formats();
	check_memory();
	check_sorting();
	check_jumps(1, 2);
	check_time();
	check_files();
	n = printf("BAD %d\n", bad);
	check("printf", n, bad < 10 ? 6 : 7);
	file = fopen("CLEFT", "w");
	fputs("left open", file);
	return 0;
}
