# Why Brandy is so big

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

`BRANDY` for the ARM2 is 303,000 bytes (296 KB). Acorn's ARM BASIC 1.35, as PiTubeDirect holds it, is about 61 KB, and has an assembler that Brandy does not.

## Main points

1. **The largest cause found is how the program is written, not that it is in C.** Its largest part, array arithmetic, has a separate routine for each operator and each type. Written again in C as one routine, and built with the same compiler, it takes 13 KB instead of 48 KB.
2. **The repetition also hides faults.** Of 288 array sums tried, the original gets 52 wrong or stops with an error. The short version gets them all right.
3. **`HELP` is the next largest saving**: 28 KB, most of it text that could be on the disc.
4. **About 67 KB can go from the ARM2 version, and 73 KB from the Pi's**: from 296 KB to 229 KB, and from 265 KB to 192 KB. These builds were made and measured, but are trials, not finished work.
5. **What remains is still over three times the size of Acorn's.** Part is features that Acorn's does not have. How much of the rest is more repetition has not been measured.

## Where the bytes are

The ARM2 version. Sizes come from the compiler's output and the linker's map.

| Part | Bytes | Share |
| --- | ---: | ---: |
| Whole-array arithmetic: `a()=b()+c()`, `a()+=1`, `SUM`, matrix multiplication | 48,108 | 16% |
| Arithmetic on reals and 64-bit integers, `SIN`, `LOG`, powers | 33,220 | 11% |
| `HELP`: 22 KB of text, and the code to print it | 28,615 | 9% |
| Variables, strings, the stack, starting up | 26,623 | 9% |
| `FOR`, `PROC`, `CASE`, `DIM`, `SWAP` and other statements | 26,566 | 9% |
| Turning lines into tokens and back, `LIST`, loading and saving programs | 24,437 | 8% |
| Talking to the BBC: files, `SYS`, star commands, screen modes, `CALL` | 22,483 | 7% |
| Expressions, apart from arrays | 21,844 | 7% |
| Assignment, `+=` and the like | 15,960 | 5% |
| Error messages and reporting | 13,836 | 5% |
| The C library | 13,376 | 4% |
| `PRINT`, `INPUT`, graphics and sound statements | 12,338 | 4% |
| Functions: `MID$`, `INSTR`, `STR$`, `EVAL` and so on | 10,578 | 3% |
| Direct commands, such as `DELETE` and `RENUMBER` | 3,448 | 1% |
| Not accounted for | 1,568 | 1% |
| **Total** | **303,000** | |

## Why

### Every operation on arrays is written out for every pair of types

Brandy has four numeric types: 32-bit, 64-bit and byte integers, and reals. `+` with an array of 32-bit integers on its right has ten separate loops, for what can be on its left. There are 24 such functions, for six operators and four types, and another 32 for assignments such as `a()+=1`.

To see what this costs, those 56 functions were replaced with one loop that is told the operator and the types. The common sums, `+`, `-` and `*` on two 32-bit or two real operands, keep short loops of their own for speed. All of it is C.

| | Now | One routine |
| --- | ---: | ---: |
| Array arithmetic, ARM2 | 48,108 | 13,336 |
| `BRANDY`, ARM2 | 303,000 | 268,228 |
| `BRANDY`, Pi | 271,264 | 231,792 |
| Lines in `evaluate.c` and `assign.c` | 8,920 | About 6,500 |
| Array sums that are right, of 288 | 236 | 288 |

The sums were every pair of types, with an array on either side or both, for `+ - * / DIV MOD`. The right answers were worked out separately, in Python. Matrix Brandy 1.23.6 as published, on a PC, gave these faults among others:

- `2.5+a%()` stops with "The interpreter has gone wrong".
- `a%()+n%%` reads the 32-bit array as if it were 64-bit, and gives rubbish.
- `a%()/3` and `3/a%()` give errors.
- `a()^=2` and `b&()^=2` do `AND` instead of a power.

It is slower. These are times on the emulated ARM2, in hundredths of a second, for the same number of sums each way:

