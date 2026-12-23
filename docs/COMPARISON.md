# Four BASICs compared

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.

`make compare` runs the same tests in Beebium 0.27.0 on four machines, all with a Master 128 as host:

| Name | Co-processor | BASIC |
|---|---|---|
| `basic4` | The Master's internal 65C102 | Acorn's BASIC IV |
| `arm` | ARM Evaluation System | Acorn's ARM BASIC, V 1.00 |
| `brandy` | The same ARM with multiply, and our ROM | Our Matrix Brandy |
| `br68000` | Our 68000 at 8 MHz, and our ROM | Our Matrix Brandy |

It compares what each test prints, and the calls each makes to the BBC Micro, which it takes from
Beebium's trace of the Tube. The tests are in `tests/compare.txt`, and every difference goes to
`build/compare/report.txt`.

## Results

| | Tests | Printed the same | Only an error's wording differs | Different | Same calls |
|---|---|---|---|---|---|
| BASIC IV's features, on all four | 146 | 84 | 26 | 36 | 134 |
| BASIC V's features, on all but `basic4` | 33 | 12 | 1 | 20 | 29 |

**Brandy does the same on our co-processors**, the 68030 with a 68882 included: in all 179 tests it prints the same and makes the same calls,
except that one prints `PAGE`, which depends on Brandy's own size. `make compare` fails if that changes.

### Speed

ClockSp 2.01 gives the speed of a BBC Micro that would run BASIC II as fast. A real one is 2 MHz.

| In MHz | `basic4` | `arm` | `brandy` | `br68000` |
|---|---|---|---|---|
| Real `REPEAT` loop | 4.62 | 23.56 | 23.03 | 5.85 |
| Integer `REPEAT` loop | 4.58 | 17.96 | 15.93 | 5.08 |
| Real `FOR` loop | 4.30 | 28.60 | 25.22 | 4.69 |
| Integer `FOR` loop | 4.49 | 24.38 | 15.47 | 4.68 |
| Trigonometry and logarithms | 8.74 | 110.96 | 65.52 | 10.58 |
| Strings | 5.31 | 28.75 | 20.60 | 4.57 |
| Procedures | 4.34 | 26.48 | 19.25 | 5.96 |
| `GOSUB` | 4.25 | 16.12 | 22.55 | 7.14 |
| **Combined average** | **5.09** | **35.74** | **27.50** | **6.31** |

The average on our other co-processors is 12.46 for the 68000 at 16 MHz, 6.54 for a 68010 at 8 MHz, and for a 68020
11.37 at 8 MHz and 22.72 at 16 MHz, but the emulator's timing of the 68020 is only approximate.

A 68030 at 50 MHz, without and with a 68882 floating point unit. These times are approximate too:

| In MHz | 68030 | 68030 and 68882 |
|---|---|---|
| Real `REPEAT` loop | 67.21 | 85.41 |
| Integer `REPEAT` loop | 56.90 | 58.29 |
| Real `FOR` loop | 48.30 | 69.18 |
| Integer `FOR` loop | 50.85 | 57.41 |
| Trigonometry and logarithms | 104.24 | 1146.66 |
| Strings | 51.23 | 66.13 |
| Procedures | 65.44 | 68.22 |
| `GOSUB` | 75.00 | 78.26 |
| **Combined average** | **69.74** | **211.45** |

Trigonometry is most of that last average. Without it, the gain is about a sixth.

Brandy was made faster on 22 December 2026, in two rounds. The averages were:

| Co-processor | Before | After the first | Now |
|---|---|---|---|
| ARM2 | 18.45 | 23.18 | 27.50 |
| 68000, 8 MHz | 3.24 | 6.03 | 6.31 |
| 68000, 16 MHz | 6.48 | 11.99 | 12.46 |
| 68010, 8 MHz | 3.36 | 6.27 | 6.54 |
| 68020, 16 MHz | 12.33 | 21.89 | 22.72 |

What was done in the first round:

- **Whole numbers stay whole.** Each `A%=` turned its value into a real number and back, and all other arithmetic had
  64 bits. Values that fit in 32 bits are now kept in them (`brandy/fast.h`).
- **Common cases come first** in assignments, `NEXT`, expressions with one operator, `PROC`, `GOSUB` and the tests of
  `IF`, `WHILE` and `UNTIL`. The rest of each is in a function of its own.
- **The 68000 multiplies and divides doubles with its own instructions** (`arch/m68k/double.s`). GCC's routines do it a
  bit at a time. Multiplying takes about a quarter of the time, and dividing half.
- **The ARM2's main parts are compiled for speed**, which makes Brandy 4 KB larger. The same on the 68000 made it 47 KB
  larger and no faster.

And in the second, for trigonometry and `FOR`:

- **The ARM2 has its own arithmetic for doubles** (`arch/arm2/runtime/double.s`), with GCC's for unusual numbers. Adding takes
  about half as long as with GCC's. Multiplying needs 9 of the ARM2's `MUL` rather than 16, and takes a quarter less.
- **Square roots are in machine code** on both CPUs. They take about a third as long on the ARM2, and a sixth on the 68000.
- **The 68000 leaves out the three smallest of the 16 products** in a multiplication unless they could change the result,
  and does more kinds of sum without GCC's routines.
- **`NEXT` saves no registers** for a whole-number loop, and compares most real numbers as whole ones. The loop that starts
  each statement is shorter.

