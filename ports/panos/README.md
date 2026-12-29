# Panos on our co-processors

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.

Panos is Acorn's operating system for the 32016 Second Processor. [drdpj has written it again in C](https://github.com/drdpj/panos).
Here that source is compiled, unchanged, for our co-processors, and uses the real BBC for its screen, keyboard, clock and discs.

**It has its own prompt and commands, and runs C programs that are compiled for the co-processor. That is on
`CPU=amd64`, `pinative`, `arm2`, `m68k`, `m68kfpu`, `ns32016` and `pico2`.** It uses only ADFS, as Panos always did, and is best with a hard disc. It has run on a
real BBC Master with an FPGA co-processor, whose 32016 needs `CPU=ns32016soft`. The others have not been tested outside Beebium. [How it was done, and what is left](../../docs/PANOS-PORT.md) has a document of its own.

## Using it

	make CPU=amd64 panos
	make CPU=amd64 run

Any of those CPUs will do in place of `amd64`. The first gets Panos's source from GitHub, and puts two files on `build/amd64/brandy.dat`: `PANOS`, and `!PError`, its error
messages, which it cannot start without. At the co-processor's `*` prompt:

	PANOS

Some things to try:

	dir
	save hello-text some text
	cat hello-text
	copy *-text store:*-text
	pc:dir pc:
	.help
	.quit

- A file `NAME-TYPE` is kept as `NAME` in the directory `_TYPE`, as Acorn's Panos did.
- `store:` is a disc in memory. `pc:` has the commands that are a part of Panos.
- `.quit` goes back to the `*` prompt.
- If the disc has a command file `!Panos`, Panos obeys it when it starts.

## C programs

	make CPU=amd64 panos-program SOURCE=examples/hello.c

This compiles a program and puts it on the disc as `_rif.HELLO`, which Panos calls `hello-rif`. At Panos's prompt:

	hello Simon

- **It is an ordinary program with our [C library](../../docs/C-LIBRARY.md).** Its files are Panos's, so `fopen` takes names such as
  `store:work` and `rawvdu:`. The rest of `mos_api` goes to the BBC.
- **The same file runs without Panos**, from the `*` prompt, if it is put on the disc under a plain name.
- **Panos's own procedures** are in [`panos.h`](library/panos.h), with Acorn's names: `LoadFile`, `BinaryTime`, `SetGlobalString`, `Invoke` and
  others. Those with an X in front, such as `XLoadFile`, end the program if they fail.
- **For programs written for Acorn's compiler**, `<stdio-h>` works as well as `<stdio.h>`, and `OPTIONS="-std=gnu89 -w"` allows C of
  that age. Acorn's own example `cerat`, from 1986, runs unchanged.
- `NAME=` and several files in `SOURCE` work as they do for `make program`.

[CambZ](https://github.com/rob-smallshire/cambz), which was written for Panos, needs no stand-in for it here:

	make CPU=amd64 panos-cambz

	cd games
	cambz advent

`make CPU=amd64 test-panos` types commands at it in Beebium, on a Master and a Model B, and checks what they print.

## What does not work

- **Acorn's own programs.** They are 32016 machine code, and will only ever run on a 32016. This does not have the loader for them even
  there, and none is planned.
- **Sending what a program prints to a file** with Panos's own arguments. Our C library's `stdout` is always the screen.
- **A program's result.** Panos is told that it worked unless it crashed or used `Stop`, whatever `main` returns.
- **Handlers for Panos's events and errors, and devices, in a program.** `mos->on_exception` does work.
- **ADFS drives above 3.** With a hard disc, a floppy is drive 4, so it cannot be reached. Panos's source has this limit.
- **Events other than Escape**, as our ROM does not pass them on. So the command `watch` shows no keys.
- **The BBC's memory.** Loading a file there, or saving one from it, is refused.
- **Where an error was signalled** is given as address 0. For a CPU exception the address is right, and in a program it is
  the one in the linker's map, `build/amd64/programs/NAME.low.map`.
- **Escape in `cat` and `type`** is only noticed when the whole file has been printed. Panos's own source does this. As without
  Panos, a C program that only prints must look at `*mos->escape_flag` itself.
- **Crashes on a Raspberry Pi.** PiTubeDirect stops at an exception until BREAK, so Panos cannot report one. Nor does an ARM
  stop at a division by 0: the answer is 0. A real Pico 2 should stop, but the emulated one does not.
- **A 32016 with little memory.** Panos takes about 200 KB for itself. With 640 KB all of CambZ's transcripts are right, but
  a program leaves too little to run another from inside it, which 1 MB allows. With 512 KB CambZ cannot load `advent`, and
  leaves out its undo in some games. With 256 KB Panos's own commands work, but
  there is no room for programs, and 128 KB is too little for Panos. If a board has a bank of 512 KB and one of 128,
  the larger must come first, or Acorn's ROM finds only 128. The 640 KB was a 1 MB board of which Panos was told to use less.
- **On a Pico 2, a program running another.** The first has 291 KB for itself and its data, which is enough for all of CambZ's
  transcripts, but leaves too little for a second.
- **Memory above 16 MB** is not used, as Panos's addresses have 24 bits. The Pico 2's memory is all above that, so there
  `addresses.h` lifts the limit.

## How it is made

| File | In place of |
| --- | --- |
| `start.c` | Panos's `system/system.c`, which starts everything |
| `machine.c` | Its `system/machine.c`, `system/clock.c` and `io`, which imitate a BBC |
| `filing.c` | Its `disc/adfs*.c` and `disc/fat*.c`, which read discs themselves |
| `running.c` | Its `cpu` and most of `programs`, which interpret 32016 code |
| `programs.c` | What would load that code: this loads ours |
| `addresses.h` | The limit of 24 bits in an address, for the Pico 2 |
| `unused.c` | Nothing: the linkers for the ARM2 and 32016 want what is mentioned in procedures that are never called |

A program can be loaded at any address. `make` links it for two, and
[`make_relocatable.py`](../../tools/make_relocatable.py) adds tables of what differs between them. So a program can also run another.

`panos.mk` has the rules, and says which of Panos's own files are used. They are fetched at a fixed commit. Changes to
them are offered to their owner, and none are kept here. We give out no copy of Panos: its design and messages are Acorn's.
