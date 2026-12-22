REM machine.bas - what depends on the BBC Micro
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
REM Licence: GPL-3.0
bad%=0
MODE 1
GCOL 0,1:MOVE 100,100:DRAW 200,100:PROCcheck("DRAW",POINT(150,100),1)
GCOL 0,2:MOVE 300,300:MOVE 400,300:PLOT 85,350,400:PROCcheck("PLOT",POINT(350,340),2)
PROCcheck("empty",POINT(600,600),0):PROCcheck("off screen",POINT(-10,0),-1)
RECTANGLE FILL 700,700,50,50:PROCcheck("RECTANGLE",POINT(720,720),2)
PROCcheck("MODE",MODE,1)
MODE 7
PRINT TAB(5,3);"X";:PROCcheck("POS",POS,6):PROCcheck("VPOS",VPOS,3)
PRINT TAB(0,5);
A%=135:VDU 31,5,3:PROCcheck("OSBYTE 135",((USR&FFF4) AND &FF00) DIV 256,88):VDU 31,0,5
TIME=0:T%=TIME:WAIT 50:T%=TIME-T%:PROCcheck("WAIT",T%>=49 AND T%<60,TRUE)
T%=TIME:K%=INKEY(20):T%=TIME-T%:PROCcheck("INKEY",K%,-1):PROCcheck("INKEY's wait",T%>=19 AND T%<30,TRUE)
PROCcheck("key up",INKEY(-99),0)
ENVELOPE 1,1,0,0,0,0,0,0,126,-4,0,-4,126,100
SOUND 1,1,100,2:SOUND &11,-5,50,2
SYS "OS_Byte",0,1 TO ,X%:PROCcheck("SYS",X%=1 OR X%=3,TRUE)
SYS "OS_ReadMonotonicTime" TO T%:PROCcheck("SYS clock",T%>0,TRUE)
PROCcheck("ADVAL",ADVAL(-1),0)
X=RND(-7):REM The numbers that BASIC IV gives
PROCcheck("RND 1",RND(1000),606):PROCcheck("RND 2",RND(1000),374):PROCcheck("RND 3",RND(1000),735)
PROCcheck("recursion",FNsum(200),20100)
REM A space before ? and !, and numbers of more than 32 bits with a fraction or an exponent
DIM m% 7:?m%=7:m%?1=3:m%!4=1234
PROCcheck("AND ?",6 AND ?m%,6):PROCcheck("= ?",?m%=7 AND ?(m%+1)=3,TRUE):PROCcheck("+ !",1+ !(m%+4),1235)
PROCcheck("- ?",- ?m%,-7):PROCcheck("NOT ?",NOT ?m%,-8):PROCcheck("ABS ?",ABS ?m%,7):PROCcheck("EVAL ?",EVAL("6 AND ?m%"),6)
RESTORE +1:READ ?m%, ?(m%+1):SWAP ?m%, ?(m%+1):PROCcheck("READ ?",?m%*256+m%?1,17218)
DATA 66,67
PROCcheck("fraction",3000000000.5-3E9,0.5):PROCcheck("negative",-3000000000.5+3E9,-0.5)
PROCcheck("exponent",3000000000E2,3E11):PROCcheck("VAL",VAL("4294967297.5"),4294967296+1.5)
DIM a%(2),b%(2):z%=0:z=0:z%%=0:z&=0:N%=0
ON ERROR LOCAL PROCcheck("division "+STR$N%,ERR,18):N%+=1
WHILE N%<13:PROCdivide(N%):PROCcheck("no error "+STR$N%,0,18):N%+=1:ENDWHILE
ON ERROR OFF
PRINT "BAD ";bad%
END
DEF PROCdivide(N%)
CASE N% OF
WHEN 0:x%=1 DIV z%
WHEN 1:x%=1 MOD z%
WHEN 2:x%=5.5 DIV z%
WHEN 3:x%=5 MOD z
WHEN 4:x%=5.5 DIV z
WHEN 5:x%%=1E15 DIV z%%
WHEN 6:x%%=9876543210123:x%%=x%% MOD z%%
WHEN 7:x%=1 DIV z&
WHEN 8:x%=5:x% DIV=0
WHEN 9:x%%=5:x%% MOD=0
WHEN 10:a%()=a%() DIV 0
WHEN 11:a%()=a%() MOD b%()
WHEN 12:x=1/z
ENDCASE
ENDPROC
DEF FNsum(N%):IF N%=0 THEN =0
=N%+FNsum(N%-1)
DEF PROCcheck(what$,got,wanted)
IF got<>wanted PRINT what$;": got ";got;" not ";wanted:bad%+=1
ENDPROC
