/*
 * cstandard.c - tests the parts of the C library that are there for the C standard's sake, and that Brandy does not use
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 *   CSTANDARD           the tests
 *   CSTANDARD KEYS      reads a line, two numbers and a word from the keyboard, and then waits for Escape
 *   CSTANDARD PRINT     prints to a file, by way of freopen(), and leaves functions for exit() to call
 *   CSTANDARD ASSERT    fails an assert()
 *   CSTANDARD RAISE     is stopped by a signal
 *   CSTANDARD DATE      prints the date
 *
 * To check on a PC that what it expects is right: gcc -w -fno-builtin -funsigned-char tests/cstandard.c -lm
 */

#ifdef __linux__
#define _GNU_SOURCE
#define signal sysv_signal	/* Whose handlers, as ours, are for one signal */
#endif

#include <assert.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int bad;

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
	if (got == NULL || strcmp(got, wanted) != 0)
	{
		printf("%s: got '%s' not '%s'\n", what, got == NULL ? "nothing" : got, wanted);
		bad++;
	}
}

static void check_words(void)
{
	char text[] = "  one, two,,three ";
	char small[4];
	check("strspn", strspn("aabbc", "ab") * 10 + strspn("abc", ""), 40);
	check("strspn to the end", strspn("aba", "ab"), 3);
	check("strcspn", strcspn("hello, world", " ,") * 100 + strcspn("abc", "x"), 503);
	check_text("strtok 1", strtok(text, " ,"), "one");
	check_text("strtok 2", strtok(NULL, " ,"), "two");
	check_text("strtok 3", strtok(NULL, "r"), ",th");
	check_text("strtok 4", strtok(NULL, " "), "ee");
	check("strtok's end", strtok(NULL, " ") == NULL && strtok(NULL, " ") == NULL, 1);
	check("strcoll", strcoll("a", "b") < 0 && strcoll("b", "b") == 0, 1);
	check("strxfrm", strxfrm(small, "abcdef", 4), 6);
	check("strxfrm, no room", strxfrm(NULL, "abc", 0), 3);
}

static int compare_ints(const void *a, const void *b)
{
	return *(const int *)a - *(const int *)b;
}

static void check_whole_numbers(void)
{
	static int numbers[20];
	int count;
	int n;
	int wrong = 0;
	div_t d = div(-17, 5);
	ldiv_t l = ldiv(100000L, -7L);
	check("div", d.quot * 10 + d.rem, -32);
	check("ldiv", l.quot * 10 + l.rem, -142845);
	check("labs", labs(-70000L) + labs(5L), 70005);
	check("atol", atol(" -123456x"), -123456);
	for (n = 0; n < 20; n++)
	{
		numbers[n] = n * 2;
	}
	for (count = 0; count <= 20; count++)
	{
		for (n = -1; n <= 40; n++)
		{
			int *found = bsearch(&n, numbers, count, sizeof(int), compare_ints);
			int there = n >= 0 && n % 2 == 0 && n / 2 < count;
			wrong += there ? found != &numbers[n / 2] : found != NULL;
		}
	}
	check("bsearch", wrong, 0);
	check("limits", SHRT_MIN + USHRT_MAX + SCHAR_MIN + SCHAR_MAX, 32766);
}

typedef struct
{
	const char *text;
	unsigned int high;
	unsigned int low;
	int length;	/* How much of the text is the number */
} conversion;

