# Specification 3: the program interface

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Status: draft 2.** This says how the CoPro ROM loads, enters and ends a program, for people writing start-up code, linker scripts or ROMs for a new CPU. What a program can then ask for is in the [MOS API](SPEC-MOS-API.md).

Everything here is built and tested on the ARM2, the 68000 family, an emulated Raspberry Pi Pico 2 and, as a trial, the PC's own x86-64. What section 7 says about other CPUs is a plan.

## 1. How a program arrives

Loading works as it always has on the BBC Micro. **A program's load and execution addresses are kept with its file in the filing system.** `*NAME` makes the host load the whole file at its load address, and then tell the ROM its execution address. The ROM chooses nothing and moves nothing.

- A program file is an image of memory, made to run at its load address. A linker that writes ELF files needs a further step to turn them into this form, such as `objcopy -O binary`.
- Whoever builds the program gives the file its addresses. They must suit the machine: between `memory_start` and `memory_limit` (section 4).
- The ROM learns of the program only after it is in memory, so it cannot prevent one from loading over something else.

## 2. The header

At its execution address a program has five 32-bit words, in the CPU's own byte order:

| Offset | Contents |
| --- | --- |
| 0 | An instruction that jumps to the start-up code |
| 4 | `&72506F43`, the characters `CoPr` |
| 8 | The oldest table version that the program needs (section 5) |
| 12 | The kind of CPU (section 6) |
| 16 | The calling convention (section 6) |

The host may send a program written for another processor, such as a 6502 language. The ROM must therefore refuse to enter one, and give an error, if:

- the execution address is outside the program's memory, or is not a multiple of 4;
- the number at 4, the CPU or the calling convention is not the ROM's own: `Not a program for this co-processor`;
- the version at 8 is newer than the ROM's: `Program needs a newer co-processor ROM`.

At start-up the ROM must say nothing if the host's own language does not suit it.

## 3. Entry and ending

The ROM enters the header's first word as an ordinary C function:

```c
void entry(const mos_api *api);
```

- The CPU's usual C calling convention applies. On the ARM2 it is APCS-26.
- Interrupts are on. A program that turns them off can lose data: the host allows as little as 24 µs for a byte (see the [Tube client](SPEC-TUBE-CLIENT.md), section 6).
- The stack is the ROM's and has at least 1 KB free. A program that needs more must move the stack into its own memory. Start-up code does this.
- The program's zero-initialised data has *not* been cleared. Start-up code does this too.

A program ends by calling `api->exit()`, which does not return, or by returning from `entry`. The ROM then starts its `*` prompt again. It does not close the program's files, change the screen mode or acknowledge Escape. There is no result code, because nothing would read it.

## 4. Memory

Everything from `memory_start` up to `memory_limit` is for programs. The rest belongs to the ROM. Nothing enforces this, and loading one program does not protect another.

A platform must leave at least 256 KB free for BASIC programs after the ROM, Brandy and their data.

## 5. The table

`mosapi.h` declares the table as `mos_api`. Its fields are, in order:

| Field | Type | Meaning | From version |
| --- | --- | --- | --- |
| `version` | `unsigned int` | This table's version | 1 |
| `size` | `unsigned int` | Its size in bytes | 1 |
| `memory_limit` | `unsigned int` | The first address after the program's memory | 1 |
| `command_line` | `const char *` | The command that started the program, ended by `&0D` | 1 |
| `escape_flag` | `volatile unsigned char *` | See the MOS API, section 3 | 1 |
| `exit` to `osfind` | Functions | The MOS API | 1 |
| `memory_start` | `unsigned int` | The first address that a program may use | 2 |
| `machine` | `unsigned int` | The kind of CPU (section 6) | 2 |
| `abi` | `unsigned int` | The calling convention (section 6) | 2 |
| `cpu` | `unsigned int` | The exact CPU: 2 for an ARM2; 6, 7 or 8 for a Raspberry Pi's ARMv6, ARMv7 or ARMv8; 33 for a Pico 2's Cortex-M33; or 68000, 68010, 68020, 68030 or 68040 | 3 |
| `features` | `unsigned int` | What else the CPU has: 1 for a floating point unit, 2 for an MMU, 4 for caches. Add them together | 3 |
| `new_code` | Function | `void new_code(void *address, unsigned int length)`. To be called after writing instructions to memory and before running them, as a cache may hold what was there before. The instruction cache of a 68020 or 68030 is on when a program starts | 3 |
| `on_exception` | Function | See below | 3 |

