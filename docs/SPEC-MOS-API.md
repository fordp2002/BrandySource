# Specification 2: the MOS API

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Status: draft 2.** The MOS API is the set of C functions by which a program on the co-processor uses the BBC Micro. This document gives each call's arguments, results and errors, for people writing programs or porting the ROM. How a program gets the functions is in the [program interface](SPEC-PROGRAM-INTERFACE.md). The declarations are in [`include/mosapi.h`](../include/mosapi.h).

## 1. Rules for every call

- **Errors.** Every function that can fail returns `const mos_error *`: `NULL` if it worked, or the host's error. If it failed, the other results are undefined. The error stays valid until the next call that fails.
- **Late errors.** An error can be caused by `oswrch`, which returns nothing. The next call that can fail then returns it, and is not itself made.
- **One at a time.** The calls must not be used from an interrupt, or from two threads at once.
- **Strings** passed in end with `&0D` or `&00`.
- **Sizes.** `int` must have at least 32 bits. Bytes passed as `int` are 0 to 255.
- **Byte order.** The fields of `mos_file` and `mos_gbpb`, and OSARGS values, are ordinary C integers: the ROM puts them in the host's order. **The contents of an OSWORD block are bytes**, which the program must arrange itself, low byte first.
- **Addresses** given to the filing system are 32-bit. `&FFFF0000` and above are the host's own memory. Lower addresses are the co-processor's. On a 64-bit CPU all program memory must therefore lie below `&FFFF0000`.

```c
typedef struct
{
	unsigned char number;
	char message[255];	/* Ended by 0 */
} mos_error;
```

## 2. Screen, keyboard and commands

### `void oswrch(int c)`

Sends a character or VDU code to the host. It cannot fail, and does not wait for the host to act on it.

### `osrdch(int *c, int *escape)`

Waits for a key. `*escape` is 1 if Escape was pressed instead, and then the program must acknowledge it (section 3).

### `read_line(char *buffer, int max_length, int min_char, int max_char, int *length, int *escape)`

Reads a line with the host's editing, as OSWORD 0 does.

- `max_length` is 1 to 254. The buffer must hold one byte more.
- Characters outside `min_char` to `max_char` are refused.
- The line ends with `&0D`, which `*length` does not count.
- If `*escape` is 1, Escape was pressed and the buffer is undefined.

### `oscli(const char *command)`

Performs a `*` command, with or without the `*`. **If the command runs a program for this co-processor, that program replaces the caller, and the call never returns.** If the command brings a program for another processor, the call returns an error, but whatever was in memory where that program loaded has been overwritten.

## 3. OSBYTE, OSWORD and Escape

### `osbyte(int a, int *x, int *y, int *carry)`

| `a` | Results |
| --- | --- |
| Below 128 | `*x`. `*y` and `*carry` are unchanged. |
| 128 or more | `*x`, `*y`, and `*carry` as 0 or 1 |

An OSBYTE that the host does not know is not an error. In the test, number 100 returned X = 255.

| `a` | Note |
| --- | --- |
| 130 | Always gives `*x` = 0 and `*y` = 0 |
| 131, 132 | Give the *host's* memory limits. Use the program interface's `memory_start` and `memory_limit` for the co-processor's. |
| 142 | Starts a language ROM; as `oscli` for a command that runs a program |
| 157 | Returns no results. Errors come late, as for `oswrch`. |

### `osword(int a, void *block, int send_length, int receive_length)`

Sends `send_length` bytes of the block and then replaces its first `receive_length` bytes. Each length is 0 to 128, and the block must be big enough for the larger.

- `a` = 0 must be refused with an error: use `read_line`.
- For `a` of 128 or more, the first two bytes of the block are by convention the two lengths, themselves included.

| `a` | Use | Send | Receive |
| --- | --- | --- | --- |
| 1 | Read the clock | 0 | 5 |
| 2 | Set the clock | 5 | 0 |
| 3 | Read the interval timer | 0 | 5 |
| 4 | Set the interval timer | 5 | 0 |
| 5 | Read host memory | 4 | 5 |
| 6 | Write host memory | 5 | 0 |
| 7 | SOUND | 8 | 0 |
| 8 | ENVELOPE | 14 | 0 |
| 9 | Read a pixel | 4 | 5 |
| 10 | Read a character's shape | 1 | 9 |
| 11 | Read the palette | 1 | 5 |
| 12 | Set the palette | 5 | 0 |
| 13 | Read the last two graphics positions | 0 | 8 |
| 14 | Read the date and time | 8 | 25 |
| 15 | Set the date and time | 25 | 1 |
| 16 to 20 | Econet | 16, 13, 0, 8, 128 | 13, 13, 128, 8, 128 |
| 21 to 127 | Others | 16 | 16 |

These are PiTubeDirect's lengths. Acorn's 6502 client differs in numbers 5 (it sends 2), 14 (1 and 24), 15 (32 and 0), 16 (receives 1) and 19 (4 and 4).

