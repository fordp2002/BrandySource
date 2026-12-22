# Plan for the Raspberry Pi Pico 2

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Status: a plan. Nothing here has been built or tried on a Pico 2.**

A Pico 2 or Pico 2 W, wired to a Tang Nano 20K that runs [BeebFPGA](https://github.com/hoglet67/BeebFpga), becomes a co-processor with our CoPro ROM and Brandy. It can become a 6502 co-processor instead. Both are kept in its flash.

## Aims

1. **Brandy on the Pico's own processor**, a Cortex-M33, with at least 256 KB free for BASIC programs.
2. **A 6502 co-processor as another mode**, from [PicoTube](https://github.com/dp111/PicoTube).
3. **The same wiring as PicoTube**, so that either project's software runs on the same board.
4. **3.3 V first.** A real BBC Micro uses 5 V, and comes later.

## What exists already

| | What it gives us |
| --- | --- |
| BeebFPGA | An external Tube connection, meant for PiTubeDirect, at 3.3 V |
| PicoTube, `master` | A fast 6502 and a Tube chip in software, for the first Pico |
| PicoTube, `pico2` branch | The same on a Pico 2. David Banks added it in December 2025 |
| Our ROM and Brandy | They need a new directory in `arch`. Brandy already compiles for this processor, and runs in 512 KB on the others |

So the bus and the Tube chip have been solved once, by the people who wrote PiTubeDirect. The new work is running our ROM beside them.

## The wires

There are 15 signals, plus ground. The Pico's pins are PicoTube's. The Tang Nano 20K's are the FPGA pin numbers in the `pitube` version of BeebFPGA's `dev` branch.

| Signal | Pico GPIO | Pico pin | Tang Nano 20K pin |
| --- | --- | --- | --- |
| D0 | 0 | 1 | 27 |
| D1 | 1 | 2 | 26 |
| D2 | 2 | 4 | 29 |
| D3 | 3 | 5 | 28 |
| D4 | 4 | 6 | 77 |
| D5 | 5 | 7 | 31 |
| D6 | 6 | 9 | 30 |
| D7 | 7 | 10 | 25 |
| A0 | 8 | 11 | 15 |
| A1 | 9 | 12 | 18 |
| A2 | 10 | 14 | 19 |
| Read, not write | 11 | 15 | 16 |
| Reset, active low | 12 | 16 | 20 |
| Tube select, active low | 13 | 17 | 17 |
| 2 MHz clock | 14 | 19 | 71 |
| Ground | | 3, 8, 13, 18 | Any ground |
| Messages out, for the serial adapter | 16 | 21 | |

The Pico 2 W's wireless part uses none of these.

Use several grounds and short wires.

**The Tang Nano 20K's settings.** The VGA version has no external Tube, so use the `pitube` one. BeebFPGA's jumper 2 turns the co-processor on, and jumper 3 chooses the external one. On a Master, the external Tube is used when `*CONFIGURE EXTUBE` is set.

The PYNQ-Z2, the ZX Spectrum Next and others also have, or could have, an external Tube. They are not targets for now.

**Time for each access.** The clock is high for 250 ns. BeebFPGA takes the data as it falls, so the Pico has about 230 ns to answer a read. That is 34 of its cycles at the standard 150 MHz. The address and Tube select are ready about 230 ns before the clock rises. These figures come from reading BeebFPGA's source, not from a measurement.

**Voltage.** The RP2350's pins accept 5 V while the Pico has power, but not otherwise. A real BBC Micro should still have a level shifter. BeebFPGA needs none.

## How the Pico is shared out

| Part | Runs on |
| --- | --- |
| The bus: watching the clock and answering reads | Core 1, which does nothing else |
| The Tube chip: its queues, status and interrupts | Core 0, as the most urgent interrupt |
| The Tube client's own interrupts | Core 0, less urgent |
| BASIC | Core 0, the rest of the time |

The first two are PicoTube's method. Its other method, which uses the Pico's PIO for the bus, is there as a second choice. David Banks's note on it says there is currently no good reason to use it.

**This settles an earlier worry.** Our client waits inside its interrupts, which cannot work on a Raspberry Pi, where the Tube chip needs the same interrupt. A Cortex-M33 lets a more urgent interrupt break into another. So the Tube chip goes on working while our client waits, and the client need not change.

The Tube chip raises the client's interrupts by software: one for IRQ, and a more urgent one for NMI, which carries file data.

## Memory

| Address | Size | Use |
| --- | --- | --- |
| `&20000000` | 16 KB | The ROM's code, variables and stack |
| `&20004000` | 496 KB | Programs |
| `&20080000` | 8 KB | The bus and the Tube chip, in two banks of their own so that BASIC cannot slow them |

| Use of the 496 KB | KB | Where the figure comes from |
| --- | --- | --- |
| Brandy | 148 | Compiled and measured, but not linked with the C library's Pico part |
| Its strings | 16 | Its settings for a small machine |
| Kept for the C library | 24 | The same |
| Stack | 32 | The same |
| **Left for BASIC programs** | **276** | |

The 16 KB for the ROM is an allowance. The shared part of the ROM compiles to 3 KB of code and 1.2 KB of variables. **Every build must check that at least 256 KB is left.**

**Brandy from flash** would leave about 415 KB. It would be slower, by an amount that has to be measured. It is a later choice, not the plan.

**Load addresses.** They come from the filing system, as on the other co-processors. A DFS catalogue has only 18 bits for an address, so it cannot hold `&20004000`. The ROM therefore adds `&20000000` to any address below `&82000`. A file at `&4000` on the disc loads at `&20004000`. Nothing else is lost, as the Pico's own ROM is at those low addresses and cannot be written to.

## Modes

Each mode is a separate program in flash, which is copied to RAM and then has all of it. They cannot disturb each other, and more can be added: 4 MB is far more than these need.

| Number | Mode |
| --- | --- |
| 0 to 3 | 6502, as in PicoTube and PiTubeDirect |
| 15 | Our ROM, for Brandy. This is PiTubeDirect's number for its Native ARM |

- **To change mode:** `*FX 151,230,n`, then BREAK. PiTubeDirect and PicoTube both work this way already.
- **At power-up:** the mode that was last saved in flash. Saving needs a command of its own, so that trying a mode does not wear the flash. Its form should be agreed with PicoTube's authors.
- **If a saved mode fails:** holding the BOOTSEL button at power-up lets a PC replace the software, as on every Pico.

PicoTube's 6502 needs a small change: it now turns itself off when any other number is chosen.

**Acorn's code.** The 6502 mode needs Acorn's 6502 Tube ROM, which PicoTube contains. We do not commit or publish Acorn's code, so our build would fetch it with PicoTube. A ready-made file with the 6502 mode in it must not go on our GitHub page.

## Testing without a Pico

| What | How |
| --- | --- |
| The ROM, C library and Brandy | A plug-in for Beebium, like the one for the Pi: the emulator Unicorn runs the processor's code, with Beebium's own Tube chip. Every existing test then runs. A trial of a few instructions, with floating point and a call to the ROM, gave the right answers |
| Our Tube chip in C | On the PC, with the same random reads and writes given to it and to Beebium's, and every answer compared |
| The bus, two cores together, flash and speed | **Only on a real Pico 2** |

The tests cannot tell us about the last row, and that is where the most difficult faults will be.

## Steps

1. **Wiring trial.** Build PicoTube's `pico2` branch as it is, and run it as a 6502 co-processor. This proves the board and wires before any of our code is involved.
2. **Beebium plug-in and ROM.** `arch/pico2` and `beebium/tube-pico2`, to the `*` prompt.
3. **C library and Brandy**, with every test, and the check on memory.
4. **Tube chip**, tested against Beebium's.
5. **First run on the Pico**: the bus, the Tube chip and our ROM, to the `*` prompt.
6. **Brandy on the Pico**, with the test programs loaded from BeebFPGA's disc.
7. **Modes**: both programs in one file, changing between them, and saving the choice.
8. **Measure and document**: speed at 150 MHz and at PicoTube's 266 MHz, Brandy from flash, and the processor's help with double-precision arithmetic.

Steps 2 and 3 come first. Step 1 needs only the hardware, so it can be done at any time.

**Later:** the Pico's RISC-V processor, and a real BBC Micro. The datasheet allows one Arm and one RISC-V core to run together, but they need separate programs, and it says that the uses are limited.

## Risks

| Risk | What to do |
| --- | --- |
| A read is answered too late | Core 1 does nothing but the bus, from its own bank of RAM. Raise the speed to 266 MHz, as PicoTube does |
| Written data is missed. BeebFPGA stops driving it at the moment the clock falls, and PicoTube reads it just after. A real 6502 holds it a little longer | Use the last reading taken while the clock was still high |
| The next access comes before the Tube chip has dealt with the last | It is the most urgent interrupt, and code that turns interrupts off must be very short. Measure the longest delay |
| Not enough memory | The check at every build, then Brandy from flash |
| Double-precision help is not in the emulator | Use ordinary software arithmetic first, which the tests cover. Try the other on the Pico, with the same tests of arithmetic |
| Early Pico 2 chips leak current on input pins (fault E9), so a floating wire can read as 1 | Every wire is driven by the FPGA, except the data wires between accesses, which are not read then. Do not depend on the chip's own pull-down resistors |

## To agree with others first

With David Banks (hoglet67) and dp111, before building on PicoTube:

- **Its licence.** It has no licence file. The 6502 part says LGPL 3 or later, and other files come from PiTubeDirect, which is GPL 3. Either would suit us, but it should be stated.
- **Whether they would like our mode in PicoTube**, instead of a separate project that includes theirs.
- **The number for our mode, and the command that saves it.**

## Decided by the owner

- The Tang Nano 20K is the only FPGA board for now.
- The Pico is a plain Pico 2 or a Pico 2 W.
- There is a serial adapter for its messages.
- It is to work in Beebium first.

## Sources

- [RP2350 datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf): memory, 5 V, double-precision help, mixed cores, faults
- [Pico 2 datasheet](https://datasheets.raspberrypi.com/pico/pico-2-datasheet.pdf): flash and BOOTSEL
- PicoTube `21d8038` (`pico2`) and `0beafb9` (`master`): `tube-defs.h`, `tube.S`, `tube-ula.c`, `tube-client.c`, `bus6502.pio`
- BeebFPGA `f0c99eb` (`master`) and `fb69f6a` (`dev`): `bbc_micro_core.vhd` and each board's own file
- [Why Brandy is so big](SIZE-STUDY.md)
