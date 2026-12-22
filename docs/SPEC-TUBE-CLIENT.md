# Specification 1: the Tube client

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Status: draft 2.** The Tube client is the part of the CoPro ROM that talks to the BBC Micro. This document says what it must send and receive, for anyone writing a client for a new CPU or checking an existing one. Programs do not use it: they use the [MOS API](SPEC-MOS-API.md).

"Must" marks a requirement. "Host" is the BBC Micro. Numbers with `&` are hexadecimal.

## 1. What the hardware layer provides

The client is portable C. For each platform, a small hardware layer gives it eight byte-wide registers, whether the Tube ULA is a real chip or an emulated one.

| Register | Status | Data | To the host | From the host |
| --- | --- | --- | --- | --- |
| R1 | 0 | 1 | OSWRCH, 24-byte queue | Escape and events, 1 byte |
| R2 | 2 | 3 | Calls, 1 byte | Answers, 1 byte |
| R3 | 4 | 5 | Block data, 2 bytes | Block data, 2 bytes |
| R4 | 6 | 7 | Not used by the client | Transfers and errors, 1 byte |

- **Status bit 7**: there is a byte to read. **Status bit 6**: there is room to write. The other bits must be ignored.
- **R3 status bit 7 is different.** It means "register 3 needs attention": there is a byte to read, *or* the last byte written has been taken. It is the same condition that raises the fast interrupt.
- **IRQ** is active while R1 or R4 has a byte from the host. Reading the byte ends it.
- **The fast interrupt** (NMI on most CPUs, FIQ on ARM) is active on R3's condition, but only while the host has turned it on, which it does for transfer types 0 to 3.

The client must read a status register before each byte it reads or writes, except in the two places in section 6 that say otherwise.

## 2. Rules for bytes and blocks

- Multi-byte values have a fixed order, whatever the CPU's own. The client must build and read them one byte at a time.
- **Blocks on R2 go last byte first.** In memory each value in a block is stored low byte first, so a 4-byte value reaches R2 high byte first.
- Strings on R2 go first byte first and end with `&0D`. The client must accept `&0D` or `&00` as the end of a program's string, and always send `&0D`.
- Transfer addresses on R4 go high byte first.

## 3. Starting

After power-on or BREAK the host resets the co-processor. The client must then:

1. Set up its interrupts.
2. Send a start-up message through R1, as OSWRCH does, ended by `&00`.
3. Wait for one byte on R2. `&80` means that the host has sent a language and it is to be entered (section 7). Any other value, normally `&7F`, means there is nothing to enter.

The host does not serve any other call until step 2 is complete.

## 4. Calls

OSWRCH writes its character to R1, and there is no answer. Every other call uses R2. Parts are in the order they are sent; "C" is a byte with the carry flag in bit 7.

| Call | Sent on R2 | Answer on R2 |
| --- | --- | --- |
| OSRDCH | `&00` | C, A |
| OSCLI | `&02`, string | `&7F`, or `&80` to enter code |
| OSBYTE, A below `&80` | `&04`, X, A | X |
| OSBYTE, A of `&80` or more | `&06`, X, Y, A | C, Y, X, with the exceptions below |
| OSWORD, A not 0 | `&08`, A, send length, block, receive length | block |
| OSWORD 0 (read a line) | `&0A`, highest character, lowest character, longest line, `&07`, `&00` | `&FF` if Escape was pressed; otherwise `&7F` and a string |
| OSARGS | `&0C`, handle, 4-byte block, A | A, 4-byte block |
| OSBGET | `&0E`, handle | C, A |
| OSBPUT | `&10`, handle, A | one byte, ignored |
| OSFIND, close | `&12`, `&00`, handle | one byte, ignored |
| OSFIND, open | `&12`, A, string | A |
| OSFILE | `&14`, 16-byte block, string, A | A, 16-byte block |
| OSGBPB | `&16`, 13-byte block, A | 13-byte block, C, A |

- OSFILE's 16 bytes are the load address, execution address, start and end. The name's address is not sent.
- For OSWORD, a length of 0 means that no block is sent or received.
- Every byte of A must be passed on unchanged in both directions.

**OSBYTE exceptions**

| A | What happens |
| --- | --- |
| `&82` (130) | The client must answer this itself with X = 0 and Y = 0, the high half of a co-processor address. The host would give its own, `&FFFF`. |
| `&8E` (142) | Starts a language. The answer is one byte, as for OSCLI. |
| `&9D` (157) | Fast BPUT. There is no answer at all. |

