# Three BASICs compared

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.

`make compare` runs the same tests in Beebium 0.27.0 on three machines, all with a Master 128 as host:

| Name | Co-processor | BASIC |
|---|---|---|
| `basic4` | The Master's internal 65C102 | Acorn's BASIC IV |
| `arm` | ARM Evaluation System | Acorn's ARM BASIC, V 1.00 |
| `brandy` | The same ARM with multiply, and our ROM | Our Matrix Brandy |

It compares what each test prints, and the calls each makes to the BBC Micro, which it takes from
Beebium's trace of the Tube. The tests are in `tests/compare.txt`, and every difference goes to
`build/compare/report.txt`.

## Results

| | Tests | Printed the same | Only an error's wording differs | Different | Same calls |
|---|---|---|---|---|---|
| BASIC IV's features, on all three | 146 | 84 | 26 | 36 | 134 |
| BASIC V's features, on the two ARMs | 33 | 12 | 1 | 20 | 29 |

| | `basic4` | `arm` | `brandy` |
|---|---|---|---|
| ClockSp 2.01, combined average | 5.09 MHz | 35.73 MHz | 18.36 MHz |

"The same" leaves out the order of CR and LF at the end of a line: Acorn's send LF first, Brandy CR.
"Same calls" leaves out reading and setting the clock, and what each BASIC does after an error.

## Faults of ours that this found, now corrected

- `DIV` and `MOD` by 0 gave a number. They now give error 18, "Division by zero", as Acorn's do.
  Brandy relies on the processor to stop the program, which an ARM2 does not do.
- `GET$#` gave an "EOF" error if the last line of the file had no line end. This is in Brandy's
  RISC OS code, which ignored the MOS's sign that the file had ended.

We also changed how Brandy makes the fraction for `RND(1)` and `RND(n)`, so that `X=RND(-7)` starts the
same sequence as in both of Acorn's. Unmodified Matrix Brandy gives other numbers.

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
