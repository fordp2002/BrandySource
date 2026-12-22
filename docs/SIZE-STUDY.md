# Why Brandy is so big

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

`BRANDY` for the ARM2 was 303,000 bytes (296 KB) when this study began. It is now 207,348 (202 KB). Acorn's ARM BASIC 1.35, as PiTubeDirect holds it, is about 61 KB, and has an assembler that Brandy does not.

## Main points

1. **The largest cause found is how the program is written, not that it is in C.** Its largest part, array arithmetic, had a separate routine for each operator and each type. Written again in C as one set of routines, and built with the same compiler, it makes Brandy 37 KB smaller on the ARM2 and 41 KB smaller on the Pi.
2. **The repetition also hid faults.** Of 288 array sums tried, the original gets 52 wrong or stops with an error. Now all are right.
3. **The text of `HELP` was the next largest saving**: 28 KB. It is now in a file on the disc.
4. **Smaller repeated patterns saved 5 to 8 KB more**, depending on the CPU, **smaller tables 8 to 11 KB, and assignment and parameters 7 to 11 KB**.
5. **It is still over three times the size of Acorn's**, and little of that is repetition now. Most of what is left is a great many different functions, some for features that Acorn's does not have.

## Where the bytes are

The ARM2 version, before array arithmetic was rewritten and the text of `HELP` was moved. Sizes come from the compiler's output and the linker's map.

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

### Every operation on arrays was written out for every pair of types

Brandy has four numeric types: 32-bit, 64-bit and byte integers, and reals. `+` with an array of 32-bit integers on its right had ten separate loops, for what can be on its left. There were 24 such functions, for six operators and four types, 32 more for assignments such as `a()+=1`, and four for `a()=b()`.

Now one function takes a number or an array from BASIC's stack, and another does the arithmetic, told the operator and the types. `+`, `-` and `*` on two 32-bit or two real operands have short loops of their own, for speed. All of it is C.

| | Before | After |
| --- | ---: | ---: |
| `BRANDY`, ARM2 | 303,000 | 265,200 |
| `BRANDY`, 68000 | 266,372 | 236,576 |
| `BRANDY`, 68030 and 68882 | 231,668 | 203,880 |
| `BRANDY`, Pi | 271,264 | 229,696 |
| Lines in `evaluate.c` and `assign.c` | 8,920 | 6,060 |
| Array sums that are right, of 288 | 236 | 288 |

The sums were every pair of types, with an array on either side or both, for `+ - * / DIV MOD`. The right answers were worked out separately, in Python. Matrix Brandy 1.23.6 as published, on a PC, gave these faults among others:

- `2.5+a%()`, `a()+(b()*2)` and `a()=2` stop with "The interpreter has gone wrong".
- `a%()+n%%` reads the 32-bit array as if it were 64-bit, and gives rubbish.
- `a%()/3` and `3/a%()` give errors, and `a%()+b%()+c%()` is refused.
- `a()^=2` and `b&()^=2` do `AND` instead of a power.

`tests/arrays.py` now tests these and more: 623 cases, with strings, errors and the limits of each type.

One thing is stricter. Storing a 64-bit number that is too large in an array of 32-bit integers is now an error, as it is for a single variable. It used to store the wrong number.

Array sums are slower. These are times on the emulated ARM2, in hundredths of a second, for the same number of sums each way:

| Sum | Before | After |
| --- | ---: | ---: |
| `c%()=a%()+b%()` | 63 | 75 |
| `c%()=a%()*3` | 256 | 327 |
| `c()=a()+b()` | 53 | 63 |
| `c()=a()*b()` | 139 | 148 |
| `c()=a%()*b()` | 172 | 268 |
| `c%()+=1` | 31 | 39 |
| `c()+=2.5` | 38 | 39 |

### The same habit elsewhere

It is not only arrays. `SWAP` has the same choice between types written out three times. Two functions that turn text into numbers are nearly the same. In all, about 32 KB of the ARM2 program is in functions at least 75% alike to another, but that figure is from before the rewrite and includes much of the array arithmetic.

Later, with the array arithmetic gone, a search of the Pi's machine code found about 10 KB in functions at least 70% alike, and patterns repeated inside other functions. These have been dealt with:

| Pattern | Now |
| --- | --- |
| Over 850 calls of `error`, each followed by code for carrying on, though only about 20 can | The compiler is told that `error` never returns. `warning` is for the others |
| 102 checks for a comma, bracket or other character that has to be next | One function |
| 18 functions that compare two values | One for numbers and one for strings. The quick way for two values of the same type stays in each |
| 24 calls of the MOS, each with its own check for an error | One function |

