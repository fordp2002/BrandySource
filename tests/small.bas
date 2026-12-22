10 REM small.bas - Brandy with little memory: the longest string, long lines in files, OSCLI and FN
20 REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
30 REM Licence: GPL-3.0
40 REM small.c starts Brandy for this, with 512 KB. Then a string can have 16,384 characters.
50 BAD%=0:LONG%=16384
60 A$=STRING$(LONG%,"x"):PROCc("longest string",LEN(A$)=LONG%)
70 PROCc("too long with +",FNerror(1)=19)
80 PROCc("too long with STRING$",FNerror(2)=19)
90 PROCc("too long with +=",FNerror(3)=19)
100 REM A line that fits, one that does not, a string that fits, and the start of one that does not
110 F%=OPENOUT("LONGSTR"):BPUT#F%,A$:BPUT#F%,A$;:BPUT#F%,"y":PRINT#F%,A$
120 BPUT#F%,1:BPUT#F%,1:BPUT#F%,64:BPUT#F%,0:BPUT#F%,0:BPUT#F%,A$:CLOSE#F%
130 F%=OPENIN("LONGSTR"):B$=GET$#F%:PROCc("GET$# of the longest",B$=A$)
140 PROCc("GET$# too long",FNerror(4)=19)
150 PTR#F%=2*LONG%+3:INPUT#F%,B$:PROCc("INPUT# of the longest",B$=A$)
160 PROCc("INPUT# too long",FNerror(5)=19):CLOSE#F%
170 OSCLI "FX 1,5":PROCc("OSCLI",TRUE)
180 PROCc("FN",FNdeep(60)=60)
185 SYS "OS_GetEnv" TO N%:PROCc("command line",$N%="BRANDY")
190 PRINT "FREE ";HIMEM-LOMEM
200 PRINT "BAD ";BAD%
210 END
220 DEF PROCc(N$,R%)
230 IF NOT R% THEN PRINT "Wrong: ";N$:BAD%+=1
240 ENDPROC
250 DEF FNdeep(N%):IF N%=1 THEN =1
260 =1+FNdeep(N%-1)
270 DEF FNerror(N%)
280 LOCAL ERROR:ON ERROR LOCAL =ERR
290 CASE N% OF
300 WHEN 1:B$=A$+"y"
310 WHEN 2:B$=STRING$(LONG%+1,"x")
320 WHEN 3:B$=A$:B$+="y"
330 WHEN 4:B$=GET$#F%
340 WHEN 5:INPUT#F%,B$
350 ENDCASE
360 =0
