# Study: a native Panos on every co-processor

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.*

**The aim:** Panos as the operating system of all our co-processors, compiled for each CPU, running C programs that are compiled for that CPU too. No 32016 code is interpreted.

**It can be done on all seven, from one source.** [Panos 1.40 in C](https://github.com/drdpj/panos) is Acorn's operating system for the 32016, rewritten in portable C and tested against the original. This study compiled it with a compiler for each CPU, and ran it on a PC and an emulated 68020.

**Step 1 of section 7 is done, later the same day:** Panos's prompt and commands run on `amd64` in Beebium, with the BBC's own ADFS discs. [ports/panos](../ports/panos/README.md) says how to build it and what is missing. **Step 2 is done too:** `hello.c`, Acorn's `cerat` and CambZ run from its prompt. **So is step 3:** all of that works on `pinative`, `arm2`, `m68k` and `m68kfpu` as well, though on the last CambZ was not tried. **Of step 4 the 32016 is done**, with CambZ, and the Pico 2 is not. The rest of this document is as it was before that, but for this paragraph and the notes that say "Done".

| Co-processor | `CPU=` | Compiles | What is special |
| --- | --- | --- | --- |
| The PC's own CPU | `amd64` | Yes | Nothing. **Do this first** |
| Raspberry Pi | `pinative` | Yes | PiTubeDirect stops at an exception until BREAK, so Panos cannot report one |
| ARM2 | `arm2` | Yes, with small additions to our headers | An old compiler, GCC 3.4.6 |
| 68000 and 68030 | `m68k`, `m68kfpu` | Yes, and **its native commands worked in QEMU** | See section 4 |
| Pico 2 | `pico2` | Yes | About 400 KB is left for programs |
| Acorn's 32016 | `ns32016` | Yes, with the same additions | It gains a Panos that can be maintained. Same old compiler |

## 1. What we would have

**Only programs with C source can be used.** Of the 27 programs on Acorn's disc, that is two small ones, `cerat` and `cworld`. The compilers, `Edit`, Lisp and the utilities are 32016 code without source.

| Wanted | Where it comes from |
| --- | --- |
| The prompt, command files, aliases, search paths, global strings, `store:`, wildcards, error messages | Panos itself, all native |
| `dir`, `copy`, `rename`, `delete`, `cat`, `type`, `mkdir`, `set`, `show` and others | The project has simple ones in C, as part of Panos |
| Acorn's fuller `catalogue`, `copy`, `access` and so on | They are in one program, `Utility`. They would have to be written again in C |
| An editor | It would have to be written, or an existing one in C brought over |
| Compilers | On the PC, as now: `make program` |
| Programs | Ours, and others in C. **CambZ was written for Panos**, so it is the natural first test |

## 2. How Panos would fit

The project has a layer for hardware, for machines without a BBC. **We should join it one level higher, at `panos/machine.h`**, which stands in for the BBC, so its calls are nearly those of our [MOS API](SPEC-MOS-API.md).

| Part | Lines | On our co-processors |
| --- | --- | --- |
| `panos/`: Panos itself | 20,059 | Keep, but for what loads 32016 programs |
| `system/`: starting up, and the commands in C | 2,356 | Keep most |
| `disc/`: ADFS and FAT discs | 4,959 | Keep the 1,040 lines for names and open files. The BBC does the rest |
| `programs/`: what programs can call | 2,006 | Use as the list of over 140 procedures. The code is for 32016 programs |
| `cpu/`: the 32016 interpreter | 2,582 | **Leave out** |
| `io/`: imitates the BBC's screen, keys and sound | 4,211 | **Leave out: we have a real BBC** |
| `native/`: native code from Acorn's compilers | 11,987 | **Leave out**: the compilers themselves are 32016 programs |

What we would write, in `ports/panos`:

- **The BBC's calls**, from `oswrch`, `osbyte`, `osword` and `mos_error`, almost directly. The clock is OSWORD 1 and 2.
- **Files**: the nine procedures of `struct filing_system`, in `disc/filing.h`, from `osfile`, `osgbpb`, `*RENAME` and `*CDIR`.
- **Starting programs**: section 3.

What must change in the project's code, by agreement with its owner (section 8). **Done:** `amd64` needed none of these, as our own files take the place of those that have the fixed addresses, and `Machine_IOMemory` says for now that there is no such memory:

- The heap and stack are at fixed places, from 1 MB to 16 MB. They must come from `memory_limit`.
- `Machine_IOMemory` returns a pointer to the BBC's memory. Across the Tube that must be a copy, with OSWORD 5 and 6. Two files use it.
- For GCC 3.4.6: `UINT32_MAX`, `INT32_MAX` and `UINT64_MAX` in our `stdint.h`, a `stdbool.h`, and `-D_Noreturn=`. With those, every file compiled.
- Events other than Escape are thrown away by our ROM (`rom/tube.c`). Programs that want them need a new call in it. This can come later.

## 3. How programs would run

**Panos stays in memory, and programs load above it.** Panos already has a place to plug this in (`loader_is_native` and `loader_run_native`). Our program header, with its number for the CPU, says whether a file is right for this co-processor.

**Panos would give each program a table of calls like the ROM's `mos_api`.** Most of our C library then needs no change:

| In the table | With Panos |
| --- | --- |
| `osfind`, `osbget`, `osgbpb`, `osfile` | Go through Panos's streams, so `printf` and `fopen` also work with `store:`, `rawvdu:` and names such as `hello-c` |
| `exit` | Returns to Panos's prompt, not the ROM's |
| `memory_start`, `memory_limit` | What Panos has left for the program |
| `on_exception` | Panos reports the error |

**Panos's own procedures**, such as `XOSByte` and `BinaryTime`, come from a header and a small library, with Acorn's names and arguments. CambZ needs six of them. It now gets them from `ports/cambz/panos.c`, which would not be needed.

To settle at the start. **Done:** programs can be moved, so the same file runs with and without Panos, and one can run another. Each is linked for two addresses, and a table of what differs is added to its file:

- **Where programs go.** They are linked for a fixed address, now `&8000` (`&20004000` on a Pico 2). The simplest way is another address for programs made for Panos, as only one number in the link changes. The same file would then not run both with and without Panos.
- **A program that runs another.** With a fixed address there is one at a time. Programs that can be moved are a later step.
- **On the 32016**, each program brings its own supervisor, which takes over the machine. Under Panos, only Panos should have it. **Done:** a program already used the supervisor of the one that started it.

## 4. The 68000's order of bytes

A 68000 stores numbers the other way round from the 32016. **For native programs that hardly matters**, as Panos and its programs are compiled for the same CPU.

Panos was built for a 68020 and run in QEMU, without changing its source. Forty-seven commands were typed: files, directories, copying with wildcards, streams, `store:`, global strings, arguments, errors, `.obey` and `.cache`. What they printed was read through and is right. Acorn's 32016 programs do not load, as expected.

Two cautions:

- **It works with `-Os`, which we always use, but not with `-O2`. The fault is in GCC, not Panos**: [bug 123853](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=123853), which GCC 15 brought and 15.3, the version we use, still has. Some loops that copy bytes get the instruction `move.b (%a1)+,(%a1,%d0.l)`. The CPU moves `%a1` on before it works out where to write, so every byte goes one place too far. `-fno-late-combine-instructions` cures it. `-Os` uses the same step of the compiler, so it could happen there too, but a search of the machine code for Panos and for our own library and ROM found none.
- **Most of the project's recorded tests cannot pass there.** 13 of the 16 groups compare Panos's memory with the 32016's, byte for byte. So the 68000 needs tests that compare what is printed.

## 5. Size

Code and constants, compiled for size:

| CPU | Panos | Its commands and start-up |
| --- | --- | --- |
| Pico 2 | 59 KB | 9 KB |
| `amd64` | 81 KB | 11 KB |
| 32016 | 83 KB | 12 KB |
| 68000 | 89 KB | 13 KB |
| Raspberry Pi | 90 KB | 13 KB |
| ARM2 | About 94 KB | 12 KB |

The files we write and the C library come on top, perhaps 20 KB. So 1 MB is plenty, and a Pico 2 has about 400 KB of its 496 left. CambZ is 31 KB there. Panos on a Pico 2 could also run from flash.

**Speed should not be a worry.** Everything is compiled, even on an 8 MHz 68000. This was not measured.

## 6. Why the 32016 matters

**It gains a Panos that can be maintained.** The project had Acorn's source only for the older version 0.12. For 1.40 there is just the program, so mending it means patching machine code: moving its last year from 1999 to 2099 changed 481 bytes. In C, faults can be corrected in the source, and the recorded tests show whether anything else changed. The C keeps Acorn's faults on purpose, marked `FAULT:`. There are 62 of those marks, so there is a list to start from.

**It is also the one co-processor where Acorn's own programs can still run**, directly on the CPU. That needs the project's loader for them, and new code in place of `programs/running*.c`. It can follow once native C programs work.

## 7. Suggested order

| | Step | Done when |
| --- | --- | --- |
| 0 | Ask the owner (section 8) | We know whether they would accept patches |
| 1 | Panos's prompt and commands on `amd64`. **Done** | They work in Beebium on an ADFS disc |
| 2 | Programs: the table, the header and the library. **Done** | `examples/hello.c`, `cerat` and then CambZ, with no `ports/cambz/panos.c`, run from Panos's prompt |
| 3 | `pinative`, `arm2`, `m68k` and `m68kfpu`. **Done** | The same commands print the same on each |
| 4 | `ns32016` (**done**), then `pico2` | The same |
| 5 | Acorn's programs on the 32016 | They print the same as on Acorn's Panos |
| 6 | Better utilities and an editor in C; Acorn's faults corrected | Each is separate, and serves every co-processor |

`amd64` is first because it is fast and needs no special compiler. Steps 1 and 2 are most of the work, and are shared by all seven.

Step 3 needs `make fetch`, `make setup` and `tools/build_gcc_m68k.sh`, and step 4 needs `tools/build_gcc_ns32k.sh`.

## 8. Working with the project's owner

**Decided: we do not keep a version of Panos of our own.** Changes to it are offered to its owner, drdpj, and we build from their repository, fetched at a fixed commit as CambZ is. No patch is kept here.

What we would offer, each useful without our co-processors:

| Change | Why they may want it |
| --- | --- |
| The heap and stack go where the machine says | Machines with less than 16 MB |
| `Machine_IOMemory` becomes calls that copy | A real BBC, across the Tube |
| A build without the interpreter, `io/` and `native/` | Small machines |
| Any small changes that GCC 3.4.6 needs | Older CPUs |
| `save` on a 64-bit CPU | It is a fault |
| `cat` and `type` stop at Escape | Now they print the whole file first |

**The one question for the owner** is whether they are willing to accept fixes and portability patches. It was asked on 29 December 2026, in [issue 1](https://github.com/drdpj/panos/issues/1) of their project. The code for our co-processors stays here, in `ports/panos`.

**Decided: we publish no copy of Panos, as source or compiled.** We give instructions for building it, and `make` fetches it from its owner's repository, as it does CambZ. Panos's design and messages belong to Acorn's successors, and the project can give no licence for them.

What goes to them follows their `STYLE.md` and has their MIT licence, not our GPL. So nothing of ours that came from GPL code can go in.

## 9. What was tried, and what was not

Panos was at commit `6340f68`. On a PC, built as an ordinary 64-bit program, all 16 groups of its tests passed, with no badly aligned numbers. The compilers were those this project uses for the ARM2 and 32016, Ubuntu's for the 68000, Pi and Pico 2, and the PC's own.

- **Nothing was run on a co-processor or in Beebium.** For the ARM2, Raspberry Pi, Pico 2 and 32016, only compiling was tried, and GCC 3.4.6 has made wrong code before.
- **Nothing was linked with our C library**, and none of `ports/panos` is written. No native program from outside Panos has been run.
- **The 68000 result is for a 68020 in QEMU**, which does not stop at odd addresses.
- **On a 64-bit CPU the command `save` crashes**, as it puts a whole pointer in 32 bits. Our `amd64` uses 32-bit addresses, so it should not be affected.

**An interpreter for Acorn's programs is not planned.** For the record, it costs about 200 ARM or 260 68000 instructions for each 32016 one, and Acorn's C compiler needs between 320 and 384 KB.