`command_line` is what was typed, so it can begin with `*`, spaces, `/` or `RUN`. The C library's start-up code turns it into `argc` and `argv`. For a program started by OSBYTE 142 it is empty.

**Exceptions.** When the CPU cannot obey an instruction, the ROM prints what happened and where, and ends the program. A program can deal with it instead:

```c
void on_exception(void (*handler)(const mos_error *error));
```

- `handler` is called with a description of the exception. The number is 18 for a division by 0 and 255 for any other. Not every CPU has an exception for division by 0: the ARM has no instruction to divide.
- It runs on the ROM's stack, with interrupts on. It cannot return to the program, but can use `longjmp()`. If it returns, the ROM does as it would have without it.
- PiTubeDirect can also be late with an error from the BBC, when no call is under way to return it. `handler` is then called with that error, whose number is the BBC's.
- It is called once. The program must call `on_exception` again to be told of the next. `NULL` cancels it.
- It ends with the program.

**Changing the table**

- New fields go only at the end. A field never moves or changes its meaning, and is never removed.
- Each change adds 1 to `version`.
- A program that can do without a newer field must check `version` before using it.

## 6. Which CPU this is

`machine` uses the numbers that ELF already gives to CPUs, so none need be invented.

| CPU | `machine` |
| --- | --- |
| 68000 family | 4 |
| ARM, 32-bit and 26-bit | 40 |
| x86-64 | 62 |
| ARM, 64-bit | 183 |
| RISC-V | 243 |

`abi` is 0 for the CPU's standard C calling convention. There are three other values so far: 1 for APCS-26 on 26-bit ARMs, 2 for x32, which is x86-64 with 32-bit addresses, and 3 for the standard ARM convention on a processor that has only Thumb code.

## 7. `CALL` and `USR` in BASIC

These follow BBC BASIC on the Archimedes, as the *BBC BASIC Reference Manual* describes it under `CALL`.

### The parameter list

`CALL address, variable, …` gives the machine code a list with two words for each variable: the address of its value, and its type. **The list is in reverse order**, so the first entry is the last variable. The list's address is valid even if there are no variables.

| Type | In BASIC | The address is that of |
| --- | --- | --- |
| `&00` | `?x` | A byte |
| `&04` | `!x`, `x%`, `x%(n)` | A 4-byte integer |
| `&05` | | A 5-byte real. Not used: Brandy's reals are 8 bytes, as in BASIC VI |
| `&08` | `\|x`, `x`, `x(n)` | An 8-byte real, in the CPU's own form |
| `&80` | `x$`, `x$(n)` | A string information block |
| `&81` | `$x` | A string ended by `&0D` |
| `&100` + type | `x%()`, `x()`, `x$()` | A word holding the address of an array |

- **A string information block** is 5 bytes: the string's address, in the CPU's own byte order, and its length. It need not be at a multiple of 4.
- **An array** begins with one word for each subscript, its largest value plus 1, then a word of 0, the total number of elements, and the elements. If the word that should hold the array's address is less than 16, the array has not been dimensioned.
- `!x`, `|x` and `$x` can be at any address. Every other integer and real is at a multiple of 4, in the CPU's own byte order.

The code can change any of these:

- **Numbers and numeric arrays** are the variables themselves, not copies. It must not change the words before an array's elements.
- **A string** can be changed where it is, or made shorter by changing the length in its block. To make it longer, the code puts the new string somewhere else and changes both the address and the length. BASIC copies the string when the code returns, so the string accumulator will do. Exchanging the blocks of two strings exchanges the strings, which is a quick way to sort an array.
- The blocks and the parameter list are made for one `CALL`. Their addresses mean nothing after it.

These are errors in BASIC, and the code is not entered:

| Cause | Number |
| --- | --- |
| A string longer than 255 characters, also in an array | 19 |
| A 64-bit integer or a byte variable (`x%%`, `x&`, `]x`), or an array of them. They have no Archimedes type | 6 |
| An array that has not been dimensioned | 14 |
| More than 64 variables | 31 |
| An address that is not a multiple of 4 (of 2 on the 68000 and in Thumb code; any will do on x86-64), or is outside BASIC's workspace and what is above it | 242 |

### On 26-bit ARM

| Register | At entry |
| --- | --- |
| R0 to R7 | `A%` to `H%` |
| R8 | The ROM's table (`api`). On the Archimedes, BASIC's workspace |
| R9 | The parameter list |
| R10 | The number of parameters |
| R11 | BASIC's string accumulator, 256 bytes |
| R12 | Undefined. On the Archimedes, the current statement |
| R13 | A full, descending stack, with at least 16 KB free |
| R14 | The return address |

