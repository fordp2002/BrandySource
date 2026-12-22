REM speed.bas - times some common work, in centiseconds
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
REM Licence: GPL-3.0
TIME=0:FOR I%=1 TO 10000:NEXT:PRINT "10000 integer loops   ";TIME
TIME=0:FOR I=1 TO 10000:NEXT:PRINT "10000 real loops      ";TIME
TIME=0:FOR I%=1 TO 2000:A%=I%*3+I% DIV 7:NEXT:PRINT "2000 integer sums     ";TIME
TIME=0:FOR I%=1 TO 2000:A=I%*1.5+I%/7:NEXT:PRINT "2000 real sums        ";TIME
TIME=0:FOR I%=1 TO 200:A=SIN(I%):NEXT:PRINT "200 SINs              ";TIME
TIME=0:FOR I%=1 TO 200:A=SQR(I%):NEXT:PRINT "200 SQRs              ";TIME
TIME=0:FOR I%=1 TO 200:A=I%^1.5:NEXT:PRINT "200 powers            ";TIME
TIME=0:FOR I%=1 TO 200:A$=STR$(I%/7):NEXT:PRINT "200 STR$s             ";TIME
TIME=0:FOR I%=1 TO 1000:PROCnone:NEXT:PRINT "1000 procedure calls  ";TIME
TIME=0:A$="":FOR I%=1 TO 1000:A$+="x":NEXT:PRINT "1000 string additions ";TIME
END
DEF PROCnone
ENDPROC
