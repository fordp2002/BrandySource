# Brandy on PiTubeDirect

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

[PiTubeDirect](https://github.com/hoglet67/PiTubeDirect) makes a Raspberry Pi on the BBC Micro's Tube connector into a co-processor. One of its choices, **Native ARM**, runs programs on the Pi's own CPU. This version of Brandy is for that.

**Status: it works in emulation. It has not yet been tried on a real Pi.** PiTubeDirect's own released software was run on an emulated Pi, joined to a BBC in Beebium. Brandy passes the same tests there as on the other co-processors. [What only a real Pi can show](#what-only-a-real-pi-can-show) is at the end.

PiTubeDirect needs no change. Brandy is an ordinary program on a disc.

## Using it on a real BBC

You need PiTubeDirect **Indigo beta 1**, which is what the tests use, and a disc system for the BBC that takes an ADFS disc.

1. **Build the discs:**

		make fetch
		make CPU=pinative disc

2. **Give one to the BBC.** `build/pinative/brandy.adl` is a 640 KB ADFS floppy, for a real drive or a Gotek. `build/pinative/brandy.dat` and `brandy.dsc` are a 10 MB hard disc. `build/pinative/BRANDY` is the program alone, 203 KB, with load and execution addresses of `&8000`. `BHELP`, beside it, has the text for `HELP`. `BRANDY` alone just fits on one side of an 80-track DFS disc, but that has not been tried.
3. **Choose Native ARM**, which is number 15. The release starts with another. Either change `copro=24` to `copro=15` in `cmdline.txt` on the Pi's SD card, or type this on the BBC and press BREAK:

		*FX 151,230,15

4. The BBC now says `Native ARM Co Processor` and the prompt is `arm>*`. **Type `BRANDY`**.

`QUIT` goes back to the prompt. BREAK starts everything again. PiTubeDirect's own copy of Acorn's ARM BASIC is there as well, as `ARMBASIC`.

To see that all is well, `CHAIN "NUMBERS"` and `CHAIN "MACHINE"` end with `BAD 0`. `CHAIN "CALL"` tests machine code.

## What is different here

- **Memory.** About 196 MB is free.
- **Speed.** Calculation is far faster than the BBC can print. Programs that count to pass the time must use `TIME` or `WAIT`.
- **The smallest numbers are 0 on a first Raspberry Pi and a Zero.** Their floating point unit cannot handle numbers below about 2E-308 by itself. Later Pis can.
- **Machine code** is for a 32-bit ARM. Code for the Archimedes that returns with `MOVS PC, R14` must have `MOV PC, R14` instead. [The program interface](SPEC-PROGRAM-INTERFACE.md), section 7, has the details.
- **A bad `CALL` stops the Pi** until BREAK. PiTubeDirect sends its report to the Pi's serial port, so nothing is on the BBC's screen.
- **An error while output is going to a file** with `*SPOOL`, such as a full disc, comes late. Usually it is a BASIC error like any other. If the program calls the BBC at that moment, the two can be mixed up, and then only BREAK helps. PiTubeDirect takes in an error byte by byte while the program goes on. It would be so for any program.

## How it works

The other versions have our own CoPro ROM. Here PiTubeDirect's supervisor is in charge, with SWIs like those of the Archimedes. `arch/pinative/native.c` is in each program and turns the calls of [our interface](SPEC-MOS-API.md) into those SWIs, so Brandy and the C library are the same as elsewhere.

| Matter | How it is done |
| --- | --- |
| Errors | The supervisor calls the program's error handler and never returns to the call. Ours puts the supervisor's stacks back, or each error would use some up, and then goes back to where the call was made |
| Escape | A handler keeps the flag that Brandy looks at |
| Leaving | The supervisor's own handlers are put back first |
| OSBYTE 130 | Answers 0, as Acorn's client does. PiTubeDirect passes it to the BBC, which answers for itself |
| New machine code | `CALL` and `USR` first use `OS_SynchroniseCodeAreas`, because the Pi has separate caches for code and data |
| The CPU | The code is for the ARMv6 and VFPv2 of the first Pi, which every later one can run |

## Testing without a Pi

	make setup                       once: builds the emulated Pi, among other things
	make CPU=pinative test           the tests that every co-processor has, on a first Pi
	make CPU=pinative MODEL=2 test   the same on a Pi 2
	make test-pi                     what only PiTubeDirect needs tested: BREAK, ARM BASIC, starting programs, late errors
	make CPU=pinative run            to use it

`beebium/tube-pi` is a plug-in for Beebium. It has the parts of a Pi that PiTubeDirect uses, and runs its `kernel.img` or `kernel7.img` unchanged. The CPU emulator is [Unicorn](https://www.unicorn-engine.org/). `make fetch` gets both.

- `PI_CHECK=on` reports any use of memory at an address that some Pis would refuse. It is slow.
- `PITUBEDIRECT=directory` uses another release. Hognose (2022) does not start in the emulated Pi, so it has not been tested. Its source has the same SWIs.
- PiTubeDirect's files contain Acorn's ARM BASIC, so they are not in this repository.
- **Do not give the built plug-in to others.** Unicorn is under GPL-2.0, and Beebium and BrandySource are under GPL-3.0. You may combine them for yourself.

## What only a real Pi can show

- **Caches.** The emulated Pi has none. In PiTubeDirect's source, `CleanDataCache` goes through 128 sets of 4 ways for every later Pi. The Pi 4's data cache has 256 sets of 2, so some of it may be missed there, and new machine code might not be seen.
- **Speed and timing.** The emulated Pi is slower than a real one, and its Tube is exact.
- **The Pi 3, Zero 2 and Pi 4.** They have their own kernels, which have not been run. Their interrupt code was searched for floating point instructions, which would spoil Brandy's numbers. There are none in any of the four kernels.