| | Before | After | Saved |
| --- | ---: | ---: | ---: |
| ARM2 | 238,036 | 232,864 | 5,172 |
| 68000 | 212,108 | 205,616 | 6,492 |
| 68030 and 68882 | 179,400 | 173,004 | 6,396 |
| amd64 | 194,480 | 186,288 | 8,192 |
| Pi | 196,160 | 189,648 | 6,512 |

On the ARM2 the speed is the same, except that comparing a whole number with a real one takes about 6% longer in a loop. About 9 KB of the Pi's version was then still in functions that are alike. Most of the rest was found in assignment and parameters, below, in functions that do the same thing but do not look alike in machine code.

### Tables

Brandy finds what to do for a token, an operator or a type of variable in tables. Most were lists of 4-byte addresses or numbers, with few different values. In the table for operators, only 68 of the 378 entries were different.

| Table | Now |
| --- | --- |
| The functions for statements, factors, operators and variables | One byte for each entry, which is a position in a short list of functions. On the ARM2 and amd64, which have the busiest files compiled for speed, they are still addresses |
| Fetching a factor, in 45 places | One function |
| The functions for `=`, `+=` and the like | Only the types of variable that can be assigned to |
| Keywords. Every name was also in lists for `LIST` and for loading Acorn's programs | Each entry of the main table is 12 bytes, not 20. The other lists hold one byte for each name |
| Error messages: 16 bytes each on most machines, besides the text | Two bytes. The text is found by counting through the messages |
| Operator priorities, lengths of tokens, types of parameters | One byte for each entry |

| | Before | After | Saved |
| --- | ---: | ---: | ---: |
| ARM2 | 226,712 | 217,800 | 8,912 |
| 68000 | 205,628 | 195,000 | 10,628 |
| 68030 and 68882 | 173,012 | 162,576 | 10,436 |
| amd64 | 186,288 | 178,320 | 7,968 |
| Pi | 189,648 | 178,640 | 11,008 |
| Pico 2 | 141,768 | 130,936 | 10,832 |

A position in a list takes one more step than an address. In ten short tests of speed, the Pico 2 is up to 6% slower and the 68000 up to 7%. With positions the ARM2 was up to 15% slower, so it keeps the addresses, at a cost of 2,452 bytes, and is up to 4% slower. The Pi's speed was not measured.

### Assignment, parameters and strings

`=`, `+=`, `-=`, `AND=`, `OR=`, `EOR=`, `MOD=`, `DIV=` and `^=` had a separate function for each kind of variable: 64 in all. Parameters, `LOCAL` and `RETURN` had others for each kind. Now there is one function for numbers, one for strings, and one each to save, set and restore a variable.

`LEFT$(` and `RIGHT$(` share one function, as do `OPENIN`, `OPENOUT` and `OPENUP`. The graphics statements share one that reads two coordinates.

| | Before | After | Saved |
| --- | ---: | ---: | ---: |
| ARM2 | 217,800 | 207,348 | 10,452 |
| 68000 | 195,000 | 185,276 | 9,724 |
| 68030 and 68882 | 162,576 | 153,604 | 8,972 |
| amd64 | 178,320 | 167,536 | 10,784 |
| Pi | 178,640 | 168,464 | 10,176 |
| Pico 2 | 130,936 | 123,472 | 7,464 |

The same ten tests of speed are at most 1% slower on the ARM2, 2% on the 68000 and 4% on the Pico 2. `+=` is quicker on the first two.

Here too the repetition hid faults, which [the comparison](COMPARISON.md) lists. The test `assign` tries every operator on every kind of variable, and every kind of parameter.

### Text

`HELP` describes every keyword. Its text was part of the program, which also had code to compare the keyword with each of 164 in turn. The text is now in the file `BHELP`, 21 KB, and a short function finds the entry. The error messages and the names of keywords are smaller, and are needed.

### Features that Acorn's BASIC does not have

Before the rewrite, code used only for 64-bit integers was about 14 KB, and only for bytes about 10 KB. Both figures include array arithmetic.

### Libraries

The CPU cannot do real arithmetic, so the program brings its own. With a 68882 or a Pi's floating point unit most of that goes: the 68882 version is 34 KB smaller than the 68000's. The C library is 13 KB.

### The compiler

This is a small part. Two costs could be measured:

- Each function began and ended with instructions that only a debugger needs: 7 KB. They are now left out.
- The six busiest files are compiled for speed: 4 KB. On the Pi, with a newer compiler, the same choice cost 8 KB, so it is no longer made there.

Unused functions are only about 3 KB on the Pi, whose linker removes them. The ARM2's linker does not. Debugging code is already left out.

## What could be done

