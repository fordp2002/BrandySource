REM maths.bas - arithmetic, functions and printing of numbers
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
REM Licence: GPL-3.0
REM Its output must be the same as that of Matrix Brandy on a PC.
DIM V(15)
FOR I%=0 TO 15:READ V(I%):NEXT
FOR I%=0 TO 15
X=V(I%)
PRINT X;" ";1/X;" ";X*X;" ";SQR(ABS(X))
IF ABS(X)<2E9 THEN PRINT INT(X)
PRINT SIN(X);" ";COS(X);" ";ATN(X);" ";EXP(X/100)
PRINT LN(ABS(X));" ";LOG(ABS(X));" ";ABS(X)^0.3;" ";SGN(X)
PROCpage
NEXT
PRINT TAN(1);" ";ASN(0.5);" ";ACS(0.5);" ";RAD(90);" ";DEG(1);" ";PI
FOR F%=0 TO 2
FOR D%=1 TO 10 STEP 3
@%=F%*65536+D%*256+16
PRINT F%;" ";D%;" ";1234.5678;" ";0.000123456;" ";1E30;" ";-2/3
NEXT:PROCpage:NEXT
@%=&90A
A%=&7FFFFFFF:PRINT A%;" ";A%+1;" ";-A%-2
PRINT 1000000*1000000;" ";123456789012*1000;" ";7 DIV 2;" ";-7 DIV 2;" ";-7 MOD 3
PRINT ~255;" ";~-1;" ";1<<10;" ";-16>>2;" ";-16>>>28;" ";&FF EOR &0F;" ";NOT 5
A%%=9876543210123:PRINT A%%;" ";A%% DIV 7;" ";A%% MOD 7;" ";A%%/3
PRINT STR$(0.1+0.2);" ";STR$~65535;" ";VAL("12.5E3abc");" ";VAL("-.5")
PRINT EVAL("2^10+SQR(16)");" ";LEN(STRING$(200,"ab"));" ";INSTR("HELLO WORLD","WOR")
PRINT LEFT$("HELLO",2);MID$("HELLO",2,3);RIGHT$("HELLO",2);" ";ASC("A");" ";CHR$(66)
PROCpage
S=0:FOR I=1 TO 1000:S+=1/I:NEXT:PRINT S
S=0:FOR I%=1 TO 500:S+=SIN(I%)*COS(I%):NEXT:PRINT S
DIM M(1,1),N(1,1),P(1,1)
M()=1,2,3,4:N()=5,6,7,8
P()=M().N():PRINT P(0,0);" ";P(0,1);" ";P(1,0);" ";P(1,1);" ";SUM(P());" ";MOD(P())
R=RND(-5):PRINT RND(100);" ";RND(100);" ";RND(100);" ";RND(1)
PRINT "END"
END
DATA 1,-1,0.5,3.14159,100,-12345.678,1E-5,2E10,0.333333333333,7
DATA 1E-300,1E150,-0.001,65536,4294967296,1.7
DEF PROCpage
PRINT "--page--"
A$=GET$
CLS
ENDPROC