- The code returns with `MOV PC, R14` or `MOVS PC, R14`. It can change every register except R13.
- **To report an error from `CALL`**, it returns with V set and R0 pointing to the error: a word with its number, then the text ended by 0. `ORRS PC, R14, #&10000000` does that. V is clear at entry, so `MOVS PC, R14` means no error. `MOV PC, R14` leaves V as the code's last arithmetic or comparison set it, so `MOVS` is safer. BASIC ignores V if R0 is not a possible address.
- The table's functions give errors in another form, with a byte for the number. The code must copy such an error to report it.
- `USR` returns R0. It has no parameters, and ignores V.
- R14 does not point to the Archimedes' table of BASIC's own values and routines. Those are the inside of Acorn's interpreter. Machine code that uses them will not work.
- There are no SWIs. Machine code that calls the operating system must use the table in R8.

### On 32-bit ARM, for PiTubeDirect

The registers are those of the 26-bit ARM, with these differences:

- The code returns with `MOV PC, R14` or `BX R14`. `MOVS PC, R14` is not possible: the flags are no longer in R14.
- **To report an error from `CALL`**, it returns with V set and R0 pointing to the error, as before. `MSR CPSR_f, #&10000000` sets V. It is clear at entry, but `CMP`, `ADDS` and `SUBS` can set it. `CMP R0, R0` clears it.
- **Reals have their low word first**, the other way round from the ARM2.
- R13 is a multiple of 8, and must be so when the code calls one of the table's functions. They keep R4 to R11, and can change the floating point registers S0 to S31, of which the code need save none.
- PiTubeDirect has SWIs like the Archimedes', which the code can use. An error in one never returns to the code, unless it uses the X form.
- An instruction that the CPU cannot obey stops the Pi until BREAK. That includes most of the code written for an Archimedes that puts flags in R15.

### In Thumb code, for the Raspberry Pi Pico 2

The registers are those of the 26-bit ARM, with these differences:

- The code is Thumb code, and is called at an even address. BASIC sets the bottom bit that the processor needs. `CALL code%+1` is an error.
- The code returns with `BX R14`, or by loading R15 from the stack.
- **To report an error from `CALL`**, it returns with V set and R0 pointing to the error, as before. V is clear at entry, but `CMP`, `ADDS` and `SUBS` can set it. `CMP R0, R0` clears it.
- **Reals have their low word first**, the other way round from the ARM2.
- R13 is a multiple of 8, and must be so when the code calls one of the table's functions. They keep R4 to R11.
- The code can use the double-precision coprocessor. The ROM never does, so an interrupt leaves it alone.
- `!x` and `|x` can be at any address, which `LDR` and `STR` accept, but `LDM`, `STM`, `LDRD` and `STRD` do not.
- A division by 0 by `SDIV` or `UDIV` is BASIC's error 18. This has not been tested, as the emulator does not stop for it.

### On the 68000 family

The same values are in registers, in the same order as on the ARM.

| Register | At entry |
| --- | --- |
| D0 to D7 | `A%` to `H%` |
| A2 | The ROM's table (`api`) |
| A3 | The parameter list |
| A4 | The number of parameters |
| A5 | BASIC's string accumulator, 256 bytes |
| A0, A1, A6 | Undefined |
| A7 | The stack, with the return address on it, and at least 16 KB free |

- The code returns with `RTS`. It can change every register except A7. The table's functions keep A2 to A6 and D2 to D7, and `TRAP #12` keeps them all, so the values in A2 to A5 last through calls to either.
- The code must be at an even address.
- **To report an error from `CALL`**, it returns with V set and D0 pointing to the error: a 16-bit number, then the text ended by 0. That is what `TRAP #12` gives, so code can return such an error as it is. Otherwise `ORI #2, CCR` sets V. It is clear at entry, and `MOVE` and `TST` clear it. BASIC ignores V if D0 is odd or not a possible address.
- `USR` returns D0. It has no parameters, and ignores V.
- A division by 0 in the code is BASIC's error 18. Any other exception ends BASIC.
- **`!x` and `|x` may be at an odd address**, where the CPU cannot read a word. `!x` also has its low byte first, as `!` has on every CPU, while `x%` and `x%(n)` are in the CPU's own order. Both are type `&04`, so the code cannot tell which it has been given.

### On x86-64

| Register | At entry |
| --- | --- |
| EAX, EBX, ECX, EDX, ESI, EDI, R8D, R9D | `A%` to `H%` |
| R10 | The ROM's table (`api`) |
| R11 | The parameter list |
| R12 | The number of parameters |
| R13 | BASIC's string accumulator, 256 bytes |
| RBP, R14, R15 | Undefined |
| RSP | The stack, with the return address on it, and at least 16 KB free |