Measured sizes are of real builds. Estimates are marked.

| Change | ARM2 saves | Pi saves | What is lost |
| --- | ---: | ---: | --- |
| **Done:** one set of routines for array arithmetic | 37 KB | 41 KB | Some speed in array sums, as above |
| **Done:** the text of `HELP` in a file on the disc | 28 KB | 26 KB | `HELP` needs that disc |
| **Done:** the smaller patterns | 5 KB | 6 KB | Nothing but a little speed when comparing different types |
| **Done:** smaller tables | 9 KB | 11 KB | A little speed, as above |
| **Done:** assignment, parameters and strings | 10 KB | 10 KB | Very little speed, as above |
| 1. Leave out the instructions for debuggers. **Done** | 6 KB | None: it has none | Nothing. Most tests of speed are 3 to 8% quicker |
| 2. Compile everything for size. **Done for the Pi** | 4 KB | 8 KB | Speed: very little on the Pi, but the ARM2 cannot spare it |
| 3. Leave out what a BBC cannot use: the mouse, `VOICE`, `TEMPO`, Raspberry Pi model names, the ARM2's unused functions | 5 KB, estimate | 3 KB, estimate | Nothing on a BBC |
| 4. Pack the file. It unpacks itself when it starts | 122 KB on disc | 97 KB on disc | Nothing in memory is saved. Under a second to unpack on a Pi, a few on the ARM2 (estimates) |
| 5. Thumb-2 code, on a Pi 2 or later only | | About 53 KB before the rewrite | A separate program for the first Pi and Zero |

For 4, the sizes are from `gzip`. A packer simple enough for a small unpacker would do slightly worse, and the unpacker adds about 1 KB.

## Does the size matter?

- **On a DFS or MMFS disc, yes.** One side of 80 tracks holds 204,288 bytes. The Pi's version fits, with about 35 KB left on that side. The ARM2's is 3 KB too big. Packed, there is room for `BHELP` and programs too. None of this has been tried.
- **On a 1 MB 68000, somewhat.** Each 10 KB saved is 10 KB more for BASIC programs.
- **Loading from a floppy**, yes: the time is in proportion.
- **With 4 MB or a Pi, hardly.**

## A machine with little memory

The Raspberry Pi Pico 2 has 520 KB of RAM and no more, and 256 KB of it should be free for BASIC programs. For its ARM processor (a Cortex-M33, with Thumb-2 code), Brandy's file is 123,472 bytes, 7,600 under 128 KB, and it has 7 KB of variables besides. It leaves 280 KB free. So far it runs only in an emulator: see [the plan](PLAN-PICO2.md).

What Brandy takes besides its code matters as much. If there is less than 1 MB:

| | 1 MB or more | Less |
| --- | ---: | ---: |
| Work area, for the longest string | 64 KB | 16 KB |
| Kept for open files, `INSTALL`ed libraries and so on | 64 KB | 24 KB |
| Stack | A sixteenth of memory | The same, but at least 48 KB |

So a string there can have 16,384 characters, not 65,536. A longer line in a file gives error 19, "Character string is too long". These too were changed, on every machine:

- `OSCLI` takes memory for the length of its command. It took 64 KB each time.
- Brandy now looks at how much stack is left before each call of an `FN`. It used to count the calls, which allowed none at all with 512 KB. A call takes from under 200 bytes to about 500.

The test `small_memory` runs Brandy with 512 KB. The ARM2's version then leaves about 180 KB free, and the 68000's about 202 KB.

## Compiling Brandy as one unit

A compiler that sees the whole program at once can leave out more. Measured for the Pi, with `FAST_FLAGS=-O2` for the six busiest files compiled for speed and `UNIT=yes` for one unit:

| Pi version | Bytes |
| --- | ---: |
| The six busiest files compiled for speed, as before | 204,576 |
| **All compiled for size, as now** | 196,160 |
| One unit, busiest files for speed | 219,984 |
| One unit, all for size | 191,760 |

These are from before the smaller patterns were dealt with. The last passes every test for both Pis. In the emulator, compiling for size made six short tests of speed at most 9% slower, and most of them no slower. A real Pi has not been tried. For the Pico 2, one unit saves only about 3.5 KB. It is an option for the Pi, and off.

## What I suggest

1. **Change 1**, for the ARM2. Done.
2. **Change 2 for the Pi only.** Done.
3. **Look for the same repetition in the rest.** Done. What is left is small, or is where speed matters most, such as comparing numbers.
4. **Change 4**, which lets Brandy go on DFS and MMFS discs.

This will not reach 128 KB on the ARM2. That would mean removing about another 75 KB, and there is not that much repetition left. It would need whole features to go.
