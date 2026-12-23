REM files.bas - files, on whatever filing system is current
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
REM Licence: GPL-3.0
bad%=0
F%=OPENOUT("TESTDAT")
PRINT#F%,42,-7,PI,-0.1,1E-20,"HELLO","",STRING$(255,"x")
PRINT#F%,0.0,123456.75,-2147483648
FOR I%=0 TO 999:BPUT#F%,(I%*7) AND 255:NEXT
E%=EXT#F%:P%=PTR#F%
CLOSE#F%
PROCcheck("PTR at the end",P%,E%)
F%=OPENIN("TESTDAT")
INPUT#F%,A%,B%,C,D,E,A$,B$,C$
INPUT#F%,G,H,I%
PROCcheck("integer",A%,42):PROCcheck("negative",B%,-7)
PROCcheck("PI",ABS(C-PI)<1E-8,TRUE):PROCcheck("-0.1",ABS(D+0.1)<1E-9,TRUE)
PROCcheck("1E-20",ABS(E/1E-20-1)<1E-8,TRUE)
PROCcheck("string",A$="HELLO",TRUE):PROCcheck("empty",LEN(B$),0)
PROCcheck("long",C$=STRING$(255,"x"),TRUE)
PROCcheck("zero",G,0):PROCcheck("real",H,123456.75):PROCcheck("least",I%,-2147483648)
S%=PTR#F%:N%=0
FOR I%=0 TO 999:IF BGET#F%<>((I%*7) AND 255) N%+=1
NEXT
PROCcheck("bytes",N%,0)
PROCcheck("EOF",EOF#F%,TRUE)
PTR#F%=S%+500
PROCcheck("PTR=",BGET#F%,(500*7) AND 255)
PROCcheck("EXT",EXT#F%,E%)
CLOSE#F%
F%=OPENUP("TESTDAT"):PTR#F%=S%:BPUT#F%,99:PTR#F%=S%:PROCcheck("update",BGET#F%,99):CLOSE#F%
F%=OPENOUT("TESTTXT"):BPUT#F%,"line one":BPUT#F%,"line two";:CLOSE#F%
F%=OPENIN("TESTTXT"):A$=GET$#F%:B$=GET$#F%:CLOSE#F%
PROCcheck("text",A$="line one" AND B$="line two",TRUE)
REM Whole numbers go into variables of every kind, and are stored in the order that Acorn's BASIC uses
b&=200:C%%=-12345678901
F%=OPENOUT("TESTNUM"):PRINT#F%,-7,&1020304,-7,C%%,b&,b&:CLOSE#F%
F%=OPENIN("TESTNUM"):INPUT#F%,D,E,A%%,B%%,A%,G:CLOSE#F%
PROCcheck("to a real",D,-7):PROCcheck("and positive",E,&1020304):PROCcheck("to 64 bits",A%%,-7)
PROCcheck("64 bits",B%%,C%%):PROCcheck("byte",A%,200):PROCcheck("byte to a real",G,200)
F%=OPENIN("TESTNUM"):PTR#F%=5:PROCcheck("mark",BGET#F%,&40):N%=0:FOR I%=1 TO 4:IF BGET#F%<>I% N%+=1
NEXT:CLOSE#F%:PROCcheck("order",N%,0)
REM If a string cannot be read, the variable must keep its old one, whatever strings are made later
F%=OPENIN("TESTNUM"):A$=STRING$(20,"a"):N%=FNfails:CLOSE#F%:B$=STRING$(20,"b"):C$=STRING$(20,"c")
PROCcheck("error reading a string",N%<>0,TRUE):PROCcheck("string kept",A$=STRING$(20,"a"),TRUE)
PROCcheck("missing",OPENIN("NOTHERE"),0)
DIM B% 5000:FOR I%=0 TO 4999:B%?I%=(I%*13) AND 255:NEXT
OSCLI "SAVE TESTBIN "+STR$~B%+" +1388"
FOR I%=0 TO 4999:B%?I%=0:NEXT
OSCLI "LOAD TESTBIN "+STR$~B%
N%=0:FOR I%=0 TO 4999:IF B%?I%<>((I%*13) AND 255) N%+=1
NEXT:PROCcheck("*SAVE and *LOAD",N%,0)
*DELETE TESTDAT
*DELETE TESTTXT
*DELETE TESTNUM
*DELETE TESTBIN
ON ERROR LOCAL PRINT ERR;" ";REPORT$:PRINT "BAD ";bad%:END
CHAIN "NOTHERE"
END
DEF PROCcheck(what$,got,wanted)
IF got<>wanted PRINT what$;": got ";got;" not ";wanted:bad%+=1
ENDPROC
DEF FNfails:LOCAL ERROR:ON ERROR LOCAL =ERR
INPUT#F%,A$
=0
