# BrandySource: the Universal CoPro

The Universal CoPro is a co-processor for the BBC Micro, written in portable C, for any CPU with a C compiler and enough
memory. The BBC is its screen, keyboard and discs. It has three parts:

- **A CoPro ROM**, which starts the co-processor, gives the `*` prompt and loads programs.
- **A C library**, so that a program in C can be compiled for any of the co-processors without being changed for each.
- **BBC BASIC**, which is [Matrix Brandy](https://github.com/stardot/MatrixBrandy) with the BBC in place of its own screen and files.

It runs on seven kinds of co-processor so far: ARM2, the 68000 family with and without a floating point unit, Acorn's 32016,
a Raspberry Pi with PiTubeDirect, a Raspberry Pi Pico 2, and the PC's own CPU. The 68000 was chosen as a demonstration, because it
was never a mainstream co-processor for the BBC, so everything it runs had to come from here. The 32016 has the C library but no BASIC, and
PiTubeDirect has a ROM of its own. All seven can also run [Panos](docs/PANOS-PORT.md), Acorn's operating system for the 32016, and C programs under it.

All of this runs today in the [Beebium](https://github.com/rob-smallshire/beebium) emulator. None of it has been tested outside Beebium yet.

**[The user guide](docs/USER-GUIDE.md)** covers installing and using it, converting BBC BASIC programs, and writing assembler and C for the co-processor. **[The C library manual](docs/C-LIBRARY.md)** describes every function that a C program can use. **[What's next](docs/WHATS-NEXT.md)** lists what could be done after this.

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.

## One source, every co-processor

C code can be built for any of the large co-processors without being changed for each. The proof is
[CambZ](https://github.com/rob-smallshire/cambz), Robert Smallshire's Z-machine interpreter: about 11,000 lines, most of them
written in 1987 to 1992, which he brought to Panos on the 32016. [A fork of it](https://github.com/fordp2002/cambz/tree/bare-metal)
runs with our C library and no other operating system. Its source is the same for all seven, and nothing in it asks
which CPU it is for:

| Co-processor | `CPU=` | Checks passed | Program in bytes |
|---|---|---|---|
| Acorn's 32016 with a 32081 | `ns32016` | 30 of 30 | 56,320 |
| 68000 | `m68k` | 30 of 30 | 43,064 |
| 68030 with a 68882 | `m68kfpu` | 30 of 30 | 42,604 |
| ARM2 | `arm2` | 30 of 30 | 82,256 |
| Raspberry Pi with PiTubeDirect | `pinative` | 30 of 30 | 50,736 |
| Raspberry Pi Pico 2 | `pico2` | 30 of 30 | 31,680 |
| The PC's own CPU | `amd64` | 30 of 30 | 39,200 |

The checks are seven transcripts of games and of tests of a Z-machine, compared with those CambZ expects, and three games played from the
keyboard, with pictures, saved games and timed keys. They have not been tested outside Beebium yet.

What differs between the CPUs, such as the order of bytes, alignment and where a program is loaded, is dealt with by the
compilers and by our library and build files. For the fork, CambZ was given a screen, keyboard and clock of its own in place
of Panos's, once for all the CPUs. `make cambz` here builds the original with no change at all, and
[stands in for Panos](ports/cambz/README.md) instead. Its transcripts are right on all seven too.

## Building and running

On Linux you need git, make, patch, Perl, Python 3 with `venv`, g++, and clang or another C compiler.
To test or run it you also need Beebium 0.27.0 installed in `/opt/beebium`.

	make fetch     once: gets and builds what BrandySource is made from
	make -j8       build/arm2/copro.rom (16 KB, about 5 KB used) and build/arm2/BRANDY (202 KB)
	make setup     once: Beebium's ARM with multiply, a 68000, the others' plug-ins, and Beebium's Python package
	make test      the tests, in Beebium
	make test-68000   the 68000 plug-in; needs the compiler from tools/build_gcc_m68k.sh
	make test-amd64   the co-processor that is the PC's own CPU
	make test-pi   what is special to PiTubeDirect
	make test-pico2   the Pico 2's Tube chip, which is software, and BREAK
	make compare   Brandy on each CPU against Acorn's BASIC IV and ARM BASIC; needs that compiler too
	make program SOURCE=file.c   a program of your own, in C or assembler, for the co-processor
	make code SOURCE=file.s      machine code of your own, for CALL
	make panos     Panos, Acorn's operating system for the 32016, written again in C: see ports/panos/README.md
	make cambz     CambZ, which plays text adventures, with 13 games: see ports/cambz/README.md
	make run       a Master 128 to use: type *BRANDY

For the 68000, build its compiler once with `tools/build_gcc_m68k.sh ../working`, then add `CPU=m68k`,
as in `make CPU=m68k run`. Its files are in `build/m68k`. `make compare` always runs them all.
Add `MODEL=68010`, `MODEL=68020` or `MODEL=68030` as well for one of those, which run the same programs.
`CPU=m68kfpu` is Brandy for a 68030 with a 68882 floating point unit, both at 50 MHz, as in `make CPU=m68kfpu run`.

`CLOCK=` chooses the speed of any of these, as in `make CPU=m68k CLOCK=20 run`. The speeds are those the chips were sold in,
and 16 MHz, which is about that of the FPGA board. A CPU can have any up to its fastest:

| CPU | Speeds in MHz | If not given |
|---|---|---|
| 68000 | 8, 10, 12.5, 16, 16.67, 20 | 8 |
| 68010 | 8, 10, 12.5, 16, 16.67 | 8 |
| 68020 | 8, 10, 12.5, 16, 16.67, 20, 25, 33.33 | 16 |
| 68030 | 8, 10, 12.5, 16, 16.67, 20, 25, 33.33, 40, 50 | 50 |

A 68020 was sold from 12.5 MHz up and a 68030 from 16.67. In Beebium's own settings the same choice is called Clock.

`CPU=amd64` is a trial of the PC's own CPU as the co-processor, not emulated, as in `make CPU=amd64 run`. It needs an
x86-64 PC whose Linux lets you use `/dev/kvm`. [Its document](docs/PLAN-AMD64.md) says how it works and what its limits are.

`CPU=pinative` is for a real co-processor: [PiTubeDirect](https://github.com/hoglet67/PiTubeDirect)'s Native ARM, on a
Raspberry Pi joined to a BBC. It needs no change to PiTubeDirect. It passes the tests on an emulated Pi, but has not been
tried on a real one yet. [How to use it](docs/PITUBEDIRECT.md) is in its own document. `make CPU=pinative run` tries it without a Pi.

`CPU=pico2` is for a Raspberry Pi Pico 2 joined to an FPGA that runs BeebFPGA. It passes the tests in the emulator, as in
`make CPU=pico2 run`, but the part for a real Pico is still to be written. [The plan](docs/PLAN-PICO2.md) says what comes next.

`CPU=ns32016` is for C programs on Acorn's 32016 Second Processor. There is no Brandy for it and no ROM of ours: Acorn's Pandora
loads a program, which then runs on the bare machine. Build its compiler once with `tools/build_gcc_ns32k.sh ../working`. Then
`make CPU=ns32016 program SOURCE=file.c`, `cambz`, `test` and `run` work as for the others. It passes the library's tests in the
emulator. `CPU=ns32016soft` is the same without floating point instructions, for the 32016 of an FPGA co-processor, and has run on a real
BBC Master with one. Acorn's own board has not been tried. [The manual](docs/C-LIBRARY.md#the-32016) says what is different.

`make fetch` puts its clones in `../working`, beside this directory. For another version of Beebium
give `BEEBIUM_VERSION=...`; only 0.27.0 has been tried.

`make run HOST=b` gives a Model B instead, with Acornsoft's Graphics Extension ROM 1.20, which comes
with Beebium. The ROM needs `*GXR` and then BREAK before it does anything, and this is done for you,
but CTRL-BREAK turns it off again. To be without it, run `tools/run.py` yourself with `--no-gxr`.

Brandy and the test programs are on an ADFS hard disc, `build/arm2/brandy.dat`, which is there as soon as
the machine starts. What you save goes on it too, and stays when a new Brandy is put on it, except
for files with the same names as those that `make` puts there. Stop the emulator before you build,
and copy the file and `build/arm2/brandy.dsc` if you want to be sure of your programs. `build/master.beebium-machine`
is the Master itself, whose battery-backed settings are kept from one run to the next.

To use a floppy disc as well, as drive 4:

	build/venv/bin/python tools/run.py build/arm2/brandy.dat --machine build/master.beebium-machine --floppy FILE

The text of BASIC's `HELP` command is in a file of its own, `BHELP`, which `make` puts on the disc with
Brandy. `HELP "MODE"` looks for it in the current directory and then in `$`. Everything else works without it.
[Why Brandy is so big](docs/SIZE-STUDY.md) has a study of its own.

The program uses the ARM2's multiply instructions. Beebium's ARM is an ARM1 without them, so
`make setup` builds its plug-in again with a setting that adds them. Loading Brandy takes
about four seconds.

## What is where

| Directory | Contents |
|---|---|
| `rom` | The CoPro ROM: the Tube protocol, the MOS calls and a `*` prompt |
| `include/mosapi.h` | The calls the ROM offers to programs |
| `libc` | A small C library over those calls: standard C, without locales and wide characters |
| `arch` | What is only for one CPU: start-up and interrupt code, addresses, arithmetic and how to build. `arch/arm2`, `arch/m68k` for the 68000, `arch/m68kfpu` for one of its family with a 68882, `arch/pinative` for PiTubeDirect, `arch/pico2` for a Raspberry Pi Pico 2, `arch/ns32016` for Acorn's 32016, `arch/ns32016soft` for one without a 32081, and `arch/amd64` for the PC's own CPU |
| `beebium/tube-68000` | A 68000, 68010, 68020 or 68030 co-processor for Beebium, with a 68882 if you like. The CPU is [Moira](https://github.com/dirkwhoffmann/Moira) |
| `beebium/tube-amd64` | A co-processor for Beebium that is the PC's own CPU, through Linux's KVM |
| `beebium/tube-pi` | A Raspberry Pi as a co-processor for Beebium, which runs PiTubeDirect's own software |
| `beebium/tube-pico2` | A Raspberry Pi Pico 2 as a co-processor for Beebium, which runs our ROM with its own Tube chip |
| `brandy` | Stands in for the RISC OS calls that Brandy makes |
| `patches` | Our changes to Matrix Brandy and to Beebium's ARM |
| `docs` | The user guide, the C library manual, the three specifications (Tube client, MOS API, program interface), how Panos was brought here, the compiler trial, the survey of Matrix Brandy, what the reference projects tell us, and how Brandy compares with Acorn's BASICs |
| `examples` | Small programs in C and assembler, which the user guide explains |
| `ports` | What other people's programs need to run on the co-processors: CambZ, and Panos |
| `tools`, `tests` | Making discs, running Beebium, and the tests |

## What does not work

- `EDIT`, `OSCLI ... TO`, networking, the mouse, and `VDU` as a function.
- On a Model B, circles, ellipses, flood fills and copied rectangles, unless it has the Graphics
  Extension ROM turned on when Brandy starts. Without it, filled rectangles are two triangles, so with `GCOL 3` they show a diagonal.
- Colours: there are only the BBC's eight, so `COLOUR` and `GCOL` with red, green and blue take the
  nearest that the screen has. `TINT` does nothing.
- Real numbers in memory through `|` take 8 bytes, as in Acorn's BASIC VI, not the 5 of BASIC II.
  Files written with `PRINT#` hold 5-byte numbers, as BASIC II's do.
- Too much recursion cannot be trapped with `ON ERROR LOCAL`. This is so in Brandy on a PC too.

## Graphics

On a Master 128 every graphics statement is tested (`tests/graphics.py`): Brandy draws 70 scenes, the
Master's own BASIC IV draws the same with `PLOT` and `VDU`, and the screens must match exactly.

A Model B with the Graphics Extension ROM draws the same, except for a few pixels at the edges of
circles in modes 0, 2 and 5. Those are the ROM's own: BASIC II on the same machine draws them too.

## Machine code

`CALL` and `USR` run ARM code as BBC BASIC on the Archimedes does, with the same registers and list of
variables, but with the ROM's table of calls in place of SWIs. On a Raspberry Pi it is 32-bit ARM code, and on a Pico 2 Thumb code. On the 68000, D0 to D7 are in place of R0 to R7, and there is an equivalent for x86-64. [The program
interface](docs/SPEC-PROGRAM-INTERFACE.md), section 7, has the details, and `tests/call.bas` has
examples. There is no assembler in Brandy, so the code must come from a file or from `DATA`.

## Two traps in C for this compiler

- **Flags.** Under APCS-26 a function must return with the caller's flags unchanged, and GCC relies
  on it. Compiled C does this. Assembler must return with `MOVS pc, lr` or `LDM ... {..., pc}^`.
- **Variable-length arrays and `alloca()`.** When optimising, this GCC does not set up the register
  it uses to reach the function's other variables, so they are read and written in the wrong place.
  The Makefile refuses such functions.

## The 32016's compiler

GCC 3.4.6 is one of the last with this CPU, and it had faults. `tools/build_gcc_ns32k.sh` corrects those that we found, and says
what each was: arguments that went missing, wrong signs in 64-bit arithmetic, additions that overflow 16 bits, and very small numbers rounded twice. To look
for more, over a thousand random functions were compiled for it, and their results compared with those of the PC's GCC.

## Licence

GPL-3.0; see `COPYING`. The 68000 plug-in for Beebium, `beebium/tube-68000`, may be used under version 3 or any later version, as Beebium itself is. Code from elsewhere keeps its own licence: `third_party/README.md` lists it.
Matrix Brandy is GPL-2.0-or-later. Beebium's ARM is AESulator, by James Sargent, GPL-3.0-or-later.
No Acorn ROMs are included.