### Escape

`*escape_flag` is not 0 while an Escape waits to be acknowledged. It changes at any time. A program that runs for long must look at it often.

To acknowledge Escape, a program must call `osbyte` with `a` = 126. Until then calls that read keys go on reporting Escape.

## 4. Files

### `osfind(int mode, const char *name, int *handle)`

| `mode` | Action |
| --- | --- |
| `&00` | Closes `*handle`, or all files if it is 0. `name` is ignored. |
| `&40` | Opens a file for reading |
| `&80` | Creates a file, or empties an old one, and opens it for writing |
| `&C0` | Opens a file for reading and writing |

**A file that is not there is not an error for `&40` and `&C0`: `*handle` is 0.**

### `osbget(int handle, int *byte, int *eof)`

Reads a byte. At the end of the file `*eof` is 1 and `*byte` is undefined. Reading again after that is an error.

### `osbput(int handle, int byte)`

Writes a byte.

### `osgbpb(int a, mos_gbpb *block, int *eof)`

Reads or writes a block of an open file, or reads names from the disc.

| `a` | Action |
| --- | --- |
| 1 | Writes, at `pointer` |
| 2 | Writes, from the present position |
| 3 | Reads, at `pointer` |
| 4 | Reads, from the present position |
| 5 to 8 | Reads the disc's title, the current directory, the library or file names. The format depends on the filing system. |

On return `count` is the number of bytes *not* transferred, `address` and `pointer` have moved on past those that were, and `*eof` is 1 if `count` is not 0. For example, asking for 9 bytes of a 5-byte file leaves `count` as 4.

### `osargs(int *a, int handle, unsigned int *value)`

| `*a` | `handle` | Action |
| --- | --- | --- |
| 0 | A file | Reads the position |
| 1 | A file | Sets the position |
| 2 | A file | Reads the length |
| 3 | A file | Sets the length, on filing systems that can |
| 255 | A file | Writes out what is in memory for it |
| 0 | 0 | `*a` becomes the filing system's number; ADFS is 8 |
| 255 | 0 | Writes out what is in memory for all files |

To find whether a file is at its end, use `osbyte` 127 with the handle in `*x`: `*x` is then not 0 at the end.

### `osfile(int *a, const char *name, mos_file *file)`

| `*a` | Action | Uses |
| --- | --- | --- |
| 0 | Saves memory as a file | All fields; `start` and `end` are the memory to save |
| 1 | Sets the addresses and attributes | `load`, `exec`, `end` |
| 2 | Sets the load address | `load` |
| 3 | Sets the execution address | `exec` |
| 4 | Sets the attributes | `end` |
| 5 | Reads the details | |
| 6 | Deletes the file | |
| 255 | Loads the file | `load`, `exec` |

- On return `*a` is 0 if nothing was found, 1 for a file and 2 for a directory. Filing systems may use other values.
- For 5 and 255, on return `load`, `exec`, `start` (the length) and `end` (the attributes) are the file's own.
- For 255, if the low byte of `exec` is 0 the file loads at `load`; otherwise it loads at its own address.
- **Nothing checks that a file fits.** Read its length with 5 before loading it.
- With 5 and 6 a missing file is not an error: `*a` is 0. With 255 it is error 214.

## 5. Errors seen

These came from ADFS, the same on a Master 128 and a Model B. Other filing systems use most of the same numbers, with their own words.

| Call | Cause | Number | Message |
| --- | --- | --- | --- |
| `oscli` | Unknown command | 254 | `Bad command` |
| `osfile` 255 | No such file | 214 | `Not found` |
| `osbget` | Reading past the end a second time | 223 | `EOF on channel 57` |
| `osbput` | File open only for reading | 193 | `Not open for update on channel 57` |
| `osbget`, `osargs`, `osfind` 0 | Not an open file | 222 | `Channel on channel 99` |

Any filing system call can also fail because of the disc itself: full, protected, damaged or absent. A program must be ready for an error from every call that returns one.

The ROM itself makes three errors, all with number 254: `Bad command` for OSWORD 0, `Not a program for this co-processor`, and `Program needs a newer co-processor ROM`.

## 6. Left out, and why

- **Events.** No program needs them yet, and calling a program from an interrupt differs on every CPU.
- **The mouse.** The Model B's operating system has no call for it.
- **OSNEWL and OSASCI.** `oswrch` with 13 and 10 does the same.

## 7. Checks

The tests `api` and `model_b_api` run a C program, `tests/api.c`, that makes most of these calls and compares the results with this document, on a Master 128 and a Model B. `files`, `machine`, `disc` and `programs` use the calls through Brandy.

Not tested directly: a late error from `oswrch`, `osargs` 3 and 255, `osgbpb` 5 to 8, `osfile` 1 to 4, and any filing system but ADFS.