/* Exact answers. The long ones are at, or next to, half way between two doubles. */
static const conversion conversions[] =
{
	{"0", 0, 0, 1},
	{"-0.0e5", 0x80000000, 0, 6},
	{"1", 0x3FF00000, 0, 1},
	{"  -2.5x", 0xC0040000, 0, 6},
	{"0.1", 0x3FB99999, 0x9999999A, 3},
	{".5.", 0x3FE00000, 0, 2},
	{"5.e1", 0x40490000, 0, 4},
	{"1e", 0x3FF00000, 0, 1},
	{"1e+", 0x3FF00000, 0, 1},
	{"+12345678", 0x41678C29, 0xC0000000, 9},
	{"000.00012345e+4z", 0x3FF3C083, 0x126E978D, 15},
	{"3.14159265358979323846", 0x400921FB, 0x54442D18, 22},
	{"123456789012345678", 0x437B69B4, 0xBA630F35, 18},
	{"1e22", 0x4480F0CF, 0x064DD592, 4},
	{"1e23", 0x44B52D02, 0xC7E14AF6, 4},
	{"9007199254740993", 0x43400000, 0, 16},
	{"9007199254740993.00000000000000000000000000001", 0x43400000, 1, 46},
	{"9007199254740995", 0x43400000, 2, 16},
	{"0.500000000000000166533453693773481063544750213623046875", 0x3FE00000, 0x00000002, 56},
	{"1.7976931348623157e308", 0x7FEFFFFF, 0xFFFFFFFF, 22},
	{"1.7976931348623159e308", 0x7FF00000, 0, 22},
	{"1e999999999999", 0x7FF00000, 0, 14},
	{"2.2250738585072014e-308", 0x00100000, 0, 23},
	{"2.2250738585072011e-308", 0x000FFFFF, 0xFFFFFFFF, 23},
	{"4.9e-324", 0, 1, 8},
	{"2.4703282292062328e-324", 0, 1, 23},
	{"2.4703282292062327e-324", 0, 0, 23},
	{"1e-400", 0, 0, 6},
	{"6.02214076e23", 0x44DFE185, 0xCA57C517, 13},
	{"inf", 0x7FF00000, 0, 3},
	{"-Infinity!", 0xFFF00000, 0, 9},
	{"x", 0, 0, 0},
	{"-", 0, 0, 0},
	{".", 0, 0, 0}
};

static void split(double value, unsigned int *high, unsigned int *low)
{
	union
	{
		double value;
		unsigned int word[2];
	} bits;
	int first;
	bits.value = 1.0;
	first = bits.word[0] == 0;	/* Which word is the high one */
	bits.value = value;
	*high = bits.word[first];
	*low = bits.word[1 - first];
}

static void check_reals(void)
{
	static char text[900];
	unsigned int state = 12345;
	int n;
	int wrong = 0;
	for (n = 0; n < (int)(sizeof(conversions) / sizeof(conversions[0])); n++)
	{
		const conversion *it = &conversions[n];
		unsigned int high;
		unsigned int low;
		char *end;
		split(strtod(it->text, &end), &high, &low);
		if (high != it->high || low != it->low || end != it->text + it->length)
		{
			printf("strtod of %s: got %08X %08X and %d\n", it->text, high, low, (int)(end - it->text));
			bad++;
		}
	}
	check("atof of nan", atof("nan") != atof("nan"), 1);
	errno = 0;
	strtod("1e400", NULL);
	check("too large", errno, ERANGE);
	errno = 0;
	strtod("1e-400", NULL);
	check("too small", errno, ERANGE);

	/* Doubles of every size, to text and back. 17 digits are enough for the same number, and "%.750f" is exact. */
	for (n = 0; n < 200; n++)
	{
		double value;
		state = state * 1103515245 + 12345;
		value = ldexp((double)(state >> 1), (int)(state >> 8) % 2000 - 1030);
		sprintf(text, "%.16e", value);
		wrong += strtod(text, NULL) != value;
	}
	check("there and back", wrong, 0);
	sprintf(text, "%.750f", ldexp(5.0, -700));
	check("exact, 750 places", strtod(text, NULL) == ldexp(5.0, -700), 1);
	memset(text, '3', 890);
	text[1] = '.';
	text[890] = '\0';
	check("890 digits", strtod(text, NULL) == 3.0 + 1.0 / 3.0, 1);
	check("float.h", (float)FLT_MAX == FLT_MAX && FLT_EPSILON * 8388608.0 == 1.0, 1);
}

