# Panos on a real Master: where things stand

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.*

**Panos runs on a real BBC Master with the 32016 of an FPGA co-processor.** It works, but from a floppy it is slow, and that 32016 has no working floating point. There is now a build without it, whose arithmetic is right on the Master. **Panos itself, built that way, is on the test disc but has not been started there yet.**

## What has been tested

The Master has MOS 3.53, a Gotek as its floppy drive, and a Matchbox FPGA co-processor with 2 MB. A One ROM works it from the PC.

| | In Beebium | On the Master |
| --- | --- | --- |
| Panos and our seven small test programs, built with `CPU=ns32016` | All pass | All pass but `s3sums`, which uses floating point |
| Saving files, after the change for register 3 | Passes | Passes, from a floppy |
| `arith`, built with `CPU=ns32016soft` | Passes | **All 11 lines are right** |
| `arith`, built with `CPU=ns32016` since the new check | Passes | Stops with a message, as it should |
| Panos and the small programs, built with `CPU=ns32016soft` | All pass | **Not run yet** |
| Files on a hard disc | Pass | **Not run yet**: it had only a floppy |

## What the real machine showed

- **Register 3 of the FPGA's Tube holds one byte for the BBC**, where Acorn's chip holds two. Saved files were spoilt. The supervisor now finds out which it has when it starts.
- **The FPGA's 32016 has no floating point arithmetic.** It accepts the instructions, but add, subtract, multiply, divide and convert give 0. Moving and negating work. `CPU=ns32016soft` uses none of them. A program for `CPU=ns32016` now multiplies 2 by 3 when it starts, and stops if that is not 6.
- **A floppy is slow for Panos.** It takes about 22 seconds to find each command that is not built in.

## PiTubeDirect's own 32016

This is another way to try it, and has floating point. **Nothing of ours has run on it yet.** This is from reading its source, at the version that Indigo beta 1 was made from:

| | What it means for us |
| --- | --- |
| It has the arithmetic of a 32081 | `CPU=ns32016` should do. That is not tested |
| Its register 3 holds one byte | We allow for that already |
| Exceptions are written to its log, and the program goes on | No error for a whole number divided by 0 |
| Comparing with a NaN does not set the L flag | Some of those comparisons will be wrong. `CPU=ns32016soft` avoids it |

It could not be tried in Beebium. Pandora starts there, but `*LOAD` of a 1 KB file never ends, before any of our code is used. PiTubeDirect's Z80 and ARM2 stop in the same place, and only its Native ARM works. So the fault is probably in our emulated Raspberry Pi, `beebium/tube-pi`, which was made for the Native ARM.

## What to do next

1. **Start Panos on the Master** and run the small programs. All eight files are on the disc, and were read back and compared. This takes about ten minutes.
2. **Then one of these:**
	- **The Pi1MHz as a hard disc.** Its card is ready, with the build without floating point: [the study](PI1MHZ-STUDY.md) has the steps. This is the only way to test our 32016 code for hard discs on the FPGA.
	- **A real PiTubeDirect**, with its 32016 (co-processor 13) and then its Native ARM (15).
	- **Mend the emulated Pi**, so that PiTubeDirect's 32016 can be tested without one.
