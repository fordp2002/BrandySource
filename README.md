# BrandySource

BBC BASIC on an ARM second processor of a BBC Micro. It is
[Matrix Brandy](https://github.com/stardot/MatrixBrandy) compiled for the ARM2, with the BBC as its
screen, keyboard and discs, and it brings its own co-processor ROM and C library. It runs today in
the [Beebium](https://github.com/rob-smallshire/beebium) emulator; the aim is one portable
co-processor, in C, for many CPUs.

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.

## Building and running

On Linux you need git, make, patch, Perl, Python 3 with `venv`, g++, and clang or another C compiler.
To test or run it you also need Beebium 0.27.0 installed in `/opt/beebium`.

	make fetch     once: gets and builds what BrandySource is made from
	make -j8       build/copro.rom (16 KB, about 4.5 KB used) and build/BRANDY (293 KB)
	make setup     once: Beebium's ARM with multiply, and its Python package
	make test      the tests, in Beebium
	make run       a BBC Micro to use: type *ADFS, then *BRANDY

`make fetch` puts its clones in `../working`, beside this directory. For another version of Beebium
give `BEEBIUM_VERSION=...`; only 0.27.0 has been tried.

The program uses the ARM2's multiply instructions. Beebium's ARM is an ARM1 without them, so
`make setup` builds its plug-in again with a setting that adds them. Loading Brandy takes about
half a minute, the speed of a real floppy disc.

## What is where

| Directory | Contents |
|---|---|
| `rom` | The CoPro ROM: the Tube protocol, the MOS calls and a `*` prompt |
| `include/mosapi.h` | The calls the ROM offers to programs |
| `libc` | A small C library over those calls |
| `runtime` | 64-bit arithmetic for the compiler |
| `brandy` | Stands in for the RISC OS calls that Brandy makes |
| `patches` | Our changes to Matrix Brandy and to Beebium's ARM |
| `docs` | The compiler trial and the survey of Matrix Brandy |
| `tools`, `tests` | Making discs, running Beebium, and the tests |

## What does not work

- `EDIT`, `OSCLI ... TO`, networking, the mouse, and the RISC OS SWIs for VDU variables and colours.
- Circles, ellipses and flood fills, unless the BBC's own MOS or ROMs draw them (a Master, or the
  Graphics Extension ROM). Filled rectangles are drawn as triangles and work everywhere.
- Real numbers in memory through `|` take 8 bytes, as in Acorn's BASIC VI, not the 5 of BASIC II.
  Files written with `PRINT#` hold 5-byte numbers, as BASIC II's do.
- Too much recursion cannot be trapped with `ON ERROR LOCAL`. This is so in Brandy on a PC too.

## Two traps in C for this compiler

- **Flags.** Under APCS-26 a function must return with the caller's flags unchanged, and GCC relies
  on it. Compiled C does this. Assembler must return with `MOVS pc, lr` or `LDM ... {..., pc}^`.
- **Variable-length arrays and `alloca()`.** When optimising, this GCC does not set up the register
  it uses to reach the function's other variables, so they are read and written in the wrong place.
  The Makefile refuses such functions.

## Licence

GPL-3.0; see `COPYING`. Code from elsewhere keeps its own licence: `third_party/README.md` lists it.
Matrix Brandy is GPL-2.0-or-later. Beebium's ARM is AESulator, by James Sargent, GPL-3.0-or-later.
No Acorn ROMs are included.
