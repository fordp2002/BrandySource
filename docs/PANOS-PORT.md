# Panos on our co-processors: how it was done

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.*

Panos is the operating system that Acorn wrote for its 32016 Second Processor. [drdpj has written version 1.40 again in C](https://github.com/drdpj/panos). **That source, unchanged, now runs on all seven of our co-processors, and runs C programs that are compiled for each.** No 32016 code is interpreted.

It was tested in the Beebium emulator. **It has also run on a real BBC Master**, from a floppy, with the 32016 of an FPGA co-processor. [What was tested there](PANOS-ON-A-MASTER.md) has a document of its own. The other co-processors have not been tested outside Beebium.

[ports/panos](../ports/panos/README.md) says how to build and use it. This document is about how it works, what went wrong on the way, and what is left. [The study](PANOS-STUDY.md) is what was planned before it.

## What works

| Co-processor | `CPU=` | Panos's 10 tests | CambZ's 7 transcripts | Panos in bytes |
| --- | --- | --- | --- | --- |
| The PC's own CPU | `amd64` | All | All | 121,248 |
| Raspberry Pi | `pinative` | All, but for crashes | All | 142,896 |
| ARM2 | `arm2` | All | All | 151,852 |
| 68000 | `m68k` | All | All | 132,872 |
| 68030 with a 68882 | `m68kfpu` | All | Not tried | 132,104 |
| Acorn's 32016 | `ns32016` | All | All | 141,568 |
| Raspberry Pi Pico 2 | `pico2` | All, but for a program that runs another, and `crash` | All | 92,368 |

- **The 10 tests** type commands at Panos's prompt and check what it prints: files, directories, wildcards, streams, `store:`, errors, command files, ESCAPE, and programs that crash or run others. They use a Master 128 and a Model B.
- **CambZ** is the test of real programs, as it was written for Panos. It needs none of the stand-in for Panos that it had here before.
- **Acorn's own example `cerat`**, from 1986, was compiled without a change and ran on `amd64`.

All 10 tests were run on all seven after the last change. CambZ's transcripts were not run again on `amd64`, `arm2`, `m68k` and `pinative` after the last changes to how programs are loaded and memory is shared out.

## How it works

**Panos is an ordinary program for the co-processor.** Its owner's code for the prompt, files, streams, errors and memory is used as it is. About 2,000 lines of ours, in `ports/panos`, take the place of the parts that imitate a BBC, read discs and interpret 32016 code. The real BBC does the first two.

**A program can be loaded at any address.** `make` links it twice, for two addresses. Whatever differs is an address, and a table of those goes at the end of the file. No compiler has to know about this, so it works with GCC 3.4.6 and GCC 15 alike. The same file also runs from the `*` prompt without Panos.

**A program gets the same table of calls as from our ROM.** The calls for files go to Panos instead of the BBC, so an ordinary `fopen` can open `store:work`. After them comes a way to find Panos's own procedures by Acorn's names, which `panos.h` uses.

## What went wrong

| Fault | Where it was | What was done |
| --- | --- | --- |
| The 32016 lost about one byte in eight when ADFS gave the names in a directory | Our 32016 supervisor, before Panos | ADFS sends some of them every 16.5 microseconds, and an interrupt takes about 27. They now go to the BBC's memory at `&2F00`, and are fetched from there |
| 32016 programs were changed wrongly when they were loaded | Our loader | A 32016 has addresses in its instructions with the high byte first, and in its data with the low byte first. There is now a table for each |
| On a Raspberry Pi, programs did not know that Panos had started them | Our start-up code for the Pi | Each has its own layer over PiTubeDirect. Now it is used only if Panos is not there |
| No address on a Pico 2 worked | Panos's own source, which expects a 32016 | It cuts addresses from programs to 24 bits, and that memory begins at `&20000000`. A header of ours changes the limit when those files are compiled, so the source stays as it is |
| Programs on a Pico 2 stopped at their first instruction | Our loader | Thumb code has to be entered at its address with 1 added |
| Panos took too much memory on a small machine | Our start-up code for Panos | It had 48 KB of stack. The most seen in use was 12, so it now has 24 |
| Saved files had bytes missing or in the wrong order on the real Master | The FPGA co-processor's Tube | Its register 3 holds one byte for the BBC where Acorn's chip holds two. The supervisor now finds out which it is when it starts |
| Arithmetic gave 0 on the real Master | The FPGA co-processor, whose 32016 had no room for a 32081 | `CPU=ns32016soft` does it in software, and other programs stop with a message |
| Panos did not know drive 4, the floppy when there is a hard disc | Panos's own source, which has four drives | A header of ours, made from its own when Panos is built, has eight |
| ESCAPE does not stop `cat` or `type` until the whole file has been printed | Panos's own source | Nothing yet: it is a change to offer to its owner |

GCC 15 also has [a fault](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=123853) that can make wrong code for the 68000. A compiler option avoids it.

**The first test of ESCAPE passed when it should not have.** It checked that a listing stopped, but not how soon, and it had only come to its end.

## Memory on the 32016

The board has two banks, each of 128 KB or 512 KB. Panos needs about 200 KB for itself.

| Memory | What works |
| --- | --- |
| 128 KB | Nothing |
| 256 KB | Panos and its own commands. There is no room for programs |
| 512 KB | Programs. CambZ gives five of its seven transcripts: `advent` does not load, and Praxix runs without its undo |
| 640 KB | Programs, and all seven transcripts. A program has no room to run another |
| 1 MB | Everything |

Beebium has no board with 640 KB, so that was one with 1 MB, of which Panos was told to use less.

**With 640 KB, the bank of 512 KB must come first.** This is from reading Acorn's Pandora ROM, version 2.00, which measures the memory in steps of 128 KB. With the smaller bank first it would stop at 128. It shows the size when it starts.

## Memory on the Pico 2

It has 496 KB for Panos and programs. A program gets 291 KB of that for its code and data. All seven of CambZ's transcripts are right in it, and CambZ itself takes only 33 KB. As on a 32016 with 640 KB, a program has no room to run another. Keeping a quarter of the memory back for that was tried, and was still too little.

`crash` divides by 0. A real Pico 2 should stop there, but the emulated one gives 0, so the test leaves it out. A program that uses an address with no memory is stopped and reported.

## What is left

1. **A real Pico 2.** The part of our ROM that joins one to the Tube [is still to be written](PLAN-PICO2.md).
2. **A hard disc on the real Master.** [A Pi1MHz can be one](PI1MHZ-STUDY.md). From a floppy each command that is not built in takes about 22 seconds to find. Acorn's own 32016 board has not been tested either, and is slower than the FPGA's, so the names of files are worth watching there.
3. **A first change for Panos's owner**: ESCAPE in `cat` and `type`. It needs a fork to send it from. [Our question](https://github.com/drdpj/panos/issues/1), whether they accept such changes, had no answer when last looked at.
4. **Smaller gaps.** What a program prints always goes to the screen. Panos does not see what `main` returns. Programs cannot have handlers for Panos's events, or devices of their own.

**Not planned:**

- **Compilers that run on the co-processors.** Programs are compiled on the PC.
- **Acorn's own 32016 programs**, even on a 32016. Without the compilers, that would leave little but an editor, Lisp and utilities, in machine code that nobody can maintain.
- **A version of Panos of our own, or copies of it to download.** `make` fetches it from its owner.