Only one call may be under way on R2. The client must not start another, or call itself from an interrupt.

## 5. Interrupts from R1 and R4

The client must deal with these while a call is waiting on R2, because the host sends them in the middle of calls.

**R1.** Read one byte.

- Bit 7 set: Escape. Bit 6 is the new state of the Escape flag, 1 for set.
- Bit 7 clear: an event. Read three more bytes: Y, X and A. A client that does not support events must still read them.

**R4.** Read one byte.

- Bit 7 set: an error (section 8).
- Bit 7 clear: a transfer of that type (section 6).

A client can wait inside the interrupt for the rest of these bytes only if the Tube chip works without it. If the same processor core also emulates the chip, it must remember how far it has got and leave after each byte.

## 6. Transfers

After the type the client must:

1. Read from R4 the claimer's number, which it can ignore. For type 5 there is nothing more.
2. Read from R4 the 4-byte address.
3. Prepare for the transfer: set up the fast interrupt for types 0 to 3.
4. Read R3's data twice, without looking at its status, to empty it.
5. Read one last byte from R4. **The host waits for this and then starts, so everything must be ready first.**
6. For types 6 and 7, move the 256 bytes at once.

| Type | Direction | Method | Least time the host allows |
| --- | --- | --- | --- |
| 0 | To the host | Fast interrupt, 1 byte each | 24 µs a byte |
| 1 | From the host | Fast interrupt, 1 byte each | 24 µs a byte |
| 2 | To the host | Fast interrupt, 2 bytes each | 26 µs a pair |
| 3 | From the host | Fast interrupt, 2 bytes each | 26 µs a pair |
| 4 | None | Gives the address to enter (section 7) | |
| 5 | None | The Tube is released | |
| 6 | To the host | Polling, 256 bytes | 19 µs, then 10 µs a byte |
| 7 | From the host | Polling, 256 bytes | 10 µs a byte |

- **The host does not check that the client has kept up.** A client that is too slow loses data without any error.
- The host gives no length for types 0 to 3. The client goes on until the next transfer starts.
- In the fast interrupt the client need not look at R3's status: the interrupt itself says that it is time.
- **Polling** for types 6 and 7 means waiting for R3 status bit 7 before each byte, in both directions.
- **Type 6 needs a 257th byte.** After the 256, the client must wait once more and write one byte of any value. The host never uses it. Without it R3 is left empty, which would look like a request for data.
- ADFS uses types 6 and 7 for hard discs, and 0 to 3 for floppy discs.

## 7. Entering code

The host sends code with a transfer, gives its address with type 4, and answers `&80` to the OSCLI, OSBYTE 142 or start-up that caused it. Only that `&80` means "enter". The client must keep the latest type 4 address until then.

The host may send a program written for another processor, a 6502 language for example. By the time the client can check, the code is already in memory. What makes a program acceptable is in the [program interface](SPEC-PROGRAM-INTERFACE.md).

## 8. Errors

An error on the host arrives as a byte of `&80` or more on R4, usually `&FF`. The rest is on R2: one byte to ignore, the error number, and the message, ended by `&00`. The client must read all of it.

**If a call was waiting on R2**, the host has abandoned it and will send no answer. The client must abandon it too, and give the error as its result.

**If no call was waiting**, OSWRCH caused it. The client must keep the error and give it as the result of the next call that can fail, without making that call.

A message longer than the client's buffer must be cut short, but still read to the end.

## 9. Checks

| Check | Test today |
| --- | --- |
| Every call in section 4 | `api`, `files`, `machine`, `programs`, `escape` |
| Transfers from a floppy disc, both ways | `floppy` |
| Transfers from a hard disc, both ways, with a length that is not a multiple of 256 | `disc` |
| Escape while a call waits on R2 | `escape` |
| Errors while a call waits | `api`, `files`, `programs` |
| An error with no call waiting | None |
| Events while calls are made | `api` |
| OSBYTE 130, 142 and 157 | `api` |
| Running on a real Tube ULA | None |

## 10. Where today's ROM differs

Nowhere that is known. It reads events and throws them away, which this document allows.

## 11. Sources

- Acorn's 6502 Tube client ROM, version 1.10, read as machine code: sections 3 to 8. It is the authority for the byte order, the exceptions and the 257th byte.
- PiTubeDirect's `tube-swi.c` and `tube-isr.c`, which agree with it on every call in section 4.
- *New Advanced User Guide*, section 18.8: the times in section 6.
- Beebium's `docs/tube-subsystem.md`: the registers.
- Tube Application Note 004 was not available to read. The sources above quote it.