Results did not change. `tests/numbers.bas` makes over 19,000 of them with numbers of every size, and they must be what
Brandy gave before, apart from the faults in `DIV` and `MOD` below.

"The same" leaves out the order of CR and LF at the end of a line: Acorn's send LF first, Brandy CR.
"Same calls" leaves out reading and setting the clock, and what each BASIC does after an error.

## Faults of ours that this found, now corrected

- `DIV` and `MOD` by 0 gave a number. They now give error 18, "Division by zero", as Acorn's do.
  Brandy relies on the processor to stop the program, which an ARM2 does not do.
- `GET$#` gave an "EOF" error if the last line of the file had no line end. This is in Brandy's
  RISC OS code, which ignored the MOS's sign that the file had ended.

We also changed how Brandy makes the fraction for `RND(1)` and `RND(n)`, so that `X=RND(-7)` starts the
same sequence as in both of Acorn's. Unmodified Matrix Brandy gives other numbers.

## Faults in Matrix Brandy itself, corrected here

`tests/fixes.bas` tests these.

- `FOR b&(1)=1 TO 2` overwrote the three bytes after the element.
- `DIV` and `MOD` were wrong for a byte divided by a negative number (with 7 in `a&`, `a& DIV -5` gave 255) and for
  real numbers whose result needs more than 32 bits.
- `a^=2.5` with a negative `a` gave a value that is not a number. It now gives an error, as `a^2.5` does.

We have sent these and other corrections to Matrix Brandy as pull requests
[111](https://github.com/stardot/MatrixBrandy/pull/111) to [125](https://github.com/stardot/MatrixBrandy/pull/125).

`tests/assign.bas` tests these:

- `a%^=2` worked once. The second time the program ran that statement, it stopped with "The interpreter has gone wrong".
  The same happened with a byte, and with `AND=`, `OR=`, `EOR=`, `MOD=` and `DIV=` on a real.
- `a%%^=2` always gave "Number is out of range".
- `a$+=a$` spoiled the string if it had to move to a larger space.
- `DEF PROCa(RETURN x)` stopped the program if called with a byte, as did `RETURN x%%` with any whole number.
- `DEF PROCa(?M%)` received 0 if called with a byte or a 64-bit integer.
- `LEFT$`, `RIGHT$` and `MID$` lost memory each time they gave back the whole of a string that was not a variable,
  such as `LEFT$(a$+b$,200)`. 2,000 of those with 200 characters lost 400 KB.

And `tests/files.bas` tests this one: if `INPUT#F%,a$` gave an error, `a$` could change later when another string was made.

## Where Brandy differs from both of Acorn's

These come from Matrix Brandy itself and we have not changed them.

**Because its numbers and strings are larger**

- Reals have 8 bytes, not 5. `1E38*10`, `EXP(100)` and `SIN(1E12)` give an answer and not an error.
  `STR$(1/3)` has 17 digits. `0.1*3=0.3` is false, and `FOR X=0 TO 1 STEP 0.1` goes round once
  more, with 1.1.
- `2147483647+1` is 2147483648. Acorn's print it as negative.
- A string can be longer than 255 characters.

**In what programs see**

- `ASN(2)` prints `NAN` and gives no error.
- Other error numbers: `(-2)^0.5` 20, not 22; `NEXT Q%` in another variable's loop 32, not 33;
  `EVAL("2+")` 16, not 26; `PRINT &` 16, not 28.
- `INPUT LINE` drops spaces at the end of what is typed.
- `WIDTH` starts a new line when a line is full. BASIC IV waits for the next character, so
  Brandy leaves an empty line after text that just fits. It also asks for the cursor's position after
  every character, which is slow.
- `INKEY(-256)` gives 77, not the number of the machine's operating system, 253.
- `PRINT 65536*65536;" ";1E10` has extra spaces before the second number, and the `E` format has
  `3.3E-01`, not `3.3E-1`.
- `LEFT$(A$)` and `RIGHT$(A$)` are allowed.
- `GCOL` also sends `VDU 23,17`, for Archimedes tints, which a Master ignores.
- `PAGE` is not a multiple of 256.

## Where Acorn's two differ

- `INSTR("HELLO","")` is 1 in BASIC IV and Brandy, 0 in ARM BASIC.
- A loop with `STEP 0` runs in BASIC IV. It is error 35 in ARM BASIC and error 0 in Brandy.
- `ERROR 99,"Mine"` works in ARM BASIC and Brandy, not in BASIC IV.
- `PRINT#` marks a real in the file with the byte `&FF` in BASIC IV, and `&80` in ARM BASIC and Brandy.
  The number after it is the same.
- ARM BASIC 1.00 reads `INPUT` a key at a time, and files in blocks. The others leave a line to the
  host, and read and write files a byte at a time.
- ARM BASIC 1.00 ignored `WIDTH 10`.

## ARM BASIC 1.00 is an early BASIC V

It has `WHILE`, `IF`...`ENDIF`, `SWAP`, `CIRCLE` and `LINE`. It refused these, which Brandy runs:
`CASE` as the tests have it, `+=` and `-=`, `>>>`, `LEFT$()=`, sums on whole arrays, `SUM`, array
parameters, `LOCAL ERROR`, local arrays, `ELLIPSE`, `RECTANGLE FILL` with one size, `TINT`,
`MODE` as a function, `WAIT` and `SYS`. `DEF PROCswap(RETURN A,RETURN B)` stopped it with "Address
exception", so that test is left out. It says nothing about the later BASIC V of the Archimedes.