- The upper half of each register is 0. The code runs in 64-bit mode, and returns with `RET`. It can change every register except RSP.
- The table's functions are C functions with the x32 convention: values in EDI, ESI, EDX and so on, and RSP a multiple of 16 before the `CALL`. They can change R10 and R11, but keep R12 and R13. RSP is 8 more than a multiple of 16 at entry, so one `PUSH` puts it right.
- **To report an error from `CALL`**, it returns with the overflow flag set and EAX pointing to the error: a word with its number, then the text ended by 0. Overflow is clear at entry, but arithmetic can set it, so code that has no error to report should end with `TEST EAX, EAX`, which clears it.
- `USR` returns EAX. It has no parameters, and ignores overflow.
- A division by 0 in the code is BASIC's error 18. Any other exception ends BASIC.

### On other CPUs

The nearest thing to these is to be found for each CPU: the first eight values in registers, then the table, the list, the count and the string accumulator.

BASIC calls `new_code` before every `CALL` and `USR`, for CPUs with an instruction cache.

### The 6502's addresses

As on the Archimedes, the 6502's addresses for the operating system are kept, with `A%`, `X%` and `Y%` as the registers. This part is built. Brandy accepts `&FFE0` OSRDCH, `&FFE3` OSASCI, `&FFE7` OSNEWL, `&FFEE` OSWRCH, `&FFF1` OSWORD, `&FFF4` OSBYTE and `&FFF7` OSCLI. Any other address from `&FFC0` to `&FFF7` does nothing.

## 8. Rules for portable C

The ROM, the Tube client and the C library must compile with GCC 3.4, the oldest compiler in use. That means C99, without:

- variable-length arrays and `alloca`, which that compiler gets wrong on the ARM2 when it optimises;
- anything that depends on byte order, or on reading a value at an address that is not a multiple of its size.

New interfaces should use `<stdint.h>` types.

## 9. The ARM2 platform

| Item | Value |
| --- | --- |
| `memory_start` | `&8000` |
| `memory_limit` | `&200000` or `&400000` |
| `machine`, `abi` | 40, 1 |
| Mode at entry | SVC, 26-bit |
| R0 at entry | `api` |
| Brandy's load and execution addresses | `&8000`, `&8000` |

### The 68000 platform

| Item | Value |
| --- | --- |
| `memory_start` | `&8000` |
| `memory_limit` | `&100000`, `&3E0000` or `&FE0000` for 1, 4 or 16 MB. On a 68020 or 68030, `&100000`, `&400000` or `&1000000` |
| `machine`, `abi` | 4, 0 |
| Mode at entry | Supervisor, with the interrupt mask at 0 |
| `api` at entry | On the stack, above the return address |

A program must not read the status register, and must touch no odd address with more than a byte, so that it runs on the whole family.

**Calls by `TRAP #12`.** Machine code can also call the operating system with `TRAP #12`, without the table. This is an addition for the 68000 family: C programs should use the table. The numbers and registers are those of Acorn's SWIs, as [published for 68000 second processors](https://beebwiki.mdfs.net/68000_Second_Processor):

- A0 is the number, and D0 to D7 are R0 to R7.
- A call that works returns with V clear. C is clear unless the table below says otherwise.
- **A call that fails returns with V set** and D0 pointing to the error: a 16-bit number, then the text ended by 0. It stays valid until the next failing call. The X bit, `&20000` in the number, makes no difference: the ROM has no error handler to call instead.
- Every register that is not a result keeps its value, A0 too.

