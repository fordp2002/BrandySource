# What the reference projects tell us

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

This is for people porting the CoPro ROM or building its tests. It says what BrandySource can use from three projects, and where it already differs from them.

| Project | Version read | Licence |
| --- | --- | --- |
| [PiTubeDirect](https://github.com/hoglet67/PiTubeDirect) | `a524731` | GPL-3.0. `copro-armnative.c` also carries a BSD notice, which must stay with any copied code |
| [AESulator](https://github.com/acheton1984/AESulator) | 2.3.2 | GPL-3.0 or later |
| [Beebium](https://github.com/rob-smallshire/beebium) | 0.28.1. We run 0.27.0 | GPL-3.0 |

## Main points

1. **We do not need code from PiTubeDirect**, and Brandy runs on its Native ARM without changing it: see [its document](PITUBEDIRECT.md). Our Tube client is already separate from the CPU's own code. The two agree on every call.
2. **A Tube client that waits inside an interrupt will not work with every emulated Tube chip.** Ours waits. This matters for the RP2350.
3. **Beebium has no rules for a native co-processor.** It needs a co-processor to run an exact number of cycles when asked. A plug-in can get round this: [A co-processor with the PC's own CPU](PLAN-AMD64.md).
4. **Beebium's Tube trace can supply the record of calls that the comparison tests need.** I tried it on our ROM and it works.
5. **Our `MUL` and `MLA` timings have not been checked on a real ARM2.** AESulator's have been checked on a real board, but that board is an ARM1.

## PiTubeDirect's Native ARM ROM

| Part | File | How it compares with ours |
| --- | --- | --- |
| Sending and receiving bytes, words and blocks | `tube-lib.c` | Portable C. The same job as the start of our `rom/tube.c` |
| Interrupts and transfers | `tube-isr.c` | See below |
| The calls | `tube-swi.c` | Each call takes the ARM registers saved by a SWI. Ours are C functions, so nothing needs factoring out |
| Entering programs | `tube-swi.c`, `copro-armnativeasm.S` | Knows Acorn ROM headers and RISC OS modules. Ours has one header of its own |
| Errors, Escape and exit | `copro-armnative.c` | RISC OS handlers that a program can replace. Ours returns errors from each call |

**Waiting in an interrupt.** On a Raspberry Pi the Tube chip is emulated by the same interrupt that tells the ARM about it. If the client waited there for the next byte, the byte could never arrive. So by default PiTubeDirect remembers how far it has got and leaves the interrupt after each byte. Our ROM waits for the rest of an event, error or transfer. That is right where the Tube chip runs by itself: a real one, Beebium's, or the RP2350's PIO. If one processor core has to do both jobs, our client needs PiTubeDirect's method.

**Differences that are deliberate or harmless**

- PiTubeDirect passes OSBYTE 130 to the host, which answers `&FFFF`. Ours answers 0, as Acorn's client does.
- It answers OSWORD 14, reason 3 (the time in centiseconds), by asking the Master for its clock in another form. Ours passes the call on.
- An error stops the program and runs the error handler. Ours keeps an error caused by OSWRCH for the next call.

## AESulator

**Structure.** The processor, memory and board timing are separate from Beebium. Only the `beebium` directory knows about the emulator. A test can therefore run the processor alone, and another board could reuse it.

**Timing.** Time is counted in 50 ns ticks of the 20 MHz crystal. It includes RAM refresh, the slower ROM and Tube, and the extra cost at each 32-word block. In the project's own results every one of the board's timing loops agrees within 1 cs, and most programs do.

**Test pack.** It has 40 test programs, each with its source, the real board's output and AESulator's. Most state the possible answers before the board was used. This is a good pattern for our own hardware tests.

- The board is an ARM1 with 4 MB, in a Master 128.
- Our ROM contains no `MUL` or `MLA`, so it might run on that board. Brandy does contain them and would go wrong without any error, unless it was compiled without them.
- The pack cannot check our change to the processor. That has only our own tests, written from the ARM2 data sheet.

## Beebium

### Adding a co-processor

A co-processor is a plug-in: a directory with a library, a description and its ROMs. Nothing in Beebium itself changes. It must supply:

- a processor that runs up to a given time, with pause and reset
- its memory, with the Tube's registers in it
- a description of its registers, so that the debugger works
- its ROM, of the exact size.

For a 68000 the guide's advice is to run whole instructions, count their cycles from a table, and hold back any instruction that touches the Tube until it can finish in time. AESulator does this and is the example to copy.

### Timing

- Beebium's 2 MHz clock is the master. It asks the co-processor to catch up at least every 8 cycles (4 µs), and always just before the host touches the Tube. Tube accesses are therefore in the right order, and interrupts are at most 4 µs late.
- Results do not depend on the speed of the PC. Running faster than real time changes both processors together.
- The tightest limit is a byte every 24 µs in a floppy disc transfer. 4 µs of that can be lost.
- A faster co-processor is safe. The host waits for it everywhere except in those transfers, where it only has to be fast enough.

### A native co-processor

This means machine code of the PC itself, not emulated. Beebium's rules do not provide for it: such code has no cycle count and cannot be stopped after a given number of instructions. The guide plans to let a co-processor use its own thread, but under the same rules.

There are two ways to fit one in. [A co-processor with the PC's own CPU](PLAN-AMD64.md) combines them, and works.

| | Take turns | Run freely |
| --- | --- | --- |
| How | The program has its own thread, and stops at each use of the Tube until Beebium reaches that time | The program runs whenever it likes, and only its Tube accesses are put in order |
| Time for calculation | Counted as nothing, or as a fixed cost for each call | Real time |
| Repeatable tests | Yes, if Escape and events are only looked at when the Tube is used | No |
| Drawback | A long calculation holds up the BBC | Results change from run to run |

**Taking turns suits the comparison tests**, which must give the same result every time. In both, the plug-in itself must handle floppy transfers and Escape, because the program may be busy.

### The Python client

- **Fixtures.** Beebium has fixtures for pytest: `bbc`, `launch_bbc` for several machines in one test, and `bbc_tube` for a 6502 co-processor. They would accept our co-processor through `beebium_extra_args`. Our own runner stays the better fit for now, because it runs several kinds of machine at once and copies a disc for each.
- **Waiting.** The client can run for a stated amount of the BBC's own time. Our `escape` test waits half a second of real time instead, so it depends on the PC's speed.
- **ARM debugger.** `connect_coprocessor()` reads our ROM's registers while it runs. I tried this.

### The Tube trace

Beebium records every byte that passes through the Tube, with its register, direction and which side touched it. I typed `P.USR&FFF4` with `A%=0` and `X%=1` in Brandy and read the trace:

| Bytes on R2 | Meaning |
| --- | --- |
| `04 01 00`, answer `03` | OSBYTE 0 with X = 1. The answer is 3, a Master |
| `0A FF 20 FE 07 00` | OSWORD 0, for the next line |

Both match our [Tube client specification](SPEC-TUBE-CLIENT.md). Limits to allow for:

- It holds the last 1,024 entries. Each byte takes two, one for each side, so that is 512 bytes. Starting the machine and loading Brandy made over 600,000 entries.
- A count of all entries shows whether any were missed. A recorder must stop the machine often enough, or leave out R3's file data.
- The Python client can choose what is recorded, but has no function to read the trace. It takes a direct call to the server.

## What to do with this

| When | What |
| --- | --- |
| Now, if comparison tests are next | Write a recorder that turns the trace into a list of calls. The byte order is in section 4 of the Tube specification |
| At the 68000 | Start from AESulator's structure and time budget |
| At the native PC | Done, with both ways: see [its document](PLAN-AMD64.md) |
| At the RP2350 | Neither was needed. The Tube chip's interrupt is more urgent than the client's, and can break into it: see [the plan](PLAN-PICO2.md) |
| Whenever Beebium is upgraded | Build our plug-in again. Our patch still applies to 0.28.1, but has not been built or run there |
