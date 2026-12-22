# Third-party code

| Directory | What it is | Licence | Changes |
|---|---|---|---|
| `fdlibm` | Part of Sun's Freely Distributable LIBM 5.3, from netlib.org/fdlibm | Permissive; see the head of each file | None |
| `libgcc` | The assembler floating-point and division routines of GCC 3.4.6 as adapted by GCCSDK, from `gcc/gcc/libgcc` in the `gcc-apcs26` build tree | GPL-2.0-or-later (`COPYING`), with GCC's linking exception in `ieee754-*.S`. `lib1funcs-aof.S` has no licence text; it says it comes from GCC's `lib1funcs.asm`. | `aof-convert.pl`: conditional `RETLDM` keeps its condition, and functions no longer start a new `ROUT` area (see `docs/COMPILER-TRIAL.md`). It and `lib1funcs-aof.S`: functions return with the caller's flags unchanged, which APCS-26 requires and GCC relies on. `ieee754-df.S`: three places used `RRX` with S, whose carry is wrong on an ARM1 (the ARM2 data sheet, section 13.2, says so), and now shift another way. This lets the library run on an ARM1 and in emulators that copy its fault. |
