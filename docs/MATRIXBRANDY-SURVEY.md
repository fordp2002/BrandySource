# Task 2: MatrixBrandy survey

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Result: MatrixBrandy is a workable base for the ARM2 target.** 22 of the 24 C files in its RISC OS build compile unmodified with gcc-apcs26. The other two each include a header that the compiler does not have, and compile once an empty one is supplied. Nothing has been linked or run on an ARM yet.

**One problem to settle first:** the ARM co-processor supplied with beebium is an ARM1, which gets `MUL` wrong without any error. See "The co-processor".

Tested: MatrixBrandy commit `737d89583e2faf77bccbf1038ccf12f454518a48` (1.23.6), AESulator 2.3.2 (`5cd787513a5f8b51f6d11a871701fc9d587bdbd8`), Ubuntu 26.04. Clones are in `../working` and are unmodified; all builds were done in scratch copies.

## Findings

| Question | Answer |
| --- | --- |
| Does the text-only build work on Linux? | Yes (`make -f makefile.text`). Its one test script passes. |
| Do graphics statements emit VDU 25? | No. On RISC OS every one goes through `emulate_plot`, which calls `OS_Plot`. |
| Little-endian assumptions? | `!` and `]` are byte by byte, so safe. `\|` is not: it copies the CPU's own double layout. |
| Unaligned access? | None found (see "Memory access"). |
| Does it compile for ARM2? | Yes, as above, with `-mcpu=arm2 -mapcs-26 -msoft-float -mlibscl`. No FPA instructions. |

## The co-processor

The `acorn-aes-coprocessor` plugin installed with beebium 0.27.0 is AESulator 2.3.1: an ARM1 with 2 or 4 MB of RAM. `MUL` and `MLA` were added in the ARM2.

I ran both on AESulator 2.3.2's processor core. The ARM1 decodes them as other instructions and does not trap:

| Instruction | ARM2 result | ARM1 core result |
| --- | --- | --- |
| `MUL` of 1234 and 57 | 70338 | 0 |
| `MLA`, adding that result | 140676 | 7 |

Because nothing traps, the missing instructions cannot be emulated by an undefined-instruction handler. Brandy compiled at `-O2` contains 17 `MUL`/`MLA` instructions, and the compiler has no `-mcpu=arm1` option.

The plugin takes a replacement 16 KB ROM image through its `rom=` setting, so our own CoPro ROM can be loaded without changing the plugin, if it fits in 16 KB.

## Operating system calls in the RISC OS build

This is the list that defines the MOS API Brandy needs. "Tube" means the call exists in the BBC MOS and crosses the Tube.

| Call | Used for | On the co-pro |
| --- | --- | --- |
| `OS_WriteC` | All text and VDU output | Tube: OSWRCH |
| `OS_ReadC` | `GET` | Tube: OSRDCH |
| `OS_ReadLine` (and `ReadLine32`) | Line input | Tube: OSWORD 0. The echo-character option has no equivalent. |
| `OS_CLI` | `*` commands, `OSCLI` | Tube: OSCLI |
| `OS_Byte` 19, 128, 129, 134, 135, 200, 229 | `WAIT`, `ADVAL`, `INKEY`, `POS`/`VPOS`, `MODE`, Escape | Tube: OSBYTE. `CALL`/`USR` can pass any number. |
| `OS_Byte` 106; `OS_Word` 21; `OS_Mouse` | Mouse | No equivalent on a Model B |
| `OS_Word` 12 | Palette | Use VDU 19 |
| `OS_Find`, `OS_BGet`, `OS_BPut`, `OS_GBPB` 2 | Files | Tube: OSFIND, OSBGET, OSBPUT, OSGBPB |
| `OS_Args` 0, 1, 2 | `PTR#`, reading `EXT#` | Tube: OSARGS |
| `OS_Args` 3 | Setting `EXT#` | OSARGS 3, on filing systems that support it |
| `OS_Args` 5 | `EOF#` | OSBYTE 127 |
| `OS_File` 17, 18 | Editor time stamps, RISC OS file type | Drop |
| `OS_ReadMonotonicTime` | `TIME` | OSWORD 1 |
| `OS_Plot` | `PLOT`, `MOVE`, `DRAW` and the rest | Send VDU 25 |
| `OS_ReadPoint` | `POINT`, `TINT` | OSWORD 9; no `TINT` |
| `OS_GetEnv` | Top of memory | From the ROM |
| `OS_ReadVduVariables`, `OS_ScreenMode`, `ColourTrans_*` | `VDU` function, extended modes, RGB colours | Drop, or give an error |
| `Sound_*` | `BEATS`, `TEMPO`, `STEREO`, `VOICE` | Drop, or give an error |
| `OS_SWINumberFromString`, `OS_SWINumberToString`, any SWI | `SYS` | Open question in the project plan |

