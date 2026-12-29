# What's next

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.*

**Where things stand:** the C library runs on seven co-processors, and Brandy on all of them but the 32016. One C program, CambZ, runs on all seven from the same source. [Panos](PANOS-PORT.md) runs on all seven too. All of this is in the Beebium emulator. The 32016's part has also run [on a real BBC Master](PANOS-ON-A-MASTER.md) with an FPGA co-processor. **Nothing else has been tested outside Beebium**, so that comes first.

These are suggestions, in the order that seems best. Panos has [a list of its own](PANOS-PORT.md#what-is-left).

| | What | What it needs |
| --- | --- | --- |
| 1 | [Try it on real hardware](#1-try-it-on-real-hardware) | A BBC with a Raspberry Pi, or with Acorn's 32016 board |
| 2 | [A first release](#2-a-first-release) | Only software |
| 3 | [Finish the Pico 2](#3-finish-the-pico-2) | A Pico 2 wired to a Tang Nano 20K |
| 4 | [Settle the program interface](#4-settle-the-program-interface) | The results of 1 |
| 5 | [Smaller things](#5-smaller-things) | Only software |

## 1. Try it on real hardware

**PiTubeDirect is the easiest start.** It needs no change to PiTubeDirect, and `make CPU=pinative disc` makes a floppy image. [Brandy on PiTubeDirect](PITUBEDIRECT.md) has the steps.

1. Start `BRANDY`, then `CHAIN "NUMBERS"` and `CHAIN "MACHINE"`. Both should end with `BAD 0`.
2. `CHAIN "CALL"`, which tests machine code. This matters most on a Pi 4, whose caches the emulator does not have.
3. Load and save some files, and press ESCAPE and BREAK while a program runs.

Note the model of Pi, the version of PiTubeDirect and the BBC's disc system with the results.

**Acorn's own 32016 board is the hardest test.** The FPGA co-processor's 32016, on which [most has been tested](PANOS-ON-A-MASTER.md), is several times faster. The CPU is only just fast enough to keep up with a disc, so the code depends on exact timing, which an emulator may not copy faithfully. Load and save large files many times and compare them. The Tube's transfers of two bytes at a time (types 2 and 3) have not been tested on the 32016 even in the emulator.

## 2. A first release

There is nothing ready to download. Anyone who wants to try this must first build the compilers. A release on GitHub could have, for each co-processor:

- our CoPro ROM, where there is one
- a disc with Brandy and its test programs
- the two manuals as PDFs

Some things must stay out:

- **CambZ and its games.** No licence is stated for the interpreter it is based on.
- **The emulated Raspberry Pi and Pico 2 for Beebium.** They contain Unicorn, whose licence, GPL-2.0, does not allow it to be given out together with GPL-3.0 code.
- **PiTubeDirect's own files**, which contain Acorn's ARM BASIC.

The release should say plainly that it has only run in an emulator, unless part 1 has been done by then.

## 3. Finish the Pico 2

The ROM, Brandy and the Tube chip in software all work in the emulator. The part that joins a real Pico to the Tube's wires is still to be written. [The plan](PLAN-PICO2.md#steps) has the steps:

1. **Try the wiring** with PicoTube as it is. This needs none of our code, so it can be done at any time.
2. **Write the bus code**, and get our ROM to its `*` prompt.
3. **Run `arith` and `clibmath` first** after that. The emulator's floating point unit for the Pico is our own work from the datasheet, and only a real one can confirm it.

Before building on PicoTube, its licence has to be [agreed with its authors](PLAN-PICO2.md#to-agree-with-others-first).

## 4. Settle the program interface

`include/mosapi.h` still says "DRAFT: the table's contents are not settled". Every compiled program depends on that table, so it should be settled before other people build programs for it. It is best done after the first test on real hardware, in case that shows that something must change.

After that, new calls go only at the end of the table, with a new version number, so that old programs still run.

## 5. Smaller things

- **Checks on GitHub.** Nothing builds BrandySource when a change is pushed, so a change for one CPU could break another unnoticed. A first step is to build every CPU's library and programs there. The tests need Beebium, so they can come later.
- **A second program from elsewhere.** CambZ uses no floating point. One that uses a lot of it would make "one source, every co-processor" more convincing.
- **BrandySource's description on GitHub** does not mention the C library or the 32016.

## Not planned

These have been decided, and are here so that they are not suggested again:

- **More work on Brandy's speed.** It is paused after two rounds.
- **Compilers that run on the co-processors.** Programs are compiled on the PC.
- **Acorn's own 32016 programs under Panos.** [Panos on our co-processors](PANOS-PORT.md#what-is-left) says why.
- **An assembler in BASIC.** Assembler is written on the PC instead, as [the user guide](USER-GUIDE.md#7-writing-assembler) explains.
