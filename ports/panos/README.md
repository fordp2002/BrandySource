# Panos on our co-processors

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.

Panos is Acorn's operating system for the 32016 Second Processor. [drdpj has written it again in C](https://github.com/drdpj/panos).
Here that source is compiled, unchanged, for our co-processors, and uses the real BBC for its screen, keyboard, clock and discs.

**So far it has its own prompt and commands, on `CPU=amd64` only. It cannot run programs from the disc yet.** It
uses only ADFS, as Panos always did, and is best with a hard disc. Nor has it been
tried on real hardware. [The study](../../docs/PANOS-STUDY.md) has the plan for the rest.

## Using it

	make CPU=amd64 panos
	make CPU=amd64 run

The first gets Panos's source from GitHub, and puts two files on `build/amd64/brandy.dat`: `PANOS`, and `!PError`, its error
messages, which it cannot start without. At the co-processor's `*` prompt:

	PANOS

Some things to try:

	dir
	save hello-text some text
	cat hello-text
	copy *-text store:*-text
	pc:dir pc:
	.help
	.quit

- A file `NAME-TYPE` is kept as `NAME` in the directory `_TYPE`, as Acorn's Panos did.
- `store:` is a disc in memory. `pc:` has the commands that are a part of Panos.
- `.quit` goes back to the `*` prompt.
- If the disc has a command file `!Panos`, Panos obeys it when it starts.

`make CPU=amd64 test-panos` types commands at it in Beebium, on a Master and a Model B, and checks what they print.

## What does not work

- **Programs from the disc**, ours or Acorn's. Acorn's are 32016 machine code, and will only ever run on a 32016.
- **ADFS drives above 3.** With a hard disc, a floppy is drive 4, so it cannot be reached. Panos's source has this limit.
- **Events other than Escape**, as our ROM does not pass them on. So the command `watch` shows no keys.
- **The BBC's memory.** Loading a file there, or saving one from it, is refused.
- **Where an error was signalled** is given as address 0. For a CPU exception the address is right.

## How it is made

| File | In place of |
| --- | --- |
| `start.c` | Panos's `system/system.c`, which starts everything |
| `machine.c` | Its `system/machine.c`, `system/clock.c` and `io`, which imitate a BBC |
| `filing.c` | Its `disc/adfs*.c` and `disc/fat*.c`, which read discs themselves |
| `running.c` | Its `cpu` and `programs`, which interpret 32016 code |

`panos.mk` has the rules, and says which of Panos's own files are used. They are fetched at a fixed commit. Changes to
them are offered to their owner, and none are kept here. We give out no copy of Panos: its design and messages are Acorn's.