| Sum | Now | One routine |
| --- | ---: | ---: |
| `c%()=a%()+b%()` | 63 | 103 |
| `c%()=a%()*3` | 256 | 301 |
| `c()=a()+b()` | 53 | 70 |
| `c()=a()*b()` | 139 | 156 |
| `c()=a%()*b()` | 172 | 279 |
| `c%()+=1` | 31 | 83 |
| `c()+=2.5` | 38 | 57 |

### The same habit elsewhere

It is not only arrays. `SWAP` has the same choice between types written out three times. Two functions that turn text into numbers are nearly the same. In all, about 32 KB of the ARM2 program is in functions at least 75% alike to another, but that figure includes much of the array arithmetic.

### Text

`HELP` describes every keyword, and its text is not compressed. The error messages and the names of keywords are smaller, and are needed.

### Features that Acorn's BASIC does not have

Code used only for 64-bit integers is about 14 KB, and only for bytes about 10 KB. Both figures include array arithmetic.

### Libraries

The CPU cannot do real arithmetic, so the program brings its own. With a 68882 or a Pi's floating point unit most of that goes: the 68882 version is 34 KB smaller than the 68000's. The C library is 13 KB.

### The compiler

This is a small part. Two costs could be measured:

- Each function begins and ends with instructions that only a debugger needs: 7 KB.
- The six busiest files are compiled for speed: 4 KB. On the Pi, with a newer compiler, the same choice costs 20 KB.

Unused functions are only about 3 KB on the Pi, whose linker removes them. The ARM2's linker does not. Debugging code is already left out.

## What could be done

Measured sizes are of real builds. Estimates are marked.

| Change | ARM2 saves | Pi saves | What is lost |
| --- | ---: | ---: | --- |
| 1. Keep the text of `HELP` in a file on the disc | 28 KB | 27 KB | `HELP` needs that disc. A little new code |
| 2. Leave out the instructions for debuggers | 7 KB | None: it has none | Nothing known. It may also be a little faster |
| 3. Compile everything for size | 4 KB | 19 KB | Speed. The Pi can spare it, but the ARM2 cannot |
| **1 to 3 together, measured** | **39 KB** | **46 KB** | |
| 4. One routine for array arithmetic, as above | 34 KB | 39 KB | Speed in array sums, as above. Mends the faults |
| **1, 2 and 4 on the ARM2; 1, 3 and 4 on the Pi, measured together** | **67 KB** | **73 KB** | |
| 5. Leave out what a BBC cannot use: the mouse, `VOICE`, `TEMPO`, Raspberry Pi model names, the ARM2's unused functions | 5 KB, estimate | 3 KB, estimate | Nothing on a BBC |
| 6. Pack the file. It unpacks itself when it starts | 164 KB on disc | 140 KB on disc | Nothing in memory is saved. Under a second to unpack on a Pi, a few on the ARM2 (estimates) |
| 7. Thumb-2 code, on a Pi 2 or later only | | About 53 KB, from Brandy's own code | A separate program for the first Pi and Zero |

For 6, the sizes are from `gzip`. A packer simple enough for a small unpacker would do slightly worse, and the unpacker adds about 1 KB.

## Does the size matter?

- **On a DFS or MMFS disc, yes.** One side holds 200 KB, so Brandy cannot be on it. Packed, it can.
- **On a 1 MB 68000, somewhat.** Each 10 KB saved is 10 KB more for BASIC programs.
- **Loading from a floppy**, yes: the time is in proportion.
- **With 4 MB or a Pi, hardly.**

## What I suggest

1. **Change 4 first.** It saves the most, mends faults, and leaves less code to look after. The trial needs finishing: arrays of strings, errors and very large numbers have not been tested, and the sums should become one of the project's tests.
2. **Changes 1 and 2**, for every CPU they help. Speed does not suffer.
3. **Change 3 for the Pi only.**
4. **Look for the same repetition in the rest**, beginning with assignment, expressions and the statements, and measure each piece in the same way.
5. **Change 6**, which lets Brandy go on DFS and MMFS discs.

Whether all this reaches 128 KB is not known. It would mean removing about another 100 KB on the ARM2, so repetition would have to account for much of what is left.