static void check_scanning(void)
{
	int a = -1;
	int b = -1;
	int c = -1;
	unsigned int u = 0;
	long l = 0;
	long long big = 0;
	short s = 0;
	char ch[4] = "...";
	char word[20];
	char other[20];
	float f = 0;
	double d = 0;
	check("three", sscanf(" 12,-34 +56", "%d,%d %d", &a, &b, &c), 3);
	check("their values", a * 10000 + b * 100 + c, 120000 - 3400 + 56);
	check("mismatch", sscanf("7 x", "%d %d", &a, &b), 1);
	check("nothing to read", sscanf("  ", "%d", &a), EOF);
	check("nothing at all", sscanf("", "%c", ch), EOF);
	check("wrong at once", sscanf("x", "%d", &a), 0);
	check("bases", sscanf("0x1F 017 19 fF", "%i %i %i %x", &a, &b, &c, &u), 4);
	check("their numbers", a * 1000000 + b * 10000 + c * 1000 + (int)u, 31000000 + 150000 + 19000 + 255);
	check("widths", sscanf("123456", "%2d%3d%d", &a, &b, &c) * 1000000 + a * 10000 + b * 10 + c, 3000000 + 120000 + 3450 + 6);
	check("sizes", sscanf("70000 -5 123456789012 4294967295", "%ld %hd %lld %u", &l, &s, &big, &u), 4);
	check("their numbers", l == 70000 && s == -5 && big == 123456789012LL && u == 4294967295U, 1);
	check("words", sscanf("  hello world", "%s%4s", word, other), 2);
	check_text("word 1", word, "hello");
	check_text("word 2", other, "worl");
	check("characters", sscanf("ab cd", "%3c%n%c", ch, &a, word) * 10 + a, 23);
	check("their codes", ch[0] == 'a' && ch[2] == ' ' && word[0] == 'c', 1);
	check("sets", sscanf("abc123]x", "%[a-c]%[^]]%[]x]", word, other, ch), 3);
	check_text("set 1", word, "abc");
	check_text("set 2", other, "123");
	check_text("set 3", ch, "]x");
	check("left out", sscanf("1 2 3", "%*d %d %*d%n", &a, &b) * 100 + a * 10 + b, 125);
	check("percent", sscanf("50% off", "%d%% %s", &a, word) * 100 + a, 250);
	check("reals", sscanf("1.5 -2.5e-3 .25e1x", "%f %lf %lg", &f, &d, &d), 3);
	check("their values", f == 1.5f && d == 2.5, 1);
	check("a bad real", sscanf("1e+x", "%lf", &d), 0);
}

static void check_printing(void)
{
	char text[40];
	size_t size = 0;
	const char *format = "%zu";	/* GCC for the ARM warns of this one, as its own size_t is a long */
	sprintf(text, "%hd %hx %hhu %hhd", (short)-2, (short)-1, 258, 255);
	check_text("short sizes", text, "-2 ffff 2 -1");
	sprintf(text, "%ld %lld %zu", -70000L, -123456789012LL, sizeof(int));
	check_text("long sizes", text, "-70000 -123456789012 4");
	check("scanf of a size", sscanf("99", format, &size) * 100 + size, 199);
}

static void check_dates(void)
{
	time_t moment = 1767182399L;	/* 31 December 2025, 11:59:59 */
	struct tm date = *gmtime(&moment);
	char text[100];
	int n;
	int wrong = 0;
	check("gmtime", date.tm_year * 10000 + date.tm_mon * 100 + date.tm_mday, 1251131);
	check("its time", date.tm_hour * 10000 + date.tm_min * 100 + date.tm_sec, 115959);
	check("its days", date.tm_wday * 1000 + date.tm_yday, 3364);
	check_text("asctime", asctime(&date), "Wed Dec 31 11:59:59 2025\n");
	check("strftime", strftime(text, 100, "%a %A %b %B %d %H %I %j %m %M %p %S %U %w %W %y %Y %%", &date), 69);
	check_text("its text", text, "Wed Wednesday Dec December 31 11 11 365 12 59 AM 59 52 3 52 25 2025 %");
	check("strftime, more", strftime(text, 100, "%c|%x|%X", &date), 42);
	check_text("its text", text, "Wed Dec 31 11:59:59 2025|12/31/25|11:59:59");
	check("strftime, no room", strftime(text, 4, "%Y", &date), 0);
	memset(&date, 0, sizeof(date));
	date.tm_year = 124;
	date.tm_mon = 13;	/* February 2025 */
	date.tm_mday = 30;	/* Which is 2 March */
	date.tm_hour = -1;
	check("mktime", mktime(&date) != -1, 1);
	check("put right", date.tm_mon * 10000 + date.tm_mday * 100 + date.tm_hour, 20123);
	check("its weekday", date.tm_wday, 6);
	for (n = -24000; n < 24000; n += 97)
	{
		time_t start = n * 86400L + 12345;
		date = *gmtime(&start);
		wrong += date.tm_hour != 3 || date.tm_sec != 45;
#ifndef __linux__
		wrong += mktime(&date) != start;
#endif
	}
	check("many dates", wrong, 0);
	moment = 951782400L;	/* 29 February 2000 */
	date = *gmtime(&moment);
	check("a leap day", date.tm_mon * 100 + date.tm_mday, 129);
	check("difftime", (long)difftime(10, 25), -15);
}

