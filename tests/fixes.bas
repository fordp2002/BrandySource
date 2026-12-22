10 REM fixes.bas - faults in Matrix Brandy that BrandySource corrects
20 REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
30 REM Licence: GPL-3.0
40 BAD%=0:DIM m% 7,b&(7)
50 REM FOR with a byte must not change the bytes after it, and must end at either end of its range
60 b&()=9:FOR b&(1)=1 TO 3:NEXT:PROCc("FOR byte",b&(0)=9 AND b&(1)=4 AND b&(2)=9 AND b&(3)=9 AND b&(4)=9)
70 N%=0:FOR a&=250 TO 255:N%+=1:NEXT:PROCc("FOR to 255",N%=6)
80 N%=0:FOR a&=5 TO 0 STEP -1:N%+=1:NEXT:PROCc("FOR to 0",N%=6)
90 N%=0:FOR a&=0 TO 255 STEP 100:N%+=1:NEXT:PROCc("FOR STEP 100",N%=3)
100 S%=0:FOR a&=1 TO 3:S%+=a&:NEXT a&:PROCc("NEXT a&",S%=6)
110 REM DIV and MOD of bytes and large numbers
120 a&=7:b%=-2:PROCc("byte DIV",a& DIV -5=-1 AND a& DIV b%=-3 AND a& MOD b%=1)
130 a&=200:PROCc("byte DIV -1",a& DIV -1=-200)
140 a%%=70000000000:PROCc("64-bit DIV real",a%% DIV 2.5=35000000000)
150 a=70000000000:b=2:PROCc("real DIV",a DIV b=35000000000)
160 b=60000000000:PROCc("real MOD",a MOD b=10000000000 AND a%% MOD b=10000000000)
170 a DIV=2:PROCc("real DIV=",a=35000000000)
180 a MOD=30000000000:PROCc("real MOD=",a=5000000000)
190 REM Errors: 18 is division by zero, and 20 a number out of range or not a number
200 FOR I%=1 TO 16:READ W%:PROCc("error "+STR$(I%),FNerror(I%)=W%):NEXT
210 PRINT "BAD ";BAD%
220 END
230 DEF PROCc(N$,R%)
240 IF NOT R% THEN PRINT "Wrong: ";N$:BAD%+=1
250 ENDPROC
260 DEF FNerror(N%)
270 LOCAL ERROR:ON ERROR LOCAL =ERR
280 CASE N% OF
290 WHEN 1:R%=5 DIV 0
300 WHEN 2:R%=5 MOD 0
310 WHEN 3:R%=5 DIV 0.5
320 WHEN 4:R=5.5 MOD 0
330 WHEN 5:A%=5:A% DIV=0
340 WHEN 6:a%=5:a% MOD=0
350 WHEN 7:a%%=5:a%% DIV=0
360 WHEN 8:a&=5:a& MOD=0
370 WHEN 9:a=5:a DIV=0
380 WHEN 10:?m%=5:?m% DIV=0
390 WHEN 11:!m%=5:!m% MOD=0
400 WHEN 12:a%=-7:a%^=2.5
410 WHEN 13:a%%=-7:a%%^=2.5
420 WHEN 14:a=-7:a^=2.5
430 WHEN 15:A%=1E30
440 WHEN 16:A%=-3E9
450 ENDCASE
460 =0
470 DATA 18,18,18,18,18,18,18,18,18,18,18,20,20,20,20,20