| Number | Call | Given | Results |
| --- | --- | --- | --- |
| `&00` | `OS_WriteC` | D0 character | |
| `&01` | `OS_WriteS` | A string after the instruction, ended by 0 | Goes on at the next even address after it |
| `&02` | `OS_Write0` | D0 string ended by 0 | D0 the address after the 0 |
| `&03` | `OS_NewLine` | | |
| `&04` | `OS_ReadC` | | D0 character; C set for Escape |
| `&05` | `OS_CLI` | D0 command | As `oscli`: does not return if it runs a program |
| `&06` | `OS_Byte` | D0, D1, D2 as A, X, Y | D1, D2 and C as `osbyte` gives them |
| `&07` | `OS_Word` | D0 number, D1 block | The block. The lengths are those in the MOS API, section 3. Number 0 is an error |
| `&08` | `OS_File` | D0 action, D1 name, D2 to D5 the control block | D0, D2 to D5 |
| `&09` | `OS_Args` | D0 action, D1 handle, D2 value | D2, and D0 if the handle is 0 |
| `&0A` | `OS_BGet` | D1 handle | D0 byte; C set at the end of the file |
| `&0B` | `OS_BPut` | D0 byte, D1 handle | |
| `&0C` | `OS_GBPB` | D0 action, D1 handle, D2 address, D3 count, D4 pointer | D2 to D4; C set if not all was transferred |
| `&0D` | `OS_Find` | D0 mode, D1 name, or handle if the mode is 0 | D0 handle, unless the mode is 0 |
| `&0E` | `OS_ReadLine` | D0 buffer, D1 longest line, D2 and D3 lowest and highest character | D1 length; C set for Escape |
| `&10` | `OS_GetEnv` | | D0 command line, D1 `memory_limit` |
| `&11` | `OS_Exit` | | Does not return |
| `&2C` | `OS_ReadEscapeState` | | C set if there is an Escape to acknowledge |
| `&6E` | `OS_SynchroniseCodeAreas` | D0 = 1, D1 and D2 the first and last words of new code; or D0 = 0 for anywhere | As `new_code` |
| `&100` to `&1FF` | `OS_WriteI` | The character is the number's low byte | |

Any other number gives error `&1E6`, `No such SWI`. Names and commands end with `&0D` or 0. The command line ends with `&0D`, not 0 as on the Archimedes, and `OS_GetEnv` does not give the time the program started.

### PiTubeDirect

| Item | Value |
| --- | --- |
| `memory_start` | `&8000` |
| `memory_limit` | A little below `&C800000`, for 200 MB |
| `machine`, `abi` | 40, 0 |
| Mode at entry | User, 32-bit |
| At entry | As PiTubeDirect enters any program |

There is no ROM of ours here. [Each program has a layer of its own](PITUBEDIRECT.md) that makes the table from PiTubeDirect's SWIs, so a program for our ROM will not run, nor one of these on our ROM.

### The Raspberry Pi Pico 2

| Item | Value |
| --- | --- |
| `memory_start` | `&20004000` |
| `memory_limit` | `&20080000` |
| `machine`, `abi` | 40, 3 |
| Mode at entry | Thread mode, privileged, on the main stack |
| R0 at entry | `api` |
| Brandy's load and execution addresses on a disc | `&4000`, `&4000` |

The ROM adds `&20000000` to any address below `&82000` that comes from the BBC, because a DFS disc has only 18 bits for one. The header's first word has a Thumb branch.

A program may turn interrupts off with `BASEPRI`, but not with `PRIMASK`, as the Tube chip is software and is run by the most urgent interrupt. [The plan](PLAN-PICO2.md) has the rest.

### The x86-64 platform

| Item | Value |
| --- | --- |
| `memory_start` | `&8000` |
| `memory_limit` | `&400000`, `&1000000` or `&4000000` for 4, 16 or 64 MB |
| `machine`, `abi` | 62, 2 |
| Mode at entry | 64-bit, with the highest privilege and interrupts on |
| EDI at entry | `api` |

[A co-processor with the PC's own CPU](PLAN-AMD64.md) has the board's memory map.

## 10. Checks

| Check | Test |
| --- | --- |
| A program starts, ends and can be started again | `quit` |
| It sees the right amount of memory | `least_memory`, `most_memory` |
| A program loads and runs at another address, `&100000` | `api` |
| The table's version, size and values | `api` |
| New machine code, and exceptions | `api` |
| Programs for something else, for another CPU, or needing a newer ROM are refused | `api` |
| `TRAP #12` on the 68000: each call, its flags, and registers kept | `trap` |
| `CALL` and `USR` to machine code: registers, each type of variable, changing them, and errors | `call` |
| A full 64 variables, and code that uses all of the 16 KB of stack | None |

## 11. Changes from draft 1

The project plan had the ROM load ELF files and choose where they go. The owner decided on 22 December 2026 to keep to the filing system's addresses, so ELF loading and relocation have gone. `CALL` now follows the Archimedes in place of the plan's own form. The three fields of version 2 are in the ROM, with `memory_start` now meaning the lowest address for programs.

Version 3 of the table came with the 68000: `cpu`, `features`, `new_code` and `on_exception`. So did `TRAP #12`, so a program that uses it must ask for version 3.

## 12. Sources

- *BBC BASIC Reference Manual*, Acorn, keyword `CALL`: section 7.
- Acorn's 6502 Tube client ROM, version 1.10: how a program arrives and is entered.
