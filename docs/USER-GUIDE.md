# BrandySource user guide

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.*

BrandySource gives a BBC Micro a modern BBC BASIC, running on a co-processor (a *second processor*) on the Tube. The BASIC is [Matrix Brandy](https://github.com/stardot/MatrixBrandy), much changed. The BBC is its screen, keyboard and discs, and the co-processor does the calculation.

This guide is for people who want to use it, bring programs to it, or write their own. You need to know a BBC Micro and BASIC a little. The chapters on assembler and C expect that you have used those before.

1. [Choosing a co-processor](#1-choosing-a-co-processor)
2. [Installing](#2-installing)
3. [Starting the BBC and Brandy](#3-starting-the-bbc-and-brandy)
4. [Using Brandy](#4-using-brandy)
5. [Bringing files to and from the BBC](#5-bringing-files-to-and-from-the-bbc)
6. [Converting BBC BASIC programs](#6-converting-bbc-basic-programs)
7. [Writing assembler](#7-writing-assembler)
8. [Writing C programs](#8-writing-c-programs)
9. [When something goes wrong](#9-when-something-goes-wrong)

## 1. Choosing a co-processor

There is a version of Brandy for each of these. All of them run in the [Beebium](https://github.com/rob-smallshire/beebium) emulator, on a PC with Linux.

| `CPU=` | Co-processor | Free for BASIC | Good for |
| --- | --- | --- | --- |
| `arm2` | ARM2. This is the one you get if you do not choose | 3.4 MB | A machine like an early Archimedes |
| `m68k` | 68000, 68010, 68020 or 68030 | 3.3 MB | Trying chips and speeds of the time |
| `m68kfpu` | 68030 with a 68882 floating point unit | 3.4 MB | Fast arithmetic on a chip of the time |
| `pico2` | Raspberry Pi Pico 2 | 280 KB | Trying the Pico 2 version. It has not run on a real Pico yet |
| `pinative` | Raspberry Pi with PiTubeDirect | 187 MB | A real BBC Micro |
| `amd64` | The PC's own processor, not emulated | 60 MB | The most speed. It needs an x86-64 PC and permission to use `/dev/kvm` |

**With a real BBC Micro**, the only choice today is `pinative`, with a Raspberry Pi and PiTubeDirect. It passes the tests on an emulated Pi, but nobody has yet tried it on a real one. [Brandy on PiTubeDirect](PITUBEDIRECT.md) has the steps.

**Acorn's 32016 Second Processor** is for C only: `CPU=ns32016` has the C library, but no BASIC. Chapter 8 says [how to use it](#the-32016).

The rest of this guide uses the 68000 in its examples. For another co-processor, change `CPU=m68k`. For the ARM2 you can leave it out.

## 2. Installing

There are no ready-made downloads: you build BrandySource from its source. It has been built on Ubuntu 26.04. Allow 7 GB of disc space, most of it for compilers and other projects' source, and an internet connection.

1. **Install the tools.** On Ubuntu:

		sudo apt install git make patch perl curl wget gpgv xz-utils g++ clang python3 python3-venv

2. **Install Beebium 0.27.0**, both `beebium-client` and `beebium-server`. They are on [its releases page](https://github.com/rob-smallshire/beebium/releases). Only 0.27.0 has been tried. It must be in `/opt/beebium`, which is where its packages put it.

3. **Get BrandySource and what it is made from.** The other projects go in `working`, beside `BrandySource`:

		git clone https://github.com/fordp2002/BrandySource.git
		cd BrandySource
		make fetch

4. **For the 68000 family only, build its compiler.** This is once only, and takes a while, as it is the whole of GCC:

		tools/build_gcc_m68k.sh ../working

	The 32016 has a compiler of its own, for C programs only. It takes a few minutes:

		tools/build_gcc_ns32k.sh ../working

5. **Build the parts for Beebium**, once:

		make setup

6. **Build Brandy, and start a BBC with it:**

		make CPU=m68k run

If a window opens with a BBC that says `Universal CoPro 68000`, all is well.

## 3. Starting the BBC and Brandy

`make CPU=m68k run` starts a Master 128 with the co-processor and a hard disc that has Brandy on it. The BBC shows:

	Universal CoPro 68000 3968K

	Acorn ADFS

	BASIC

	*

The word `BASIC` is the name of the BBC's own language ROM, which cannot run on this co-processor. The `*` is the co-processor's prompt. You can type any operating system command there, such as `CAT`.

**Type `BRANDY`:**

	*BRANDY

	BrandySource BASIC VI for 68000
	23 Dec 2026
	Based on Matrix Brandy 1.23.6

	Starting with 3454976 bytes free

	>

It takes a few seconds to load. `QUIT` goes back to the `*` prompt, and BREAK starts the co-processor again.

- **`BRANDY FILE` runs a BASIC program and then ends.** It goes back to the `*` prompt, not to BASIC.
- **To start a program by itself**, put these two lines in a file called `!BOOT`, and type `*EXEC !BOOT`:

		*BRANDY
		CHAIN "MYPROG"

### Choices when starting

| Add to `make run` | Effect |
| --- | --- |
| `CPU=...` | Which co-processor: see chapter 1 |
| `MODEL=68010`, `68020` or `68030` | Another of the 68000 family, with `CPU=m68k` |
| `CLOCK=20` | The speed in MHz, for the 68000 family: 8, 10, 12.5, 16, 16.67, 20, 25, 33.33, 40 or 50, up to the fastest that the chip was sold in |
| `HOST=b` | A Model B with the Graphics Extension ROM, not a Master 128 |

So `make CPU=m68k MODEL=68020 CLOCK=33.33 run` is the fastest 68020.

## 4. Using Brandy

Brandy is used like any BBC BASIC: type a line with a number to add it to the program, and one without to have it done at once. `LIST`, `RUN`, `NEW`, `OLD`, `SAVE`, `LOAD`, `CHAIN`, `RENUMBER` and `DELETE` do what they always did. Every `*` command goes to the BBC.

**It is the BASIC of the later Archimedes**, BASIC VI. If you know only the BBC Micro's BASIC, these are new:

- `WHILE ... ENDWHILE`, `CASE ... OF ... ENDCASE`, and `IF ... THEN` over several lines with `ENDIF`;
- `LOCAL ERROR`, `DIM ... LOCAL`, and `RETURN` parameters, which let a procedure change its caller's variables;
- `+=` and `-=`, and arithmetic on whole arrays, such as `a()=b()*2`;
- `CIRCLE`, `ELLIPSE`, `RECTANGLE`, `LINE` and `FILL`;
- `WAIT 100` to wait for a second.

`HELP "WHILE"` explains a keyword.

**Good to know**

- **CAPS LOCK is on** when a BBC starts. Turn it off for variables in lower case, which avoid many troubles (chapter 6).
- **The screen has the BBC's modes and eight colours**, and the BBC draws everything. A Model B needs the Graphics Extension ROM for circles and fills.
- **The language is described** in the *BBC BASIC Reference Manual* for the Archimedes. The project's [README](../README.md#what-does-not-work) lists what does not work: `EDIT`, the mouse, networking and a few more.

## 5. Bringing files to and from the BBC

The hard disc is a file on the PC: `build/m68k/brandy.dat`, with `brandy.dsc` beside it. Each `CPU=` has its own.

- **What you save stays**, also when you build Brandy again. Only files with the names of those that `make` puts there are replaced.
- **Close the emulator before anything on the PC changes the disc**, which includes `make`.
- **Copy both files** now and then, if your programs matter to you.

### From the PC to the BBC

`tools/make_adfs.py` adds files to the disc and keeps the rest:

	python3 tools/make_adfs.py build/m68k/brandy.dat myprog.bas,MYPROG

After the comma is the name on the BBC, of 1 to 10 characters. For a file that is not BASIC you can add its load and execution addresses, in hexadecimal: `picture.bin,PICTURE,FFFF3000`.

**A BASIC program can be an ordinary text file.** Write it in any editor on the PC, with or without line numbers. Without them, Brandy says `Line numbers added to program` when it loads it.

### From an old floppy disc

`tools/run.py` starts the BBC with a floppy as well, from a disc image such as an `.ssd` or `.adl` file:

	CPU=m68k build/venv/bin/python tools/run.py build/m68k/brandy.dat --machine build/master.beebium-machine --floppy OLD.ssd

In Brandy, this copies a program from a DFS disc to the hard disc:

	*DISC
	LOAD "OLDPROG"
	*ADFS
	SAVE "OLDPROG"

An ADFS floppy is drive 4, so its files have names such as `:4.$.OLDPROG`.

## 6. Converting BBC BASIC programs

**Many programs need no change.** `LOAD` reads what BASIC II and BASIC IV save. A program that uses only BASIC, with `PRINT`, `PLOT`, `VDU`, `SOUND`, `INKEY`, files and `*FX`, usually just runs.

**Trouble comes from programs that know what machine they are on.** On a co-processor the program's memory and the BBC's are two different memories, and the processor is not a 6502. Anything that would fail on Acorn's 6502 second processor fails here, and so does all 6502 machine code.

> **Keep the original.** Brandy saves programs as text, which Acorn's BASIC cannot load. Save the converted one under another name. [To take one back](#taking-a-program-back-to-acorns-basic) is possible.

### What to look for

Search the program for each of these:

| Look for | Trouble | What to do |
| --- | --- | --- |
| `[` and `]` | There is no assembler: `Unsupported Basic V/VI feature found` | See [Machine code](#machine-code) below |
| `CALL` or `USR` with its own code | It is 6502 code | The same |
| `CALL` or `USR` from `&FFE0` to `&FFF7` | None: the operating system's usual calls work | Leave it |
| `?&`, `!&` and `$&` with a fixed address | It reads or changes the wrong memory, **and gives no error** | See [The BBC's memory](#the-bbcs-memory) |
| `PAGE=`, `HIMEM=` and `LOMEM=` | `Value of PAGE must lie in the Basic workspace` | Take them out. There is plenty of memory |
| `*LOAD` with an address below `&8000`, such as `*LOAD PIC 3000` | It overwrites the co-processor's own ROM workspace, which can stop everything | For the screen put `FFFF` in front: `*LOAD PIC FFFF3000`. For data use `DIM` |
| `*SAVE` of the screen | It saves the co-processor's memory | The same: `*SAVE PIC FFFF3000 FFFF8000` |
| `FOR T=1 TO 1000:NEXT` as a delay | It is over at once | `WAIT 50` waits half a second |
| Capital names such as `TEMPO` or `SYSTEM` | `Cannot find variable`, `Syntax error` and others | See [Names that are now keywords](#names-that-are-now-keywords) |

### The BBC's memory

`?&7C00=65` should put an `A` on a mode 7 screen. Here it changes a byte of the co-processor's memory, and nothing appears. These procedures reach the BBC's own memory:

```basic
 1000 DEF PROCpoke(where%,n%)
 1010 !block%=where% OR &FFFF0000:block%?4=n%
 1020 A%=6:X%=block%:Y%=block% DIV 256:CALL &FFF1
 1030 ENDPROC
 1040 DEF FNpeek(where%)
 1050 !block%=where% OR &FFFF0000
 1060 A%=5:X%=block%:Y%=block% DIV 256:CALL &FFF1
 1070 =block%?4
```

Put `DIM block% 5` at the start of the program. Then `?&7C00=65` becomes `PROCpoke(&7C00,65)`, and `PRINT ?&7C00` becomes `PRINT FNpeek(&7C00)`. They work in Acorn's BASIC too.

Often there is a better way:

| Old | Better |
| --- | --- |
| Poking the screen | `PRINT TAB(x,y)`, `VDU` or `PLOT` |
| `?&FE00=1:?&FE01=0` and other 6845 registers | `VDU 23,0,register,value,0;0;0;` |
| The user port, at `&FE60` to `&FE6F` | `*FX 151,96,255` writes 255 to `&FE60`, and `FNbyteY(150,&60)` reads it: see below |
| `?&70` to `?&8F` to hold values | Ordinary variables. If machine code shared them, see below |
| A `!` or `?` list at a fixed address | `DIM list% 1000`, then `list%?n%` |

OSBYTE 150 and 151 read and write the BBC's hardware from `&FE00`, 148 and 149 from `&FD00`, and 146 and 147 from `&FC00`. X is the rest of the address.

An OSBYTE gives its answer in X or in Y, and the BBC's manuals say which. These functions fetch each:

```basic
 1080 DEF FNbyteX(A%,X%):LOCAL Y%:=(USR(&FFF4) AND &FF00) DIV &100
 1090 DEF FNbyteY(A%,X%):LOCAL Y%:=(USR(&FFF4) AND &FF0000) DIV &10000
```

`FNbyteX(135,0)` is the character under the cursor, and `FNbyteY(135,0)` the screen mode.

### Machine code

Find out what the machine code was for. Usually it is one of these:

- **Speed.** First try the same thing in BASIC. Even the 68000 at 8 MHz runs BASIC faster than a BBC's own, and the ARM2 runs it about 14 times as fast.
- **An operating system call.** Replace it with `*FX`, `OSCLI`, `VDU`, or `CALL` with `A%`, `X%` and `Y%` as above.
- **Something at an exact moment**, such as a split screen, an interrupt or an event. That has to run in the BBC itself, and cannot be converted to the co-processor.
- **Something you still need in machine code.** Write it again for the co-processor's processor: chapter 7.

### Names that are now keywords

BASIC II allowed any name that did not start with one of its keywords. BASIC VI has more keywords. A program loads without complaint, but `TEMPO=7` then means `TEMPO` followed by nonsense.

**Only names that start with a keyword in capitals are affected.** The cure is to change them to lower case: `tempo` is always safe. Look for names that are, or begin with, one of these:

> `APPEND`, `ARGC`, `BEAT`, `BY`, `CASE`, `CIRCLE`, `CRUNCH`, `EDIT`, `ELLIPSE`, `EXIT`, `FILL`, `INSTALL`, `LIBRARY`, `MOUSE`, `OF`, `OTHERWISE`, `OVERLAY`, `POINT`, `RECTANGLE`, `STEREO`, `SUM`, `SWAP`, `SYS`, `TEMPO`, `TEXTLOAD`, `TEXTSAVE`, `TINT`, `VOICE`, `WHEN`, `WHILE`

`BYTE%` is one of them, as it begins with `BY`. Other new keywords, such as `QUIT` and `WAIT`, spoil only a variable with exactly that name: `WAITING` works.

### Numbers

- **Real numbers have 8 bytes, not 5**, so they are more exact, but the last digits differ. `FOR X=0 TO 1 STEP 0.1` goes round 11 times here. A test such as `IF X=0.3` may no longer be true: use `IF ABS(X-0.3)<1E-6`.
- **`|` takes 8 bytes of memory.** Change a `DIM` or a step of 5 to 8. Files written with `PRINT#` are not affected.
- **`2147483647+1` is 2147483648**, not an error or a negative number.
- **Some error numbers are different**, which matters to programs that test `ERR`. [The comparison](COMPARISON.md#where-brandy-differs-from-both-of-acorns) has a list.
- **`INKEY(-256)` gives 77**, which is Brandy's, not the BBC's number.

### Steps

1. Copy the program to the hard disc (chapter 5), and `LOAD` it.
2. `LIST` it, and look for everything in the table above.
3. `SAVE` it under another name.
4. `RUN` it. Deal with each error, and `SAVE` again.
5. Compare it with the original, if you can, on a BBC without the co-processor.

### Taking a program back to Acorn's BASIC

In Brandy, make a text copy that the BBC can type in for itself:

	*SPOOL BACK
	LIST
	*SPOOL

Then, in Acorn's BASIC:

	NEW
	*EXEC BACK
	SAVE "OLDPROG"

It says `Syntax error` twice, for the first and last lines of the file. That does no harm. New keywords and statements will not work there, of course.

## 7. Writing assembler

**BASIC here has no assembler**, so `[` does not work. You write the code in a file on the PC, the PC's assembler turns it into machine code, and the BBC loads it. There are two kinds:

- **A routine for `CALL` or `USR`**, which helps a BASIC program: `make code`.
- **A whole program**, which you start with a `*` command: `make program`.

Both commands put the result on the hard disc, so close the emulator first. `examples` has all the files used here.

### A routine for BASIC

`examples/upper-m68k.s` changes a string to capitals. The heart of it is:

```
	move.l	(%a3), %a0
	move.l	(%a0), %a1		| The string
	moveq	#0, %d1
	move.b	4(%a0), %d1		| Its length
	bra	next
again:
	move.b	(%a1)+, %d0
	...
next:
	dbra	%d1, again
	tst.l	%d0			| Clears V: there is no error
	rts
```

1. **Build it.** `NAME` is its name on the BBC:

		make CPU=m68k code SOURCE=examples/upper-m68k.s NAME=UPPER

2. **Start the BBC and Brandy**, and use it. This is `examples/upper.bas`:

	```basic
	DIM code% 200
	OSCLI "LOAD UPPER "+STR$~code%
	a$="Hello from the BBC Micro"
	CALL code%,a$
	PRINT a$
	```

It prints `HELLO FROM THE BBC MICRO`. There is an `upper` for `arm2`, `pico2`, `pinative` and `amd64` as well.

### The rules

`CALL` and `USR` are like those of the Archimedes:

| | ARM | 68000 family |
| --- | --- | --- |
| `A%` to `H%` | R0 to R7 | D0 to D7 |
| The table of operating system calls | R8 | A2 |
| The parameter list, last parameter first | R9 | A3 |
| The number of parameters | R10 | A4 |
| A buffer of 256 bytes | R11 | A5 |
| What `USR` gives back | R0 | D0 |
| To return | `MOVS PC, R14` on the ARM2, `BX R14` on others | `RTS` |

- **The code must work wherever it is loaded.** `make code` keeps only the instructions, for no particular address. So use relative branches and addresses (`BSR` and `LEA name(%pc)` on the 68000, `BL` and `ADR` on the ARM), and keep any data beside the code.
- **The overflow flag, V, means an error.** Clear it before you return, or BASIC may report an error that never was. `TST.L D0` does it on the 68000, `MOVS PC, R14` on the ARM2, and `CMP R0, R0` on later ARMs.
- **The code can change every register** except the stack pointer.
- **Strings are limited to 255 characters**, and 64-bit integers cannot be parameters.
- **Syntax.** The ARM2's assembler is of Acorn's kind: labels at the start of the line, `;` for comments, `AREA` and `END`. The others are GNU's: a colon after labels, `%` before a 68000's registers, and `|`, `@` or `#` for comments.

[The program interface](SPEC-PROGRAM-INTERFACE.md#7-call-and-usr-in-basic) has all of it: every type of parameter, reporting errors, and x86-64.

**Short routines can go in the BASIC program itself**, as numbers in `DATA`. `tests/call.bas` does this for five processors. For this 68000 routine, which doubles an integer:

```basic
DIM code% 20
FOR I%=0 TO 6 STEP 2:READ n%:code%?I%=n% DIV 256:code%?(I%+1)=n% AND 255:NEXT
DATA &2053,&2010,&D190,&4E75
x%=21:CALL code%,x%:PRINT x%
```

### Calling the operating system

On the 68000 family, use `TRAP #12` with the call's number in A0. The numbers are those of Acorn's SWIs: 0 writes a character, 2 writes a string, 6 is `OS_Byte`.

```
	move.w	#6, %a0			| OS_Byte
	move.l	#19, %d0		| Wait for the start of the next picture
	trap	#12
```

Elsewhere, call a function from the table. On an ARM, `OSWRCH` is 24 bytes into it, which prints the character in R0:

```
	MOV	R0, #42
	MOV	R14, R15
	LDR	R15, [R8, #24]
```

These functions follow the rules of C, so save R14 first, and expect R0 to R3 and R12 to change. On a Pico 2 use `BLX`, as `tests/call.bas` does.

### A whole program

`examples/greet-m68k.s` is one. The start-up code of the C library sets up the stack and calls your `main`, and going back from it ends the program:

	make CPU=m68k program SOURCE=examples/greet-m68k.s NAME=GREET

Then type `GREET` at the `*` prompt. `examples/greet-arm2.s` does the same for the ARM2, by way of the table.

## 8. Writing C programs

`examples/hello.c` is a first program:

```c
#include <math.h>
#include <stdio.h>
#include "mosapi.h"

extern const mos_api *mos;	/* The calls to the BBC's operating system */

int main(int argc, char *argv[])
{
	mos->oswrch(22);	/* As VDU 22,3 does: MODE 3 */
	mos->oswrch(3);
	printf("Hello, %s\n", argc > 1 ? argv[1] : "world");
	printf("The square root of 2 is %.10f\n", sqrt(2));
	return 0;
}
```

1. **Close the emulator, and build it:**

		make CPU=m68k program SOURCE=examples/hello.c

	That compiles it and puts it on the hard disc as `HELLO`. Add `NAME=...` for another name. For a program in several files, give them all: `SOURCE="game.c screen.c sound.s"`.

2. **Start the BBC**, with `make CPU=m68k run`, and type `HELLO Simon` at the `*` prompt.

**The same source works on every co-processor.** Only `CPU=` changes. A program built for one will not run on another: the ROM says `Not a program for this co-processor`.

### The library

It has nearly all of standard C, C89, and a few functions from later standards. **[The C library manual](C-LIBRARY.md)** describes every function. In short:

| Header | What is there |
| --- | --- |
| `stdio.h` | Files, and the `printf` and `scanf` families. Files are the BBC's, through its filing system, and `stdin` is the keyboard |
| `stdlib.h` | `malloc` and its family, `qsort`, `rand`, `strtol`, `strtod`, and `system`, which does a `*` command |
| `string.h`, `ctype.h` | The usual functions |
| `math.h` | The usual functions, for `double` |
| `time.h` | The date and time, from a Master's clock, and `clock`, which counts hundredths of a second |
| `signal.h`, `setjmp.h`, `assert.h`, `unistd.h` | `signal` for ESCAPE and for failures, `setjmp`, `assert` and `sleep` |

What may surprise you:

- **`getchar` waits for RETURN**, as `stdin` is read a line at a time. For one key use `mos->osrdch`. ESCAPE is the end of the file.
- **`\n` starts a new line on the screen, but files are not changed.** BBC text files often end their lines with a carriage return, 13, which `fgets` does not take as the end of a line. The manual has [a function that does](C-LIBRARY.md#text-files-of-the-bbc).
- **`int`, `long` and pointers have 32 bits**, and `long long` has 64.
- **On the ARM2, use no variable-length arrays or `alloca`.** Its compiler gets them wrong, so the build refuses them.
- **Capitals.** With CAPS LOCK on, what is typed after the command arrives in capitals.
- **Memory.** A program starts at `&8000` (`&20004000` on a Pico 2) and has everything up to `mos->memory_limit`. A sixteenth of it, or 48 KB if that is more, is for the stack. Starting a program replaces the one that was there, Brandy included.

### The 32016

Acorn's 32016 Second Processor has the same library, but no BASIC. Build its compiler once (chapter 2, step 4), and then a program as for any other:

	make CPU=ns32016 program SOURCE=examples/hello.c
	make CPU=ns32016 run

The BBC starts with `Pandora 32000`, which is the board's own ROM. Type `HELLO Simon` at its `*` prompt. Pandora only loads the program, which then runs without it and has the whole machine. The prompt returns when the program ends. For an FPGA co-processor, whose 32016 has no floating point unit, use `CPU=ns32016soft` instead. The manual has [the details and the limits](C-LIBRARY.md#the-32016).

### Using the BBC

`mos` points to a table of functions, one for each operating system call. `include/mosapi.h` declares them.

| Function | Use |
| --- | --- |
| `oswrch(c)` | A character or VDU code |
| `osrdch`, `read_line` | A key, or a line |
| `oscli("...")` | A `*` command. If that starts a program, it does not come back |
| `osbyte`, `osword` | As in the BBC's own manuals |
| `osfile`, `osfind`, `osbget`, `osbput`, `osargs`, `osgbpb` | Files, if `stdio.h` is not enough |

**Every call that can fail gives back `NULL`, or a pointer to the error:**

```c
const mos_error *error = mos->oscli("NOSUCH");
if (error != NULL)
{
	printf("Error %d: %s\n", error->number, error->message);
}
```

**ESCAPE does nothing unless the program is reading `stdin` or looks for it.** One that can run for long should check, and must tell the BBC when it has seen it:

```c
if (*mos->escape_flag)
{
	int x = 0, y = 0, carry = 0;
	mos->osbyte(126, &x, &y, &carry);
	/* Stop what you were doing */
}
```

`examples/lines.c` does this. It prints a text file with line numbers: try `LINES CALL` at the `*` prompt, for one of the test programs on the disc.

[The MOS API](SPEC-MOS-API.md) describes every call, and [the program interface](SPEC-PROGRAM-INTERFACE.md) how a program is started, for those who want to use a compiler or linker of their own.

### An example: bringing an old C program across

[CambZ](https://github.com/rob-smallshire/cambz) plays text adventures such as Infocom's. It is about twenty files of C, written for Panos, the operating system of Acorn's 32016 co-processor. It now runs on all of ours without a change to its own files. These are the steps that took, in an order that will do for other programs.

To see the result first:

	make CPU=m68k cambz
	make CPU=m68k MODEL=68030 run

Then type `DIR GAMES` and `CAMBZ ADVENT` at the `*` prompt. [Its own page](../ports/cambz/README.md) says more about playing.

**1. Get the source, not the program.** The CambZ that you can download ready to run is 32016 machine code, which no other CPU can obey. Its C source can be compiled for any of them. Read its licence too. Part of CambZ has none stated, so our repository has no copy of it: `make cambz` fetches it from GitHub.

**2. Compile it as it is.** Old C needs some options to be accepted, and to mean what it did when it was written:

| Option | Why CambZ needs it |
| --- | --- |
| `-std=gnu89` | It is in the C of the 1980s, with `main ( argc,argv )` and the types on the lines below |
| `-funsigned-char` | It expects a `char` to be 0 to 255 |
| `-w` | No warnings, as there would be hundreds about its style |

`make program` has no way to give options, so CambZ has rules of its own in the `Makefile`. Look for `CAMBZ` there, and copy them for a program like it.

**3. See what is missing.** Link it, and the linker names each function that nobody has. For CambZ there were seven:

| Missing | What it is |
| --- | --- |
| `OSByte` | Panos's name for OSBYTE |
| `LoadFile`, `SaveFile`, `GetFileInformation` | Whole files, which the BBC does with OSFILE |
| `BinaryTime` | The time, in hundredths of a second |
| `getchar`, `ungetc` | Standard C that our library did not have then. It has them now, so only five would be missing today |

The linker also said that `stack_base` was there twice, as CambZ and our library each have a variable of that name.

**4. Write the missing functions.** They are in [`ports/cambz/panos.c`](../ports/cambz/panos.c), with the names and arguments that CambZ uses, and `mos` does the work. This is the clock:

```c
int BinaryTime(struct binary_time *now)
{
	now->low = clock();
	now->high = 0;
	return 0;
}
```

**5. Look for what links but behaves differently.** The linker cannot tell you about these, so read the parts of the source that use the screen, the keyboard and files. CambZ had three:

- **The screen.** It writes VDU codes to a file called `rawvdu:`, which only Panos has. Our `stdio.h` would also put a carriage return before each 10. So `fopen`, `putc` and the others go through functions in `panos.c`, which send that one file straight to `mos->oswrch`.
- **File names.** Panos keeps the file `advent-pic` as `advent` in the directory `_pic`. `panos.c` changes the names in the same way.
- **ESCAPE.** CambZ takes the carry flag from OSBYTE 129 to mean ESCAPE, but the BBC also sets it when no key was pressed in time. `panos.c` sets it only for ESCAPE.

**6. Change names without touching the source.** The compiler's option `-include` reads a file of ours, [`ports/cambz/panos.h`](../ports/cambz/panos.h), before each of CambZ's. It has lines such as these:

```c
#define fopen vdu_fopen			/* Ours, which knows about rawvdu: */
#define stack_base cz_stack_base	/* No longer the same name as our library's */
```

**7. Put it on the disc with its files.** `tools/make_adfs.py` takes a name with a directory, such as `GAMES.ADVENT`:

	python3 tools/make_adfs.py build/m68k/brandy.dat zork1.z3,GAMES.ZORK1

Close the emulator first. CambZ's title pictures are made on the PC, by `ports/cambz/make_games.py`.

**8. Test it against known results.** CambZ comes with lists of commands and the output that each should give. On the BBC, `*SPOOL` copied the output to a file, to compare on the PC. After that, play it, as such a test does not cover the screen or the keys.

**9. Try the other CPUs.** All was well on the 68000 family and the PC's own CPU, but not at first on two others:

- **On the ARM2, some games stopped with errors.** CambZ lays a structure of 14 bytes over the game's data, and the ARM2's compiler makes every structure a multiple of 4 bytes. The option `-mstructure-size-boundary=8` stops that.
- **On the Pico 2, it printed nonsense.** The address on the disc was wrong: programs there do not start at `&8000`. In the `Makefile`, use `$(PROGRAM_BASE)` and `$(DISC_ADDRESS)`, never a number.

### The same program without Panos

Steps 3 to 6 stand in for the system that a program was written for. The other way is to give the program a screen and keyboard
of its own that call the BBC directly. [Our fork of CambZ](https://github.com/fordp2002/cambz/tree/master/bare) does that, and nothing stands in for Panos.
The same source passes the same 30 checks on all seven of our co-processors, in the emulator.

**1. Look for the program's own way to be moved.** CambZ comes from an interpreter that ran on many computers. Its `machine.h`
gives each thing that depends on the computer a name, such as `PUT_CHAR`, and a default for any that is not defined
already. CambZ also has a build for a modern PC, chosen by defining `HOST`, which takes files from the standard C library, and so from ours.

**2. Define those names in one header.** The compiler reads `bare/bare.h` before each file, again with `-include`:

```c
#define HOST				/* Leave Panos out */
#define PUT_CHAR bare_putchar
#define GET_CH bare_get_ch
```

**3. Write the routines behind them.** They are in `bare/bare.c`, and make only three of the BBC's calls: `oswrch` for the screen, `osbyte`
for the keyboard, and `osfile` to load a picture in one go. The time is the C library's `clock()`.

**4. Put the BBC back as it was.** The program changes what ESCAPE, the cursor keys and the function keys do. It keeps the old settings that
OSBYTE gives back, and a function given to `atexit()` restores them.

**5. Leave the CPU out of it.** Nothing in the source asks which CPU it is for. `CPU=` chooses the compiler and our library, which deal
with the rest.

To build it, get the fork and give it the full path of BrandySource:

	git clone https://github.com/fordp2002/cambz
	make -C cambz/bare BRANDYSOURCE=/home/me/BrandySource CPU=m68k disc

The disc is `cambz/build/bare/m68k/cambz.dat`. [The fork's own page](https://github.com/fordp2002/cambz/blob/master/bare/README.md) says how to play and test it.

Which way is better? Standing in for the old system leaves the source untouched, so its author's later versions need no work. A screen and keyboard of
its own suit a program that already keeps those apart, and leave less code between it and the BBC.

## 9. When something goes wrong

| What you see | Why, and what to do |
| --- | --- |
| `Bad command` for `BRANDY` | The BBC is looking at another disc or directory. Type `*ADFS`, then `*DIR $` |
| `Not a program for this co-processor` | The file was built for another `CPU=`, or is a 6502 program |
| `Unsupported Basic V/VI feature found` | `[`, `EDIT` or something else that Brandy here does not have |
| `Cannot find variable` in an old program | Perhaps a name that is now a keyword: see chapter 6 |
| `Bad program` in Acorn's BASIC | The program was saved by Brandy: see [Taking a program back](#taking-a-program-back-to-acorns-basic) |
| `Machine code cannot be at that address` | A `CALL` to a 6502 routine's address, or to one that is not a multiple of 4 |
| `Needs a 68020 or 68030 with a 68882` | Brandy was built with `CPU=m68kfpu`, and the co-processor has no 68882 |
| `the fastest 68000 was 20 MHz` | `CLOCK=` is more than that chip was sold in |
| Nothing works any more | Press BREAK, then type `BRANDY`. The program in memory is lost |

If you find a fault in Brandy or in this guide, please [open an issue](https://github.com/fordp2002/BrandySource/issues) with the program, what you expected, what happened, and which `CPU=` it was.
