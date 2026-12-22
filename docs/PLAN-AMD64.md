# A co-processor with the PC's own CPU

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Status: a trial that works.** Brandy runs on the PC's real CPU, with a BBC Micro in Beebium as its screen, keyboard and discs. Nothing emulates the CPU. It passes the same tests as the other co-processors.

	make CPU=amd64 test    the tests that every co-processor has
	make test-amd64        what only a real CPU needs tested: BREAK, idling, ending and time
	make CPU=amd64 run     to use it

It needs an x86-64 PC with Linux, and permission to use `/dev/kvm`. It has only been tried on an AMD Ryzen 9 6900HX. An Intel CPU should work, but none has been tried.

## The board

Linux's KVM lets a program run code on the real CPU as if that code had a machine to itself. The plug-in, `beebium/tube-amd64`, uses it to make a co-processor board. Code there cannot reach Linux or its files, only the board's memory and the Tube.

| Address | What is there |
| --- | --- |
| `&00000000` | RAM: 4, 16 or 64 MB. The ROM's own part is below `&8000` |
| `&FFFE0000` | The Tube's eight registers, repeated for 64 KB |
| `&FFFF0000` | The ROM, 16 KB, repeated for 64 KB |

The ROM's own part of the RAM:

| Address | What is there |
| --- | --- |
| `&1000` to `&2FFF` | The page tables, which make every address itself |
| From `&3000` | The ROM's code, copied there, and its variables |
| Down from `&8000` | The ROM's stack |

The CPU starts as in every PC since the first, in 16-bit mode, 16 bytes below the top of the first 4 GB. The ROM takes it to 64-bit mode.

The code is **x32**: 64-bit instructions and registers, but 32-bit addresses, as the Tube's protocol and the ROM's table have. The PC's own GCC makes it.

## Keeping time

An emulated co-processor runs as many cycles as Beebium asks for. A real CPU cannot. [The reference projects](REFERENCES.md) suggested two ways round this, and the plug-in combines them:

- **Uses of the Tube take turns.** The CPU stops at each one, and Beebium's thread does it at a known time of the BBC's.
- **Calculation runs freely**, in real time, while the BBC goes on.
- **Between two uses of the Tube, the BBC waits a little for the CPU**: up to 0.2 ms of real time, or 0.1 s in a transfer or an interrupt, when bytes would otherwise be lost.
- **A CPU that reads the same status again and again gets no answer until it changes**, or for a millisecond at most. So waiting for a key costs the PC little: between 0.1 and 0.2 of one processor more than a BBC without a co-processor.

## Speed

ClockSp cannot measure it. It chooses the length of its loops by reading `TIME`, which goes through the Tube, so the loops are too short and it divides by 0. These are its loops and its sums with fixed, longer loops, in MHz of a BBC Micro as fast as this:

| Test | MHz |
| --- | --- |
| Real `REPEAT` | 201,000 |
| Integer `REPEAT` | 120,000 |
| Real `FOR` | 239,000 |
| Integer `FOR` | 122,000 |
| Trigonometry and logarithms | 1,860,000 |
| Procedure call | 161,000 |
| `GOSUB` | 188,000 |

This was one run, with other tests running on the PC. ClockSp's own average for the 68030 with a 68882, at 50 MHz, is 211. The two are not exactly alike, as ClockSp also has a string test that was left out here.

Printing and discs are no faster than on the other co-processors, because the BBC does them.

## Limits

- **Results that depend on time change from run to run.** Calculation takes real time, so another program on the PC can slow it.
- **It cannot be made faster than life.** If Beebium runs the BBC faster than 2 MHz, the CPU does not speed up with it.
- **The BBC can fall behind.** Each use of the Tube is a change from one of the PC's threads to another. A program that did nothing but read `TIME` for 5 seconds took 5.2 seconds on a PC with nothing else to do, and 5.7 on a busy one.
- **There is no debugger** for the CPU in Beebium.
- `make compare` does not include it.
