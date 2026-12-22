# Task 1: gcc-apcs26 compiler trial

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.*

**Result: pass.** gcc-apcs26 produces genuine soft-float ARM2 code, so by the project plan, the first co-pro target is 26-bit ARM2 in beebium.

Tested: gcc-apcs26 commit `17d30b1502d341817596df4c30747947b4dc0ac9`, Ubuntu 26.04.1, Clang 21.1.8, clone in `../working/gcc-apcs26`.

## Findings

| Question | Answer |
| --- | --- |
| Does it build? | Yes, in about 2 minutes. All of the repository's own tests pass. |
| Any FPA instructions with `-msoft-float`? | None in the test file's assembly; `-mhard-float` on the same file gives 29 matching lines. None were executed by the linked test programs. |
| Is there a soft-float libgcc? | Not built by the repository, but its sources are included and can be built. |
| Can Drlink make a flat binary? | Yes: `drlink -bin -base 0x8000`. |

## Does the arithmetic work?

Test programs were linked with each of two soft-float libraries and run on a small ARM2 interpreter that stops on any coprocessor or post-ARM2 instruction. Results were compared with x86-64 for add, subtract, multiply, divide, negate, less-than, conversions, and integer multiply and divide. NaNs were treated as equal.

| Library | Checks | Differences | Test program size | Mean instructions: add / multiply / divide |
| --- | --- | --- | --- | --- |
| Assembler (`ieee754-df.S`, `ieee754-sf.S`), after the fixes below | 18.4 million | 188 | 5,844 bytes | 49 / 96 / 388 |
| Portable C (`fp-bit.c`) | 18.4 million | 21 | 8,300 bytes | 351 / 387 / 1,081 |

Every difference was one unit in the last place of a denormal result (below about 2.2E-308 for doubles). The assembler library is the better choice.

This was not a run on real hardware or an established ARM2 emulator. Other comparisons, `%`, 64-bit division and unsigned conversions from double were not tested.

## Surprises

1. **`aof-convert.pl` generates wrong code.** This GCCSDK script converts the assembler library for this toolchain. It has two faults:
   - it drops the condition from conditional returns (`RETLDM "r4, r5" hi` returns always), which makes addition silently wrong;
   - it emits `ROUT` for each function, which breaks branches between functions and stops the link.

   Both were fixed in a scratch copy only; the clone is unmodified. The fix:

   ```diff
   -    s/RETLDM.*\"(.*)\".*/ldmfd\tsp!, {$1, pc}/; # LDMFD return
   -    s/RETLDM/ldmfd\tsp!, {pc}/;
   +    s/RETLDM\s+"([^"]*)"\s*([a-z]*).*/ldm$2fd\tsp!, {$1, pc}/;
   +    s/RETLDM\s*([a-z]*)\s*$/ldm$1fd\tsp!, {pc}\n/;
   -	print OUT "|__$arg|\tROUT\n";
   +	print OUT "|__$arg|\n";
   ```

2. **Doubles are stored high word first**, although the CPU is little-endian (the old FPA layout). Code that picks a double apart, including Brandy's, must allow for this.
3. **Stack-limit checks are on by default** and call `__rt_stkovf_split_small`. Turn them off with `-mno-apcs-stack-check`, or supply the routine.
4. **There are no C library headers.** Building the 64-bit conversion helpers from `libgcc2.c` needed small stand-in headers and `-Dinhibit_libc`. The divide-by-zero handler needs a `raise` function.
5. **Build tools:** clang, bison and flex were not installed. They were unpacked from Ubuntu packages into a temporary directory, so a rebuild needs `sudo apt install clang bison flex`.

## Licence

The compiler, Drlink and patches are GPL-2.0-or-later. The libgcc files `ieee754-df.S`, `fp-bit.c`, `libgcc2.c` and `lib1aof.s` carry the usual exception allowing them to be linked into other programs. `lib1funcs-aof.S` (32-bit division) has no licence header; it says it was converted from GCC's `lib1funcs.asm`, so check that file's terms before release. All of this appears compatible with GPL-3.0.
