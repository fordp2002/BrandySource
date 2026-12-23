REM upper.bas - calls the machine code of upper-*.s, which is in the file UPPER
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026
REM Licence: GPL-3.0
DIM code% 200
OSCLI "LOAD UPPER "+STR$~code%
a$="Hello from the BBC Micro"
CALL code%,a$
PRINT a$