/* Within two of the smallest steps between doubles */
static int near(double got, double wanted)
{
	return fabs(got - wanted) <= fabs(wanted) * 2.0 * DBL_EPSILON;
}

static void check_hyperbolics(void)
{
	static const double wanted[][4] =
	{
		{1e-10, 1e-10, 1.0, 1e-10},
		{0.25, 0.25261231680816830791, 1.03141309987957317, 0.24491866240370912928},
		{1.0, 1.17520119364380145688, 1.54308063481524377848, 0.76159415595576488812},
		{3.0, 10.0178749274099018990, 10.0676619957777658450, 0.99505475368673045133},
		{30.0, 5343237290762.23046875, 5343237290762.23046875, 1.0},
		{710.0, 1.11699469176978735e308, 1.11699469176978735e308, 1.0}
	};
	int n;
	for (n = 0; n < 6; n++)
	{
		double x = wanted[n][0];
		check("sinh", near(sinh(x), wanted[n][1]) && sinh(-x) == -sinh(x), 1);
		check("cosh", near(cosh(x), wanted[n][2]) && cosh(-x) == cosh(x), 1);
		check("tanh", near(tanh(x), wanted[n][3]) && tanh(-x) == -tanh(x), 1);
	}
	check("large ones", isinf(sinh(1000.0)) && isinf(cosh(-1000.0)) && tanh(1000.0) == 1.0, 1);
	check("nothing", sinh(0.0) == 0.0 && cosh(0.0) == 1.0 && tanh(0.0) == 0.0, 1);
}

static volatile int caught;
static jmp_buf place;

static void catch(int number)
{
	caught = caught * 100 + number;
}

static void leave(int number)
{
	longjmp(place, number);
}

static void check_signals(void)
{
	volatile int zero = 0;
	check("signal", signal(SIGTERM, catch) == SIG_DFL, 1);
	check("raise", raise(SIGTERM), 0);
	check("caught", caught, SIGTERM);
	check("default again", signal(SIGTERM, SIG_IGN) == SIG_DFL, 1);
	check("ignored", raise(SIGTERM), 0);
	check("was ignored", signal(SIGTERM, catch) == SIG_IGN, 1);
	raise(SIGTERM);
	check("caught again", caught, SIGTERM * 101);
	errno = 0;
	check("no such signal", signal(99, catch) == SIG_ERR && errno == EINVAL, 1);
	signal(SIGABRT, leave);
	if (setjmp(place) == 0)
	{
		abort();
	}
	check("after abort()", 1, 1);
	/* Not all CPUs stop for this. Twice, as the first must leave the ROM ready for another. */
	for (caught = 0; caught < 20; caught += 10)
	{
		signal(SIGFPE, leave);
		if (setjmp(place) == 0)
		{
			check("division by 0 that goes on", 7 / zero, 0);
		}
		else
		{
			caught++;
		}
	}
	printf("DIVISIONS CAUGHT %d\n", caught % 10);
	signal(SIGFPE, SIG_DFL);
}

static int file_exists(const char *name)
{
	FILE *file = fopen(name, "r");
	if (file != NULL)
	{
		fclose(file);
	}
	return file != NULL;
}