**`LOAD`, `SAVE`, `*EXEC`-style input and `*SPOOL` do not appear in this list.** They use C file streams (`fopen`, `fread`, `fgets`), mainly in `editor.c`, `mainstate.c` and `mos.c`. The project plan expects no file streams in the C library, so this code must be rewritten to use the MOS API.

Almost all screen output is in `riscos.c` (763 lines). A new `tube.c` in its place, plus changes to the RISC OS parts of `keyboard.c`, `fileio.c` and `mos.c`, is the natural way in.

## Memory access

- **`!` and `]`** are read and written a byte at a time, little-endian, at any address.
- **`|` copies the CPU's double unchanged.** With this compiler that is high word first, which is neither normal little-endian IEEE order nor Acorn's 5-byte format. The project plan wants the 5-byte format by default, so `get_float` and `store_float` need rewriting.
- **`PRINT#`** writes 8-byte reals (type `&88`). `INPUT#` also reads Acorn's 5-byte reals. The code already detects the high-word-first layout. Writing the 5-byte format needs adding.
- **Constants in tokenised programs** are stored in the CPU's own layout. This matters only if tokenised programs are moved between machines.
- **Alignment:** an x86-64 build with the compiler's alignment checker reported no misaligned access. That covered a short program of indirection, arrays, strings and procedures, and 57 bundled files, of which only 12 ran to a clean exit; many need graphics. Treat this as encouraging, not proof.
- **Integer overflow:** the checker did find signed overflow and shifts that C leaves undefined (`convert.c`, `functions.c`, `variables.c`, `miscprocs.c`, `tokens.c`, `evaluate.c`). GCC 3.4 may well do what was intended, but these are places to look if results differ.

## Size

Whole interpreter for ARM2, networking off, before stripping. Bytes, excluding the C library, maths functions and soft-float library.

| Part | `-O2` | `-Os` |
| --- | --- | --- |
| Code | 195,940 | 186,344 |
| Read-only data | 36,900 | 36,900 |
| Initialised data | 24,680 | 24,680 |
| Zeroed data | 70,620 | 70,620 |

The largest files at `-Os` are `evaluate.c` (41 KB of code), `assign.c` (28 KB) and `mainstate.c` (21 KB): all language core. The 64 KB target in the project plan is for Thumb-2, which is denser than ARM code, but it still looks hard to reach. Size is not a problem on a 4 MB ARM co-pro.

Maximum string length is 65,536 bytes, and `emulate_printf` puts a buffer of that size on the C stack each time it is called. The buffer should be cut down.

## What the link needs (preview of task 3)

113 external symbols are undefined in the full RISC OS build:

- 12 `_kernel_*` calls, replaced by the MOS API;
- 26 compiler helpers for soft-float, 64-bit and division, all from libgcc;
- the rest from the C library: string, character, `malloc`, `strtol`, `snprintf`, maths, and the file and time functions to be removed.

`long double` is the same as `double` here, so `powl` and `fabsl` can map to `pow` and `fabs`.

## Correction to COMPILER-TRIAL.md

Its surprise 4 says there are no C library headers. There are: gcc-apcs26 installs a set in `install/include/libscl`, found when `-mlibscl` is given. What is missing is the library itself. The one header I checked (`ctype.h`) has a BSD-style licence.

## Suggested next steps

1. Decide how to handle `MUL` (done, below).
2. Task 3: a minimal C library and stub ROM, linked with a stripped Brandy.
3. Task 4: the MOS API spec, starting from the table above.

### Handling `MUL`

**Decided 22 December 2026: option A, and done.** AESulator has a new `multiply` setting, off by default, in `patches/beebium-aes-multiply.patch`. `make setup` builds the plugin for beebium 0.27.0 in `../working/beebium-extensions`. To use it, from this project's directory:

```
beebium-model-b start --extension-dir ../working/beebium-extensions --tube-aes multiply=on
```

Only `MUL` and `MLA` were added. The other ARM2 changes (DS87 13.3) are not there, notably the extra FIQ registers R8 and R9, so a FIQ handler in our ROM must save those two itself.

| Option | For | Against |
| --- | --- | --- |
| **A. Add `MUL` and `MLA` to AESulator** (as planned in the project plan; recommended) | Genuine ARM2 target; same binary suits PiTubeDirect's ARM2 | Needs our own build of the plugin until it is accepted upstream |
| **B. Change the compiler to avoid `MUL`** | Runs on the beebium you have now, and on a real ARM Evaluation System | Slower multiplication; another compiler patch to maintain; the soft-float library needs the same treatment |

B's output would also run on an ARM2, so it can be added later without wasting work done under A.
