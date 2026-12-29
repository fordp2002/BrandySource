# BrandySource C library manual

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.*

This is the C library for programs that run on a BBC Micro's co-processor. It is the library of the 1989 C standard, C89, with a few functions from later ones, and it works on the BBC's own screen, keyboard, discs and clock.

This manual is for people who know C and want to look something up. [Chapter 8 of the user guide](USER-GUIDE.md#8-writing-c-programs) is the place to start: it builds and runs a first program.

1. [How a program runs](#1-how-a-program-runs)
2. [Where it differs from other C libraries](#2-where-it-differs-from-other-c-libraries)
3. [Files and the screen: stdio.h](#3-files-and-the-screen-stdioh)
4. [Memory, numbers and the program: stdlib.h](#4-memory-numbers-and-the-program-stdlibh)
5. [Strings: string.h](#5-strings-stringh)
6. [Characters: ctype.h](#6-characters-ctypeh)
7. [Mathematics: math.h](#7-mathematics-mathh)
8. [Date and time: time.h](#8-date-and-time-timeh)
9. [Signals: signal.h](#9-signals-signalh)
10. [The small headers](#10-the-small-headers)
11. [Differences between the co-processors](#11-differences-between-the-co-processors)
12. [Index](#12-index)

## 1. How a program runs

### Building

This compiles a program, links it with the library, and puts it on the hard disc as `MYPROG`:

	make CPU=m68k program SOURCE=myprog.c

The language is C99 with GNU's additions. There is nothing to add for the library, `math.h` included. Only the functions that a program uses, and what those need, become part of it.

### Starting

A `*` command starts the program, and what is typed after its name goes to `main`:

- **The command is split at spaces**, into at most 32 parts. `argv[0]` is the program's name as it was typed.
- **Double quotes keep spaces together**: `*MYPROG "TWO WORDS" THREE` gives `argc` = 3.
- **CAPS LOCK is on when a BBC starts**, so expect capitals.

### Ending

A program ends when `main` returns or it calls `exit`. The functions given to `atexit` are called, open files are closed, and the `*` prompt comes back. **The status goes nowhere**, as the BBC has no use for it.

If a program is stopped by BREAK, or by an exception that it does not catch, what is still in the buffers of its files is lost.

### Memory

From low to high addresses, there are the program, its variables, the heap that `malloc` uses, and the stack. The stack has a sixteenth of the memory, but at least 48 KB. **Nothing checks that it stays there.** Large arrays should be `static` or come from `malloc`.

### Types

These are the same on every co-processor:

| Type | Bits |
| --- | --- |
| `short` | 16 |
| `int`, `long`, pointers, `size_t`, `time_t` | 32, on 64-bit CPUs too |
| `long long` | 64 |
| `float` | 32 |
| `double` | 64 |

**Whether a plain `char` can be negative differs**: see [chapter 11](#11-differences-between-the-co-processors).

### Calling the BBC itself

The library covers what C covers. For graphics, sound, single keys and the rest, use the operating system's calls, through the pointer `mos`:

```c
#include "mosapi.h"

extern const mos_api *mos;
```

[The user guide](USER-GUIDE.md#using-the-bbc) introduces them and [the MOS API](SPEC-MOS-API.md) describes each one. They can be mixed freely with the library's functions, as `printf` keeps nothing back.

## 2. Where it differs from other C libraries

**What may surprise you:**

- **The keyboard is read a line at a time.** `getchar` waits for RETURN, as on most systems. For one key use [`mos->osrdch`](#reading-the-keyboard).
- **ESCAPE is the end of the file** for a program that reads the keyboard. Otherwise nothing happens, unless the program looks at `*mos->escape_flag`.
- **`\n` in a file is one byte, 10, and is never changed.** Many BBC text files end their lines with 13 instead: see [Text files of the BBC](#text-files-of-the-bbc).
- **A full stop in a file name separates directories**: see [File names](#file-names).
- **`malloc(0)` gives `NULL`**, and `free` stops the program if it is given something that is not a block.
- **The clock counts hundredths of a second**, and is real time, not the CPU's.

**What C89 has and this does not:**

- `gets`, which cannot be used safely. Use `fgets`.
- `locale.h`, with `setlocale` and `localeconv`. There is only the C locale.
- Wide and multibyte characters: `wchar_t`, `mblen`, `mbtowc`, `wctomb`, `mbstowcs` and `wcstombs`.
- `%n` in `printf`, and `long double` in `printf`. `scanf` has both.

**What it has from later standards and from Unix:**

- `snprintf`, `vsnprintf`, `vscanf`, `vsscanf`, `vfscanf`, `strtoll`, `strtoull`, `va_copy`, `stdbool.h`, `stdint.h`, and `%lld` and `%zu` in `printf`.
- `copysign`, `trunc`, `scalbn`, `isnan`, `isinf`, `isfinite`, `isnormal`, `INFINITY`, `M_PI` and `M_PI_2`.
- `strdup`, `strnlen`, `strcasecmp`, `strncasecmp`, `sigsetjmp`, `siglongjmp`, `sleep`, `usleep` and `getpid`.
- `largest_free_block`, which is our own.

Nothing else of C99 is there. In particular there is no `stdbool.h`, `inttypes.h`, `round`, `hypot`, `sinf` or other function for `float`.

## 3. Files and the screen: stdio.h

A `FILE` is a file on the BBC's current filing system, or one of these three:

| Name | What it is |
| --- | --- |
| `stdin` | The keyboard |
| `stdout` | The screen |
| `stderr` | The screen as well, also when `stdout` has been sent to a file |

What goes to the screen appears at once. On the screen `\n` starts a new line, and other control codes do what the BBC's `VDU` does with them: `putchar(12)` clears the screen. If the BBC's printer is on, or `*SPOOL` is, they get the same text.

### Opening and closing

| Function | What it does |
| --- | --- |
| `FILE *fopen(const char *name, const char *mode)` | Opens a file. It gives `NULL` if it cannot |
| `FILE *freopen(const char *name, const char *mode, FILE *file)` | Closes `file`, and opens another in its place. With `stdout`, everything that is printed from then on goes to the new file |
| `int fclose(FILE *file)` | Writes what is left, and closes the file. After `freopen`, closing `stdout` or `stdin` gives back the screen or the keyboard |
| `int fflush(FILE *file)` | Writes what is in the buffer. `NULL` means every open file |
| `FILE *tmpfile(void)` | A new file for reading and writing, which is deleted when it is closed or the program ends. It is in the current directory, so do not change to another before then |
| `int remove(const char *name)` | Deletes a file |
| `int rename(const char *old, const char *new)` | Does `*RENAME` |
| `char *tmpnam(char *name)` | A name that no file in the current directory has, `TMP0001` to `TMP9999`. `name` needs `L_tmpnam` characters. With `NULL` the library keeps the name itself, until the next call |
| `void setbuf(FILE *file, char *buffer)` | Does nothing |
| `int setvbuf(FILE *file, char *buffer, int how, size_t size)` | Changes nothing. It gives 0 if `how` is what there is already: `_IOFBF` for files, and `_IONBF` for the screen and keyboard |

`fclose`, `fflush`, `remove` and `rename` give 0 if all is well.

The modes are the usual ones. A `b` makes no difference.

| Mode | Reads | Writes | The file |
| --- | --- | --- | --- |
| `"r"` | Yes | No | Must exist |
| `"r+"` | Yes | Yes | Must exist |
| `"w"` | No | Yes | Is made new and empty |
| `"w+"` | Yes | Yes | Is made new and empty |
| `"a"`, `"a+"` | Yes | Yes | Is made if there is none. Starts at the end |

- **`"a"` only starts at the end.** After `fseek`, the program writes wherever it is then. In the C standard, it would always write at the end.
- **How many files can be open** depends on the filing system. The DFS allows 5.
- **Each open file takes about 300 bytes** of the heap, 256 of them for its buffer.
- **A program can change between reading and writing** without calling `fseek` or `fflush` first.

### File names

Names are the BBC's own, and the library does not change them:

- **A full stop separates directories.** `data.txt` is the file `txt` in the directory `data`. A program from elsewhere usually needs its names changed.
- **Names are short**: up to 10 characters for each part on ADFS, and 7 on DFS, where a directory is one letter.
- **Capitals and small letters are the same.**
- **`$` is the top directory**, and `:4` drive 4, as in `:4.$.LETTERS.BANK`.

### Reading and writing

| Function | What it does |
| --- | --- |
| `int fgetc(FILE *file)`, `getc(file)` | The next character, or `EOF` |
| `int getchar(void)` | The same, from `stdin` |
| `int ungetc(int c, FILE *file)` | Puts one character back, to be the next that is read |
| `char *fgets(char *buffer, int size, FILE *file)` | A line, with its `\n`, of up to `size` - 1 characters. `NULL` at the end |
| `size_t fread(void *buffer, size_t size, size_t count, FILE *file)` | Up to `count` items. It gives how many there were |
| `int fputc(int c, FILE *file)`, `putc(c, file)` | Writes a character. It gives `EOF` if it cannot |
| `int putchar(int c)` | The same, to `stdout` |
| `int fputs(const char *s, FILE *file)` | Writes a string |
| `int puts(const char *s)` | Writes a string and a `\n` to `stdout` |
| `size_t fwrite(const void *buffer, size_t size, size_t count, FILE *file)` | Writes `count` items. It gives how many it wrote |

### Moving about, and errors

| Function | What it does |
| --- | --- |
| `int fseek(FILE *file, long offset, int from)` | Goes to a byte, counted from `SEEK_SET`, `SEEK_CUR` or `SEEK_END` |
| `long ftell(FILE *file)` | Which byte is next, or -1 |
| `void rewind(FILE *file)` | Goes back to the start, and clears an error |
| `int fgetpos(FILE *file, fpos_t *position)` | Keeps the place |
| `int fsetpos(FILE *file, const fpos_t *position)` | Goes back to it |
| `int feof(FILE *file)` | Not 0 once something has tried to read past the end |
| `int ferror(FILE *file)` | Not 0 if something has gone wrong |
| `void clearerr(FILE *file)` | Forgets both |
| `void perror(const char *s)` | Prints `s`, a colon and what `errno` means, to `stderr` |

When a file function fails, `errno` is `ENOENT` if there is no such file, and `EIO` for anything else, such as a full disc or a locked file. For the BBC's own words for it, use `mos->osfile` or `mos->osfind`, which give back its error message.

### Reading the keyboard

`stdin` gives what is typed, a line at a time, with DELETE and the BBC's cursor editing. A line has up to 238 characters, and only codes from 32 up are accepted. `*EXEC` works, so a file can do the typing.

**ESCAPE** means the end of the file. The function that was reading gives `EOF`, or `NULL` from `fgets`, and `feof` is true. The library tells the BBC that it has seen the ESCAPE, and the program can read on. If the program has a [signal](#9-signals-signalh) handler for `SIGINT`, that is called first.

This program adds up numbers until ESCAPE is pressed:

```c
#include <stdio.h>

int main(void)
{
	char line[80];
	double number;
	double sum = 0;
	printf("Number? ");
	while (fgets(line, sizeof line, stdin) != NULL)
	{
		if (sscanf(line, "%lf", &number) == 1)
		{
			sum += number;
			printf("Sum: %g\n", sum);
		}
		else
		{
			puts("That is not a number.");
		}
		printf("Number? ");
	}
	puts("\nGoodbye");
	return 0;
}
```

**For one key, without RETURN**, call the operating system. Unlike `getchar`, this does not show the key on the screen:

```c
int c, escape;
mos->osrdch(&c, &escape);
```

If ESCAPE was pressed, `escape` is not 0, and the program must acknowledge it with `mos->osbyte(126, ...)`, [as the user guide shows](USER-GUIDE.md#using-the-bbc).

### Text files of the BBC

This library ends lines with 10, as Unix does. BBC BASIC's text files, and those of most word processors for the BBC, use 13. `fgets` does not take 13 as the end of a line. A Master's `*TYPE` shows both kinds.

This reads lines of either kind, and of files with both:

```c
/* A line without its end, cut short if it is too long. It gives 0 at the end of the file. */
int read_text_line(char *line, int size, FILE *file)
{
	int length = 0;
	int c = getc(file);
	if (c == EOF)
	{
		return 0;
	}
	while (c != EOF && c != '\r' && c != '\n')
	{
		if (length < size - 1)
		{
			line[length++] = c;
		}
		c = getc(file);
	}
	if (c == '\r')
	{
		c = getc(file);
		if (c != '\n')
		{
			ungetc(c, file);
		}
	}
	line[length] = '\0';
	return 1;
}
```

To write a file for the BBC's own programs, end lines with `\r`.

### Printing: the printf family

| Function | Where the text goes |
| --- | --- |
| `int printf(const char *format, ...)` | `stdout` |
| `int fprintf(FILE *file, const char *format, ...)` | A file |
| `int sprintf(char *buffer, const char *format, ...)` | Memory |
| `int snprintf(char *buffer, size_t size, const char *format, ...)` | Memory, but never more than `size` characters, with the 0 at the end |
| `vprintf`, `vfprintf`, `vsprintf`, `vsnprintf` | The same, with a `va_list` in place of the `...` |

Each gives the number of characters. `snprintf` gives what it would have been with enough room. **None gives a negative number if a file cannot be written**: call `ferror`, or look at what `fclose` gives.

A conversion is `%`, then flags, a width, a precision, a size, and a letter:

| Letters | Argument |
| --- | --- |
| `d`, `i` | A whole number |
| `u`, `o`, `x`, `X` | An unsigned one: decimal, octal or hexadecimal |
| `f`, `F` | A `double`, as `12.340000` |
| `e`, `E` | The same, as `1.234000e+01` |
| `g`, `G` | Whichever of the two suits it, without zeros at the end |
| `c`, `s` | A character, or a string |
| `p` | An address, as `0x8000` |
| `%` | None: prints a `%` |

| Flag | Meaning |
| --- | --- |
| `-` | Put it at the left of its width |
| `0` | Fill the width with zeros |
| `+`, space | Put a `+` or a space before a number that is not negative |
| `#` | `0x` before hexadecimal, `0` before octal, and always a decimal point |

- **Sizes** are `hh`, `h`, `l`, `ll` and `z`. Only `ll` is needed here, as `long` and `size_t` are as large as an `int`, but the others keep a program right elsewhere. On the ARMs, GCC may warn about `%zu`, which does work.
- **A width or precision of `*`** is taken from the arguments.
- **Real numbers are exact**, to as many digits as you ask for, and rounded to the nearest. `printf("%.20f", 0.1)` gives `0.10000000000000000555`.
- **`inf` and `nan`** are printed for infinity and for what is not a number.

### Reading numbers and words: the scanf family

| Function | Where the text comes from |
| --- | --- |
| `int scanf(const char *format, ...)` | `stdin` |
| `int fscanf(FILE *file, const char *format, ...)` | A file |
| `int sscanf(const char *text, const char *format, ...)` | Memory |
| `vscanf`, `vfscanf`, `vsscanf` | The same, with a `va_list` |

Each gives how many arguments it has set, or `EOF` if the text ended before the first.

| Letters | Reads | Argument |
| --- | --- | --- |
| `d`, `u`, `o`, `x` | A whole number: decimal, octal for `o`, hexadecimal for `x` | `int *` |
| `i` | The same, where `0x` means hexadecimal and `0` octal | `int *` |
| `e`, `f`, `g` | A real number | `float *`; with `l`, `double *` |
| `s` | A word, up to the next space | `char *` |
| `[...]`, `[^...]` | Characters in the set, or not in it. `[a-z]` is a range | `char *` |
| `c` | One character, or as many as the width says, spaces included, without a 0 at the end | `char *` |
| `p` | An address | `void **` |
| `n` | Nothing: gives how many characters have been read | `int *` |

- **A width limits what is read.** Always give one with `s` and `[`: `%19s` for an array of 20.
- **`%*d` reads a number and does not keep it.**
- **Sizes** are `hh`, `h`, `l`, `ll`, `z` and, for a `long double`, `L`.
- **`inf` and `nan` are not read** as numbers, but `strtod` takes them.

After `scanf`, the rest of the line, with its `\n`, is still waiting. That is why the example above uses `fgets` and `sscanf`.

## 4. Memory, numbers and the program: stdlib.h

### Memory

| Function | What it does |
| --- | --- |
| `void *malloc(size_t size)` | A block of memory. `NULL` if there is none so large, or if `size` is 0 |
| `void *calloc(size_t count, size_t size)` | The same, filled with zeros |
| `void *realloc(void *block, size_t size)` | Makes a block larger or smaller. It may move. If it gives `NULL`, the old block is still there, unless `size` was 0, which frees it |
| `void free(void *block)` | Gives a block back. `NULL` does no harm |
| `size_t largest_free_block(void)` | The most that `malloc` could give now |

- **Blocks start at a multiple of 8.** Each takes 8 bytes more than its size, which is rounded up to a multiple of 8.
- **`free` checks what it is given.** If it is not a block, or is already free, the program stops with `Program stopped: abort()`. The reason can also be that something was written past the end of the block before it.
- **`errno` is `ENOMEM`** when memory runs out.

### Numbers from text

| Function | What it gives |
| --- | --- |
| `int atoi(const char *s)`, `long atol(const char *s)` | A whole number |
| `double atof(const char *s)` | A real number |
| `long strtol(const char *s, char **end, int base)` | A whole number in the base given, 2 to 36. With base 0, `0x` means hexadecimal and `0` octal |
| `unsigned long strtoul(const char *s, char **end, int base)` | The same, unsigned |
| `strtoll`, `strtoull` | The same, for a `long long` |
| `double strtod(const char *s, char **end)` | A real number. `inf`, `infinity` and `nan` are accepted |

All skip spaces at the start. `*end` is set to where the number stopped, or to `s` if there was none. `end` can be `NULL`. If the number is too large, or for `strtod` too near 0, `errno` is `ERANGE`, and the result is the nearest that there is, or infinity.

`strtod` always gives the nearest `double`, so what `printf` writes with `%.17g` comes back exactly.

### Whole numbers

| Function | What it gives |
| --- | --- |
| `int abs(int n)`, `long labs(long n)` | The number without its sign |
| `div_t div(int number, int divisor)` | Both parts of a division, as `quot` and `rem` |
| `ldiv_t ldiv(long number, long divisor)` | The same, for a `long` |
| `int rand(void)` | A random number from 0 to `RAND_MAX`, which is 32767 |
| `void srand(unsigned int seed)` | Starts another sequence. Without it, the sequence is always that of `srand(1)` |

`srand(clock())` gives different numbers each time.

### Sorting and searching

| Function | What it does |
| --- | --- |
| `void qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *))` | Sorts an array |
| `void *bsearch(const void *key, const void *base, size_t count, size_t size, int (*compare)(const void *, const void *))` | Finds an item in a sorted array, or gives `NULL` |

`qsort` uses no more memory, and is never much slower than usual, whatever order the array is in. Items that compare as equal can change places.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void *a, const void *b)
{
	return strcmp(*(const char **)a, *(const char **)b);
}

int main(void)
{
	const char *names[] = {"Electron", "Atom", "Master", "Archimedes"};
	const char *wanted = "Master";
	int i;
	qsort(names, 4, sizeof names[0], compare);
	for (i = 0; i < 4; i++)
	{
		puts(names[i]);
	}
	if (bsearch(&wanted, names, 4, sizeof names[0], compare) != NULL)
	{
		printf("%s is there\n", wanted);
	}
	return 0;
}
```

### The program and its surroundings

| Function | What it does |
| --- | --- |
| `void exit(int status)` | Ends the program: see [Ending](#ending). `EXIT_SUCCESS` and `EXIT_FAILURE` do the same |
| `int atexit(void (*function)(void))` | Has a function called when the program ends. The last one given is called first. It gives -1 if there are already 32 |
| `void abort(void)` | Prints `Program stopped: abort()` and ends the program |
| `int system(const char *command)` | Does a `*` command, such as `system("CAT")`, and gives 0 if there was no error. `system(NULL)` gives 1 |
| `char *getenv(const char *name)` | Always `NULL` |

**If the command given to `system` starts another program for the co-processor, it does not come back.** The new program takes the place of the old one, whose files are not closed. For the message of an error, use `mos->oscli`.

## 5. Strings: string.h

| Function | What it does |
| --- | --- |
| `size_t strlen(const char *s)` | The length |
| `size_t strnlen(const char *s, size_t n)` | The length, but at most `n` |
| `char *strcpy(char *to, const char *from)` | Copies a string |
| `char *strncpy(char *to, const char *from, size_t n)` | Copies up to `n` characters, and fills the rest of the `n` with 0. **If there is no room for a 0 at the end, there is none** |
| `char *strcat(char *to, const char *from)` | Adds a string to the end of another |
| `char *strncat(char *to, const char *from, size_t n)` | Adds up to `n` characters, and then a 0 |
| `char *strdup(const char *s)` | A copy in a block from `malloc`, or `NULL` |
| `int strcmp(const char *a, const char *b)` | Compares: below 0, 0, or above 0 |
| `int strncmp(const char *a, const char *b, size_t n)` | Compares up to `n` characters |
| `int strcasecmp(const char *a, const char *b)` | Compares, with capitals the same as small letters |
| `int strncasecmp(const char *a, const char *b, size_t n)` | The same, up to `n` characters |
| `int strcoll(const char *a, const char *b)` | The same as `strcmp` |
| `size_t strxfrm(char *to, const char *from, size_t size)` | Copies a string, as far as there is room, and gives its length |
| `char *strchr(const char *s, int c)` | The first `c`, or `NULL` |
| `char *strrchr(const char *s, int c)` | The last `c`, or `NULL` |
| `char *strstr(const char *s, const char *wanted)` | Where one string is in another, or `NULL` |
| `char *strpbrk(const char *s, const char *wanted)` | The first character that is one of those in `wanted`, or `NULL` |
| `size_t strspn(const char *s, const char *set)` | How many characters at the start are all in `set` |
| `size_t strcspn(const char *s, const char *set)` | How many at the start are all not in it |
| `char *strtok(char *s, const char *separators)` | The next word: see below |
| `char *strerror(int number)` | What a value of `errno` means |

For blocks of memory, which can have zeros in them:

| Function | What it does |
| --- | --- |
| `void *memcpy(void *to, const void *from, size_t n)` | Copies. The two must not overlap |
| `void *memmove(void *to, const void *from, size_t n)` | Copies, also if they overlap |
| `void *memset(void *s, int c, size_t n)` | Fills with `c` |
| `int memcmp(const void *a, const void *b, size_t n)` | Compares |
| `void *memchr(const void *s, int c, size_t n)` | The first `c`, or `NULL` |

`memcpy` is quickest if both addresses are multiples of 4, or are equally far from one.

**`strtok`** takes a string apart, and changes it as it goes. Give it the string the first time and `NULL` after that:

```c
#include <stdio.h>
#include <string.h>

int main(void)
{
	char text[] = "MOVE 100,200";
	char *word = strtok(text, " ,");
	while (word != NULL)
	{
		puts(word);
		word = strtok(NULL, " ,");
	}
	return 0;
}
```

## 6. Characters: ctype.h

Each function gives a value that is not 0 if the character is of the kind. **They know ASCII only**, and every other code, `EOF` included, is of no kind.

| Function | Is so of |
| --- | --- |
| `isalpha(c)` | Letters |
| `isupper(c)`, `islower(c)` | Capitals; small letters |
| `isdigit(c)` | `0` to `9` |
| `isxdigit(c)` | `0` to `9`, `A` to `F` and `a` to `f` |
| `isalnum(c)` | Letters and digits |
| `isspace(c)` | The space, and codes 9 to 13 |
| `isprint(c)` | Codes 32 to 126 |
| `isgraph(c)` | The same without the space |
| `ispunct(c)` | Those that are neither letters, digits nor the space |
| `iscntrl(c)` | Codes 0 to 31, and 127 |

`toupper(c)` and `tolower(c)` change a letter, and give back anything else as it was.

They take an `int` and give one. Unlike in many libraries, a negative `char` does no harm.

## 7. Mathematics: math.h

All take and give a `double`, except where shown. Angles are in radians: `M_PI` is 180 degrees, and `M_PI_2` is 90.

| Function | What it gives |
| --- | --- |
| `sin(x)`, `cos(x)`, `tan(x)` | The sine, cosine and tangent |
| `asin(x)`, `acos(x)`, `atan(x)` | The angle with that sine, cosine or tangent |
| `atan2(y, x)` | The angle of the point `x`, `y`, from -`M_PI` to `M_PI` |
| `sinh(x)`, `cosh(x)`, `tanh(x)` | The hyperbolic functions |
| `exp(x)` | e to the power `x` |
| `log(x)`, `log10(x)` | The logarithm to base e, and to base 10 |
| `pow(x, y)` | `x` to the power `y` |
| `sqrt(x)` | The square root |
| `fabs(x)` | The number without its sign |
| `floor(x)`, `ceil(x)` | The whole number below, and above |
| `trunc(x)` | The whole number towards 0 |
| `fmod(x, y)` | What is left when `x` is divided by `y`, with the sign of `x`. It is exact |
| `modf(x, double *whole)` | The part after the point. The part before it goes to `*whole` |
| `frexp(x, int *exponent)` | A number from 0.5 up to 1, which times 2 to the power `*exponent` is `x` |
| `ldexp(x, int n)`, `scalbn(x, int n)` | `x` times 2 to the power `n` |
| `copysign(x, y)` | `x` with the sign of `y` |
| `int isnan(x)`, `int isinf(x)`, `isfinite(x)`, `int isnormal(x)` | Whether it is not a number; infinite; neither of those; or neither, nor 0, nor one of the smallest numbers, which have fewer digits |

- **`errno` is not changed.** `sqrt(-1)` gives what is not a number, `log(0)` gives minus infinity, and `exp(1000)` gives infinity. Look at the result, with `isfinite`.
- **`HUGE_VAL` and `INFINITY`** are infinity.
- **The results** are Sun's fdlibm's, and are the same to the last digit on every co-processor except `m68kfpu`. That one uses its FPU's own functions for most of them, which are rounded a little better.
- **There is nothing for `float` or `long double`.** A `float` can be given to all of these.

## 8. Date and time: time.h

| Function | What it gives |
| --- | --- |
| `clock_t clock(void)` | Hundredths of a second since the BBC was started, or since a program set its clock with `TIME=0`. `CLOCKS_PER_SEC` is 100 |
| `time_t time(time_t *now)` | The date and time, as seconds since the start of 1970. `now` can be `NULL` |
| `struct tm *localtime(const time_t *time)` | The same in parts: see below |
| `struct tm *gmtime(const time_t *time)` | The same as `localtime` |
| `time_t mktime(struct tm *date)` | Back from the parts. Those that are out of range are put right: 32 January becomes 1 February |
| `double difftime(time_t later, time_t earlier)` | The seconds between two times |
| `char *asctime(const struct tm *date)` | Text such as `Wed Dec 23 14:06:51 2026`, with a `\n` |
| `char *ctime(const time_t *time)` | The same, straight from a time |
| `size_t strftime(char *to, size_t size, const char *format, const struct tm *date)` | Text of your own choice. It gives the length, or 0 if there was no room |

**The date is that of the BBC's clock**, which a Master has. The Master's own BASIC sets it, with `TIME$=`. **A BBC without a clock**, such as a Model B, gives the seconds since it was started, so the date seems to be 1 January 1970.

- **There is only one time zone**, the clock's own, and nothing about summer time. `tm_isdst` is always 0.
- **The clock keeps two digits of the year.** 70 to 99 are taken as 1970 to 1999, and 00 to 69 as 2000 to 2069.
- **A `time_t` reaches from December 1901 to January 2038.** `mktime` gives -1 outside that.
- **`localtime` and `asctime` each use one place for their result**, and the next call writes over it. So do `gmtime`, `ctime` and `mktime`, which share them.

The parts are `tm_sec`, `tm_min`, `tm_hour`, `tm_mday` (from 1), `tm_mon` (**from 0**), `tm_year` (**from 1900**), `tm_wday` (0 is Sunday), `tm_yday` (from 0) and `tm_isdst`.

`strftime` has these, and copies everything else:

| | | | |
| --- | --- | --- | --- |
| `%a` | `Wed` | `%A` | `Wednesday` |
| `%b` | `Dec` | `%B` | `December` |
| `%d` | Day, `01` to `31` | `%m` | Month, `01` to `12` |
| `%y` | Year, `26` | `%Y` | `2026` |
| `%H` | Hour, `00` to `23` | `%I` | Hour, `01` to `12` |
| `%M` | Minute | `%S` | Second |
| `%p` | `AM` or `PM` | `%j` | Day of the year, `001` to `366` |
| `%U` | Week, starting on Sundays | `%W` | Week, starting on Mondays |
| `%w` | Day of the week, `0` for Sunday | `%Z` | Nothing, as the zone is not known |
| `%c` | As `asctime`, without the `\n` | `%%` | `%` |
| `%x` | `12/23/26`, with the month first | `%X` | `14:06:51` |

```c
#include <stdio.h>
#include <time.h>

int main(void)
{
	char text[40];
	time_t now = time(NULL);
	strftime(text, sizeof text, "%A, %d %B %Y, %H:%M", localtime(&now));
	puts(text);
	return 0;
}
```

## 9. Signals: signal.h

A signal is something that happens to the program from outside. `signal` says which function to call for it:

| Function | What it does |
| --- | --- |
| `signal(int number, void (*handler)(int))` | Has `handler` called for that signal. It gives the handler there was before, or `SIG_ERR` if there is no such signal |
| `int raise(int number)` | Makes a signal happen. It gives 0 |

`SIG_IGN` in place of a function ignores the signal, and `SIG_DFL` goes back to what is usual:

| Signal | When | What is usual |
| --- | --- | --- |
| `SIGINT` | ESCAPE, **while the program reads `stdin`** | The read gives `EOF`, and the program goes on |
| `SIGFPE` | A whole number is divided by 0, on some CPUs | The ROM says so, and ends the program |
| `SIGILL` | An instruction that the CPU does not have | The same |
| `SIGSEGV` | The CPU's other exceptions, such as a bad address | The same |
| `SIGABRT` | `abort()` | The program ends |
| `SIGTERM` | Only from `raise` | The program ends |

- **A handler is used once.** Call `signal` again in it, to have it called the next time too.
- **After `SIGFPE`, `SIGILL` and `SIGSEGV` the CPU cannot go on**, so their handler must leave with `longjmp` or `exit`. If it returns, or the signal is ignored, the ROM ends the program.
- **`raise` with nothing set for the signal** ends the program, and prints `Program stopped:` and its name. That goes for `SIGINT` as well.
- **Not every co-processor can catch all of them**: see [chapter 11](#11-differences-between-the-co-processors). A program that must not fail should look for a divisor of 0 itself.
- **Real numbers divided by 0** cause no signal. They give infinity, or what is not a number.

```c
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>

static jmp_buf start;

static void divided_by_zero(int number)
{
	longjmp(start, 1);
}

int main(void)
{
	volatile int zero = 0;
	signal(SIGFPE, divided_by_zero);
	if (setjmp(start) == 0)
	{
		printf("7 / 0 = %d\n", 7 / zero);
	}
	else
	{
		puts("That cannot be done.");
	}
	return 0;
}
```

## 10. The small headers

### assert.h

`assert(expression)` does nothing if the expression is true. If not, it prints where the program is, and stops it:

	myprog.c, line 12: not so: count > 0
	Program stopped: abort()

`#define NDEBUG` before `#include <assert.h>` takes the checks out.

### errno.h

`errno` is the number of the last error. Nothing sets it back to 0, so do that before a call whose error you want to see.

| Name | Number | What `strerror` says | From |
| --- | --- | --- | --- |
| `ENOENT` | 2 | `File not found` | File functions |
| `EIO` | 5 | `Input or output error` | File functions |
| `ENOMEM` | 12 | `Not enough memory` | `malloc` and what uses it |
| `EINVAL` | 22 | `Bad argument` | `signal`, `raise` |
| `EDOM` | 33 | `Number out of range` | Nothing in the library |
| `ERANGE` | 34 | `Number out of range` | `strtol`, `strtod` and their like |

### float.h and limits.h

These have C89's names for the ranges of the types, such as `INT_MAX`, `CHAR_BIT`, `DBL_MAX` and `DBL_DIG`. Those for `long double`, and `LLONG_MAX` and its like, are not there.

### setjmp.h

`setjmp(place)` marks a place in the program, and gives 0. `longjmp(place, value)` goes back there from any function that was called from it, and `setjmp` then seems to give `value`, or 1 if that is 0. Variables of the function with `setjmp` that have changed since are only certain to be right if they are `volatile`.

`sigsetjmp` and `siglongjmp` are the same, for programs from Unix.

### stdarg.h

`va_list`, `va_start`, `va_arg`, `va_end` and `va_copy`, for functions with a varying number of arguments.

### stdbool.h, stddef.h and stdint.h

`stddef.h` has `size_t`, `ptrdiff_t`, `NULL` and `offsetof`. `stdint.h` has `int8_t`, `int16_t`, `int32_t`, `int64_t`, `intptr_t`, and the same with a `u` in front. Of their limits it has those of the 32 and 64-bit types, such as `INT32_MAX`. `stdbool.h` has `bool`, `true` and `false`.

### unistd.h

| Function | What it does |
| --- | --- |
| `unsigned int sleep(unsigned int seconds)` | Waits |
| `int usleep(unsigned int microseconds)` | Waits, in steps of a hundredth of a second: `usleep(1)` waits for up to 10,000 |
| `int getpid(void)` | Always 1 |

ESCAPE does not end a wait.

## 11. Differences between the co-processors

| | `arm2` | `m68k`, `m68kfpu` | `ns32016` | `pico2` | `pinative` | `amd64` |
| --- | --- | --- | --- | --- | --- | --- |
| A plain `char` | 0 to 255 | -128 to 127 | -128 to 127 | 0 to 255 | 0 to 255 | -128 to 127 |
| The first byte of an `int` in memory | Low | High | Low | Low | Low | Low |
| `SIGFPE` | No: 0 | Yes | Yes | See below | No: 0 | Yes |
| `SIGILL`, `SIGSEGV` | Yes | Yes | Yes | Yes | No | Yes |

- **For a `char` that must be negative**, write `signed char`. The result of `getchar` belongs in an `int`, or the test for `EOF` fails where a `char` cannot be negative.
- **Files with binary numbers** differ between the 68000 family and the others.
- **"No: 0"** means that a whole number divided by 0 gives 0, and the program goes on.
- **On a Pico 2** the ROM asks the CPU to stop for a division by 0, and `SIGFPE` should then work. The emulator does not do that and gives 0, so nobody has seen it work.
- **On `pinative`**, PiTubeDirect deals with exceptions itself: it stops until BREAK is pressed.
- **An `int` at an address that is not a multiple of 4** gives wrong values on an ARM2. An odd address stops a 68000 or 68010 with `SIGSEGV`. So do not turn a `char *` into an `int *`: use `memcpy`.
- **The ARM2's compiler** has two faults to know of. It cannot do variable-length arrays or `alloca`, and the build refuses them. It also makes every structure a multiple of 4 bytes.

### The 32016

`CPU=ns32016` is for Acorn's 32016 Second Processor, with its 32081 floating point unit and 1 MB of memory. It has this library, but no BASIC and no ROM of ours. The language, the functions and `mosapi.h` are the same.

**The program has the machine to itself.** The board's own ROM, Acorn's Pandora, is what loads it from the disc. The start-up code then takes over everything: the interrupts and other exceptions, the stacks and the Tube. While the program runs, nothing calls Pandora. When it ends, it gives the machine back, and Pandora's `*` prompt returns.

- **What our ROM does on the others is part of each program here**, and takes 12 KB of it, or 6 KB without a 32081. It is in memory below `&8000`.
- **A program started from another**, with `system`, replaces it, as on the other co-processors.
- **Memory** goes from `&8000` to about `&FF9BC`. The rest is Pandora's, and is kept as it was.
- **An `int` can be at any address**, but it is slower to reach at an odd one.
- **Infinity, what is not a number, and the very smallest numbers** work as on the others. The 32081 cannot do these itself, so software does, and that is much slower.
- **While a file is read or written, events wait.** The CPU is only just fast enough to keep up with a disc, so it does nothing else during that time.
- **It has run on a real BBC Master**, with the 32016 of an FPGA co-processor, but not on Acorn's own board.

**`CPU=ns32016soft` is for a 32016 without a 32081**, and is otherwise the same. The FPGA co-processor's 32016 needs it: that chip had no room for the arithmetic, so there most floating point instructions give 0. Software does the work instead, and gives the same results to the last bit, but the library's tests of arithmetic take about three times as long. These programs also run where there is a 32081, which they do not use. A program for `CPU=ns32016` checks when it starts, and stops with `Needs a 32081, or to be compiled with CPU=ns32016soft`.

## 12. Index

The number is that of the chapter.

**A:** [`abort`](#4-memory-numbers-and-the-program-stdlibh) 4, [`abs`](#4-memory-numbers-and-the-program-stdlibh) 4, [`acos`](#7-mathematics-mathh) 7, [`asctime`](#8-date-and-time-timeh) 8, [`asin`](#7-mathematics-mathh) 7, [`assert`](#10-the-small-headers) 10, [`atan`](#7-mathematics-mathh) 7, [`atan2`](#7-mathematics-mathh) 7, [`atexit`](#4-memory-numbers-and-the-program-stdlibh) 4, [`atof`](#4-memory-numbers-and-the-program-stdlibh) 4, [`atoi`](#4-memory-numbers-and-the-program-stdlibh) 4, [`atol`](#4-memory-numbers-and-the-program-stdlibh) 4

**B:** [`bsearch`](#4-memory-numbers-and-the-program-stdlibh) 4

**C:** [`calloc`](#4-memory-numbers-and-the-program-stdlibh) 4, [`ceil`](#7-mathematics-mathh) 7, [`clearerr`](#3-files-and-the-screen-stdioh) 3, [`clock`](#8-date-and-time-timeh) 8, [`copysign`](#7-mathematics-mathh) 7, [`cos`](#7-mathematics-mathh) 7, [`cosh`](#7-mathematics-mathh) 7, [`ctime`](#8-date-and-time-timeh) 8

**D:** [`difftime`](#8-date-and-time-timeh) 8, [`div`](#4-memory-numbers-and-the-program-stdlibh) 4

**E:** [`errno`](#10-the-small-headers) 10, [`exit`](#4-memory-numbers-and-the-program-stdlibh) 4, [`exp`](#7-mathematics-mathh) 7

**F:** [`fabs`](#7-mathematics-mathh) 7, [`fclose`](#3-files-and-the-screen-stdioh) 3, [`feof`](#3-files-and-the-screen-stdioh) 3, [`ferror`](#3-files-and-the-screen-stdioh) 3, [`fflush`](#3-files-and-the-screen-stdioh) 3, [`fgetc`](#3-files-and-the-screen-stdioh) 3, [`fgetpos`](#3-files-and-the-screen-stdioh) 3, [`fgets`](#3-files-and-the-screen-stdioh) 3, [`floor`](#7-mathematics-mathh) 7, [`fmod`](#7-mathematics-mathh) 7, [`fopen`](#3-files-and-the-screen-stdioh) 3, [`fprintf`](#3-files-and-the-screen-stdioh) 3, [`fputc`](#3-files-and-the-screen-stdioh) 3, [`fputs`](#3-files-and-the-screen-stdioh) 3, [`fread`](#3-files-and-the-screen-stdioh) 3, [`free`](#4-memory-numbers-and-the-program-stdlibh) 4, [`freopen`](#3-files-and-the-screen-stdioh) 3, [`frexp`](#7-mathematics-mathh) 7, [`fscanf`](#3-files-and-the-screen-stdioh) 3, [`fseek`](#3-files-and-the-screen-stdioh) 3, [`fsetpos`](#3-files-and-the-screen-stdioh) 3, [`ftell`](#3-files-and-the-screen-stdioh) 3, [`fwrite`](#3-files-and-the-screen-stdioh) 3

**G:** [`getc`](#3-files-and-the-screen-stdioh) 3, [`getchar`](#3-files-and-the-screen-stdioh) 3, [`getenv`](#4-memory-numbers-and-the-program-stdlibh) 4, [`getpid`](#10-the-small-headers) 10, [`gmtime`](#8-date-and-time-timeh) 8

**I:** [`isalnum`](#6-characters-ctypeh) 6, [`isalpha`](#6-characters-ctypeh) 6, [`iscntrl`](#6-characters-ctypeh) 6, [`isdigit`](#6-characters-ctypeh) 6, [`isfinite`](#7-mathematics-mathh) 7, [`isgraph`](#6-characters-ctypeh) 6, [`isinf`](#7-mathematics-mathh) 7, [`islower`](#6-characters-ctypeh) 6, [`isnan`](#7-mathematics-mathh) 7, [`isnormal`](#7-mathematics-mathh) 7, [`isprint`](#6-characters-ctypeh) 6, [`ispunct`](#6-characters-ctypeh) 6, [`isspace`](#6-characters-ctypeh) 6, [`isupper`](#6-characters-ctypeh) 6, [`isxdigit`](#6-characters-ctypeh) 6

**L:** [`labs`](#4-memory-numbers-and-the-program-stdlibh) 4, [`largest_free_block`](#4-memory-numbers-and-the-program-stdlibh) 4, [`ldexp`](#7-mathematics-mathh) 7, [`ldiv`](#4-memory-numbers-and-the-program-stdlibh) 4, [`localtime`](#8-date-and-time-timeh) 8, [`log`](#7-mathematics-mathh) 7, [`log10`](#7-mathematics-mathh) 7, [`longjmp`](#10-the-small-headers) 10

**M:** [`malloc`](#4-memory-numbers-and-the-program-stdlibh) 4, [`memchr`](#5-strings-stringh) 5, [`memcmp`](#5-strings-stringh) 5, [`memcpy`](#5-strings-stringh) 5, [`memmove`](#5-strings-stringh) 5, [`memset`](#5-strings-stringh) 5, [`mktime`](#8-date-and-time-timeh) 8, [`modf`](#7-mathematics-mathh) 7

**O:** [`offsetof`](#10-the-small-headers) 10

**P:** [`perror`](#3-files-and-the-screen-stdioh) 3, [`pow`](#7-mathematics-mathh) 7, [`printf`](#3-files-and-the-screen-stdioh) 3, [`putc`](#3-files-and-the-screen-stdioh) 3, [`putchar`](#3-files-and-the-screen-stdioh) 3, [`puts`](#3-files-and-the-screen-stdioh) 3

**Q:** [`qsort`](#4-memory-numbers-and-the-program-stdlibh) 4

**R:** [`raise`](#9-signals-signalh) 9, [`rand`](#4-memory-numbers-and-the-program-stdlibh) 4, [`realloc`](#4-memory-numbers-and-the-program-stdlibh) 4, [`remove`](#3-files-and-the-screen-stdioh) 3, [`rename`](#3-files-and-the-screen-stdioh) 3, [`rewind`](#3-files-and-the-screen-stdioh) 3

**S:** [`scalbn`](#7-mathematics-mathh) 7, [`scanf`](#3-files-and-the-screen-stdioh) 3, [`setbuf`](#3-files-and-the-screen-stdioh) 3, [`setjmp`](#10-the-small-headers) 10, [`setvbuf`](#3-files-and-the-screen-stdioh) 3, [`siglongjmp`](#10-the-small-headers) 10, [`signal`](#9-signals-signalh) 9, [`sigsetjmp`](#10-the-small-headers) 10, [`sin`](#7-mathematics-mathh) 7, [`sinh`](#7-mathematics-mathh) 7, [`sleep`](#10-the-small-headers) 10, [`snprintf`](#3-files-and-the-screen-stdioh) 3, [`sprintf`](#3-files-and-the-screen-stdioh) 3, [`sqrt`](#7-mathematics-mathh) 7, [`srand`](#4-memory-numbers-and-the-program-stdlibh) 4, [`sscanf`](#3-files-and-the-screen-stdioh) 3, [`stderr`](#3-files-and-the-screen-stdioh) 3, [`stdin`](#3-files-and-the-screen-stdioh) 3, [`stdout`](#3-files-and-the-screen-stdioh) 3, [`strcasecmp`](#5-strings-stringh) 5, [`strcat`](#5-strings-stringh) 5, [`strchr`](#5-strings-stringh) 5, [`strcmp`](#5-strings-stringh) 5, [`strcoll`](#5-strings-stringh) 5, [`strcpy`](#5-strings-stringh) 5, [`strcspn`](#5-strings-stringh) 5, [`strdup`](#5-strings-stringh) 5, [`strerror`](#5-strings-stringh) 5, [`strftime`](#8-date-and-time-timeh) 8, [`strlen`](#5-strings-stringh) 5, [`strncasecmp`](#5-strings-stringh) 5, [`strncat`](#5-strings-stringh) 5, [`strncmp`](#5-strings-stringh) 5, [`strncpy`](#5-strings-stringh) 5, [`strnlen`](#5-strings-stringh) 5, [`strpbrk`](#5-strings-stringh) 5, [`strrchr`](#5-strings-stringh) 5, [`strspn`](#5-strings-stringh) 5, [`strstr`](#5-strings-stringh) 5, [`strtod`](#4-memory-numbers-and-the-program-stdlibh) 4, [`strtok`](#5-strings-stringh) 5, [`strtol`](#4-memory-numbers-and-the-program-stdlibh) 4, [`strtoll`](#4-memory-numbers-and-the-program-stdlibh) 4, [`strtoul`](#4-memory-numbers-and-the-program-stdlibh) 4, [`strtoull`](#4-memory-numbers-and-the-program-stdlibh) 4, [`strxfrm`](#5-strings-stringh) 5, [`system`](#4-memory-numbers-and-the-program-stdlibh) 4

**T:** [`tan`](#7-mathematics-mathh) 7, [`tanh`](#7-mathematics-mathh) 7, [`time`](#8-date-and-time-timeh) 8, [`tmpfile`](#3-files-and-the-screen-stdioh) 3, [`tmpnam`](#3-files-and-the-screen-stdioh) 3, [`tolower`](#6-characters-ctypeh) 6, [`toupper`](#6-characters-ctypeh) 6, [`trunc`](#7-mathematics-mathh) 7

**U:** [`ungetc`](#3-files-and-the-screen-stdioh) 3, [`usleep`](#10-the-small-headers) 10

**V:** [`va_arg`](#10-the-small-headers) 10, [`va_copy`](#10-the-small-headers) 10, [`va_end`](#10-the-small-headers) 10, [`va_list`](#10-the-small-headers) 10, [`va_start`](#10-the-small-headers) 10, [`vfprintf`](#3-files-and-the-screen-stdioh) 3, [`vfscanf`](#3-files-and-the-screen-stdioh) 3, [`vprintf`](#3-files-and-the-screen-stdioh) 3, [`vscanf`](#3-files-and-the-screen-stdioh) 3, [`vsnprintf`](#3-files-and-the-screen-stdioh) 3, [`vsprintf`](#3-files-and-the-screen-stdioh) 3, [`vsscanf`](#3-files-and-the-screen-stdioh) 3

This library is tested by `tests/clib.c`, `tests/clibmath.c` and `tests/cstandard.c`, on every co-processor in the emulator. Its source is in `libc`, and that of the mathematics in `third_party/fdlibm`.
