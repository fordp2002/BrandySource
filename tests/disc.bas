REM disc.bas - a large file goes to the disc and comes back the same
REM
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
REM Licence: GPL-3.0
REM
REM The second time it is run it finds the file that the first time made.
size%=70001
DIM made% size%+3, read% size%+3
FOR i%=0 TO size% STEP 4
  made%!i%=i%*7919
  read%!i%=0
NEXT
file%=OPENIN("WORK.BIG")
IF file% THEN
  CLOSE #file%
  PRINT "Found"
ELSE
  *CDIR WORK
  OSCLI "SAVE WORK.BIG "+STR$~made%+"+"+STR$~size%
  PRINT "Made"
ENDIF
OSCLI "LOAD WORK.BIG "+STR$~read%
bad%=0
FOR i%=0 TO size%-5 STEP 4
  IF made%!i%<>read%!i% THEN bad%+=1
NEXT
IF made%?(size%-1)<>read%?(size%-1) THEN bad%+=1
IF read%?size%<>0 THEN bad%+=1
PRINT "BAD ";bad%