static void check_files(void)
{
	char line[20];
	char name[20];
	char other[L_tmpnam];
	fpos_t position;
	FILE *file;
	FILE *same;
	int a = 0;
	int n;
	remove("CNEW");
	file = fopen("COLD", "w+");
	fputs("12 apples\n3.5 pears\n", file);
	rewind(file);
	check("fscanf", fscanf(file, "%d %19s", &a, line), 2);
	check("its number", a, 12);
	check_text("its word", line, "apples");
	check("ungetc", ungetc('#', file), '#');
	check("given back", fgetc(file) == '#' && fgetc(file) == '\n', 1);
	check("fgetpos", fgetpos(file, &position), 0);
	check("then", fgetc(file), '3');
	fseek(file, 0, SEEK_END);
	check("at the end", fgetc(file) == EOF && feof(file) != 0, 1);
	ungetc('!', file);
	check("not at the end", feof(file) == 0 && fgetc(file) == '!' && fgetc(file) == EOF, 1);
	clearerr(file);
	check("clearerr", feof(file) || ferror(file), 0);
	check("fsetpos", fsetpos(file, &position), 0);
	check("back there", fgetc(file), '3');
	check("ungetc of EOF", ungetc(EOF, file), EOF);
	rewind(file);
	check("ungetc first of all", ungetc('@', file) == '@' && fgetc(file) == '@' && fgetc(file) == '1', 1);
	for (n = 0; n < 600; n++)	/* Over the ends of the buffer */
	{
		fseek(file, 0, SEEK_END);
		fputc('a' + n % 26, file);
	}
	check("fflush of all", fflush(NULL), 0);
	check("system(NULL)", system(NULL) != 0, 1);
	rewind(file);
	for (n = 0, a = 0; n < 620; n++)
	{
		int c = fgetc(file);
		ungetc(c, file);
		a += c != fgetc(file);
	}
	check("ungetc everywhere", a, 0);
	check("setvbuf", setvbuf(stdout, NULL, _IONBF, 0), 0);
	same = freopen("CNEW", "w", file);
	check("freopen gives the same", same == file, 1);
	fputs("new", same);
	fclose(same);
	remove("COLD");
	check("rename", rename("CNEW", "COLD"), 0);
	check("renamed", file_exists("COLD") && !file_exists("CNEW"), 1);
	errno = 0;
	check("rename nothing", rename("CNEW", "CNEWER") != 0 && errno == ENOENT, 1);
	remove("COLD");
	check("tmpnam", tmpnam(name) == name && !file_exists(name), 1);
	check("another", strcmp(tmpnam(other), name) != 0, 1);
	file = tmpfile();
	check("tmpfile", file != NULL && fputs("temporary", file) >= 0, 1);
	rewind(file);
	check("read back", fgets(line, 20, file) != NULL && strcmp(line, "temporary") == 0, 1);
#ifndef __linux__
	sprintf(name, "TMP%04d", atoi(other + 3) + 1);
	check("fclose", fclose(file), 0);
	check("and it is gone", file_exists(name), 0);
#endif
}

static void say_first(void)
{
	printf("called first\n");
}

static void say_last(void)
{
	printf("called last\n");
}

static void on_escape(int number)
{
	printf("SIGNAL %d\n", number);
}

int main(int argc, char *argv[])
{
	char line[100];
	char what = argc > 1 ? argv[1][0] : 0;
	int a = 0;
	double b = 0;
	if (what == 'K')
	{
		printf("Line? ");
		check("fgets", fgets(line, 100, stdin) == line, 1);
		printf("<%.*s> ", (int)strcspn(line, "\n"), line);
		printf("Numbers? ");
		a = scanf("%d %lf", &a, &b) * 100 + a;
		printf("<%d %.2f>", a, b);
		check("the rest of the line", getchar(), '\n');
		printf(" Escape? ");
		signal(SIGINT, on_escape);
		check("getchar", getchar(), EOF);
		check("feof", feof(stdin) != 0, 1);
		clearerr(stdin);
		printf("Again? ");
		check("after Escape", getchar(), 'Z');
		printf("KEYS %d\n", bad);
		return 0;
	}
	if (what == 'P')
	{
		check("freopen", freopen("CPRINT", "w", stdout) == stdout, 1);
		atexit(say_last);
		atexit(say_first);
		printf("printed\n");
		fprintf(stderr, "still on the screen\n");
		exit(0);
	}
	if (what == 'A')
	{
		assert(argc == 2);
		assert(argc == 3);
	}
	if (what == 'R')
	{
		errno = ENOENT;
		perror("perror");
		raise(SIGTERM);
	}
	if (what == 'D')
	{
		time_t now = time(NULL);
		printf("DATE %s", ctime(&now));
		return 0;
	}
	check_words();
	check_whole_numbers();
	check_reals();
	check_scanning();
	check_printing();
	check_dates();
	check_hyperbolics();
	check_signals();
	check_files();
	printf("BAD %d\n", bad);
	return 0;
}
