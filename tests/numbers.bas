10 REM numbers.bas - whole and real numbers of every size, loops, conditions and assignments
20 REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
30 REM Licence: GPL-3.0
40 REM Each line that it writes to the file NUMOUT begins with a name. The results that go with each name
50 REM must stay the same: see numbers.txt. Only corrected faults in DIV and MOD have changed them.
60 F%=OPENOUT("NUMOUT")
70 O$=""
80 @%=&1100
90 DIM V%(15),V(11)
100 FOR I%=0 TO 15:READ V%(I%):NEXT
110 FOR I%=0 TO 11:READ V(I%):NEXT
120 REM Static integers
130 FOR I%=0 TO 15:A%=V%(I%)
140 FOR J%=0 TO 15:B%=V%(J%)
150 PROCw("A%+B%",STR$(A%+B%))
160 PROCw("A%-B%",STR$(A%-B%))
170 PROCw("A%*B%",STR$(A%*B%))
180 IF B%<>0 THEN PROCw("A%/B%",STR$(A%/B%))
190 IF ABS(B%)>=1 AND ABS(A%)<1E15 THEN PROCw("A%_DIV_B%",STR$(A% DIV B%))
200 IF ABS(B%)>=1 AND ABS(A%)<1E15 THEN PROCw("A%_MOD_B%",STR$(A% MOD B%))
210 PROCw("A%=B%",STR$(A%=B%))
220 PROCw("A%<>B%",STR$(A%<>B%))
230 PROCw("A%<B%",STR$(A%<B%))
240 PROCw("A%>B%",STR$(A%>B%))
250 PROCw("A%<=B%",STR$(A%<=B%))
260 PROCw("A%>=B%",STR$(A%>=B%))
270 NEXT:NEXT
280 REM Other integers
290 FOR I%=0 TO 15:a%=V%(I%)
300 FOR J%=0 TO 15:b%=V%(J%)
310 PROCw("a%+b%",STR$(a%+b%))
320 PROCw("a%-b%",STR$(a%-b%))
330 PROCw("a%*b%",STR$(a%*b%))
340 IF b%<>0 THEN PROCw("a%/b%",STR$(a%/b%))
350 IF ABS(b%)>=1 AND ABS(a%)<1E15 THEN PROCw("a%_DIV_b%",STR$(a% DIV b%))
360 IF ABS(b%)>=1 AND ABS(a%)<1E15 THEN PROCw("a%_MOD_b%",STR$(a% MOD b%))
370 PROCw("a%=b%",STR$(a%=b%))
380 PROCw("a%<>b%",STR$(a%<>b%))
390 PROCw("a%<b%",STR$(a%<b%))
400 PROCw("a%>b%",STR$(a%>b%))
410 PROCw("a%<=b%",STR$(a%<=b%))
420 PROCw("a%>=b%",STR$(a%>=b%))
430 NEXT:NEXT
440 REM Reals
450 FOR I%=0 TO 11:x=V(I%)
460 FOR J%=0 TO 11:y=V(J%)
470 PROCw("x+y",STR$(x+y))
480 PROCw("x-y",STR$(x-y))
490 PROCw("x*y",STR$(x*y))
500 IF y<>0 THEN PROCw("x/y",STR$(x/y))
510 IF ABS(y)>=1 AND ABS(x)<1E15 THEN PROCw("x_DIV_y",STR$(x DIV y))
520 IF ABS(y)>=1 AND ABS(x)<1E15 THEN PROCw("x_MOD_y",STR$(x MOD y))
530 PROCw("x=y",STR$(x=y))
540 PROCw("x<>y",STR$(x<>y))
550 PROCw("x<y",STR$(x<y))
560 PROCw("x>y",STR$(x>y))
570 PROCw("x<=y",STR$(x<=y))
580 PROCw("x>=y",STR$(x>=y))
590 NEXT:NEXT
600 REM A real and an integer
610 FOR I%=0 TO 11:x=V(I%)
620 FOR J%=0 TO 15:B%=V%(J%)
630 PROCw("x+B%",STR$(x+B%))
640 PROCw("x-B%",STR$(x-B%))
650 PROCw("x*B%",STR$(x*B%))
660 IF B%<>0 THEN PROCw("x/B%",STR$(x/B%))
670 IF ABS(B%)>=1 AND ABS(x)<1E15 THEN PROCw("x_DIV_B%",STR$(x DIV B%))
680 IF ABS(B%)>=1 AND ABS(x)<1E15 THEN PROCw("x_MOD_B%",STR$(x MOD B%))
690 PROCw("x=B%",STR$(x=B%))
700 PROCw("x<>B%",STR$(x<>B%))
710 PROCw("x<B%",STR$(x<B%))
720 PROCw("x>B%",STR$(x>B%))
730 PROCw("x<=B%",STR$(x<=B%))
740 PROCw("x>=B%",STR$(x>=B%))
750 NEXT:NEXT
760 REM An integer and a real
770 FOR I%=0 TO 15:A%=V%(I%)
780 FOR J%=0 TO 11:y=V(J%)
790 PROCw("A%+y",STR$(A%+y))
800 PROCw("A%-y",STR$(A%-y))
810 PROCw("A%*y",STR$(A%*y))
820 IF y<>0 THEN PROCw("A%/y",STR$(A%/y))
830 IF ABS(y)>=1 AND ABS(A%)<1E15 THEN PROCw("A%_DIV_y",STR$(A% DIV y))
840 IF ABS(y)>=1 AND ABS(A%)<1E15 THEN PROCw("A%_MOD_y",STR$(A% MOD y))
850 PROCw("A%=y",STR$(A%=y))
860 PROCw("A%<>y",STR$(A%<>y))
870 PROCw("A%<y",STR$(A%<y))
880 PROCw("A%>y",STR$(A%>y))
890 PROCw("A%<=y",STR$(A%<=y))
900 PROCw("A%>=y",STR$(A%>=y))
910 NEXT:NEXT
920 REM A byte and an integer
930 FOR I%=0 TO 15:p&=V%(I%) AND 255
940 FOR J%=0 TO 15:B%=V%(J%)
950 PROCw("p&+B%",STR$(p&+B%))
960 PROCw("p&-B%",STR$(p&-B%))
970 PROCw("p&*B%",STR$(p&*B%))
980 IF B%<>0 THEN PROCw("p&/B%",STR$(p&/B%))
990 IF ABS(B%)>=1 AND ABS(p&)<1E15 THEN PROCw("p&_DIV_B%",STR$(p& DIV B%))
1000 IF ABS(B%)>=1 AND ABS(p&)<1E15 THEN PROCw("p&_MOD_B%",STR$(p& MOD B%))
1010 PROCw("p&=B%",STR$(p&=B%))
1020 PROCw("p&<>B%",STR$(p&<>B%))
1030 PROCw("p&<B%",STR$(p&<B%))
1040 PROCw("p&>B%",STR$(p&>B%))
1050 PROCw("p&<=B%",STR$(p&<=B%))
1060 PROCw("p&>=B%",STR$(p&>=B%))
1070 NEXT:NEXT
1080 REM An integer and a long integer
1090 FOR I%=0 TO 15:A%=V%(I%)
1100 FOR J%=0 TO 15:n%%=V%(J%)*3000000001
1110 PROCw("A%+n%%",STR$(A%+n%%))
1120 PROCw("A%-n%%",STR$(A%-n%%))
1130 PROCw("A%*n%%",STR$(A%*n%%))
1140 IF n%%<>0 THEN PROCw("A%/n%%",STR$(A%/n%%))
1150 IF ABS(n%%)>=1 AND ABS(A%)<1E15 THEN PROCw("A%_DIV_n%%",STR$(A% DIV n%%))
1160 IF ABS(n%%)>=1 AND ABS(A%)<1E15 THEN PROCw("A%_MOD_n%%",STR$(A% MOD n%%))
1170 PROCw("A%=n%%",STR$(A%=n%%))
1180 PROCw("A%<>n%%",STR$(A%<>n%%))
1190 PROCw("A%<n%%",STR$(A%<n%%))
1200 PROCw("A%>n%%",STR$(A%>n%%))
1210 PROCw("A%<=n%%",STR$(A%<=n%%))
1220 PROCw("A%>=n%%",STR$(A%>=n%%))
1230 NEXT:NEXT
1240 REM Expressions with more than one operator
1250 FOR I%=0 TO 15:A%=V%(I%):FOR J%=0 TO 11:x=V(J%):B%=V%(15-J%)
1260 PROCw("mixed1",STR$(A%+B%*2-x))
1270 PROCw("mixed2",STR$(A%>B% AND x<A% OR B%=A%))
1280 PROCw("mixed3",STR$((A%-1)*(B%+1)))
1290 PROCw("mixed4",STR$(-A%+B%/4))
1300 PROCw("mixed5",STR$(A%-B%-1=x))
1310 NEXT:NEXT
1320 REM Conditions
1330 FOR I%=0 TO 11:x=V(I%):A%=V%(I%)
1340 IF x THEN PROCw("if","T") ELSE PROCw("if","F")
1350 IF A% THEN PROCw("if","T") ELSE PROCw("if","F")
1360 IF A%=x THEN
1370 PROCw("if","T")
1380 ELSE
1390 PROCw("if","F")
1400 ENDIF
1410 N%=0:REPEAT:N%+=1:UNTIL x OR N%=3:PROCw("until",STR$(N%))
1420 N%=0:REPEAT N%+=1:B%=(x<1)*(N%>1):UNTIL B% OR N%=3:PROCw("until",STR$(N%))
1430 N%=0:WHILE N%<3 AND x<1:N%+=1:ENDWHILE:PROCw("while",STR$(N%))
1440 C%=3:WHILE C%:C%=C%-1:ENDWHILE:PROCw("while",STR$(C%))
1450 NEXT
1460 REM Loops
1470 FOR I%=1 TO 3:FOR J%=I% TO 3:PROCw("for",STR$(I%*10+J%)):NEXT J%:NEXT I%
1480 FOR I%=1 TO 3:FOR J%=I% TO 3:PROCw("for",STR$(I%*10+J%)):NEXT J%,I%
1490 FOR I%=1 TO 3:FOR J%=I% TO 3:PROCw("for",STR$(I%*10+J%)):NEXT,
1500 FOR I%=1 TO 3:FOR J%=I% TO 3:PROCw("for",STR$(I%*10+J%)):IF J%=2 THEN NEXT I% ELSE NEXT:NEXT
1510 PROCw("for",STR$(I%)+STR$(J%))
1520 FOR I%=10 TO -10 STEP -7:PROCw("step",STR$(I%)):NEXT:PROCw("step",STR$(I%))
1530 FOR I%=-5 TO 20 STEP 5:PROCw("step",STR$(I%)):NEXT I%:PROCw("step",STR$(I%))
1540 FOR I%=5 TO 1:PROCw("step",STR$(I%)):NEXT:PROCw("step",STR$(I%))
1550 FOR k%=2147483640 TO 2147483644 STEP 3:PROCw("step",STR$(k%)):NEXT k%:PROCw("step",STR$(k%))
1560 FOR x=0 TO 1 STEP 0.1:PROCw("real",STR$(x)):NEXT:PROCw("real",STR$(x))
1570 FOR x=1 TO -1 STEP -0.25:PROCw("real",STR$(x)):NEXT x:PROCw("real",STR$(x))
1580 FOR x=1 TO 4:FOR y=x TO 2 STEP -1:PROCw("real",STR$(x*10+y)):NEXT:NEXT:PROCw("real",STR$(x)+STR$(y))
1590 FOR x=1 TO 1E-300 STEP -1:PROCw("real",STR$(x)):NEXT:PROCw("real",STR$(x))
1591 FOR x=1 TO 1+1E-8 STEP 1E-9:PROCw("limit",STR$((x-1)*1E9)):NEXT:PROCw("limit",STR$((x-1)*1E9))
1592 FOR x=1+1E-8 TO 1 STEP -3E-9:PROCw("limit",STR$((x-1)*1E9)):NEXT:PROCw("limit",STR$((x-1)*1E9))
1593 FOR x=-3 TO -1 STEP 0.5:PROCw("limit",STR$(x)):NEXT:FOR x=-1 TO -3 STEP -0.5:PROCw("limit",STR$(x)):NEXT:PROCw("limit",STR$(x))
1594 FOR x=-1 TO 0 STEP 0.5:PROCw("limit",STR$(x)):NEXT:FOR x=1 TO 0 STEP -0.5:PROCw("limit",STR$(x)):NEXT:PROCw("limit",STR$(x))
1595 FOR x=1E300 TO 5E300 STEP 1E300:PROCw("limit",STR$(x)):NEXT:FOR x=3 TO 9 STEP 3:PROCw("limit",STR$(x)):NEXT:PROCw("limit",STR$(x))
1596 FOR I%=0 TO 11:x=ABS(V(I%)):PROCw("sqr",STR$(SQR(x))):PROCw("sqr",STR$(SQR(x*x))):NEXT
1600 FOR b&=250 TO 254:PROCw("byte",STR$(b&)):NEXT:PROCw("byte",STR$(b&))
1610 FOR b&=20 TO 5 STEP -4:PROCw("byte",STR$(b&)):NEXT b&:PROCw("byte",STR$(b&)):FOR b&=253 TO 255:PROCw("byte",STR$(b&)):NEXT
1620 FOR l%%=9000000000 TO 9000000002:PROCw("long",STR$(l%%)):NEXT:PROCw("long",STR$(l%%))
1630 REM Procedures, functions and subroutines
1640 PROCdown(4):PROCw("fn",STR$(FNsum(20))):GOSUB 1880:PROCw("gosub",STR$(G%))
1650 REM Assignments, and what is out of range
1660 RESTORE 2120
1670 FOR I%=1 TO 14:READ x
1680 PROCassign(x)
1690 NEXT
1700 A%=5:A%+=2.5:PROCw("plus",STR$(A%)):A%-=300:PROCw("plus",STR$(A%)):a%=7:a%+=3
1710 PROCw("plus",STR$(a%)):x=1:x+=A%:PROCw("plus",STR$(x)):x=B%:PROCw("plus",STR$(x)):x=x+1:PROCw("plus",STR$(x))
1720 A%=200:A%=A%+100:PROCw("plus",STR$(A%)):A%=A%-45:PROCw("plus",STR$(A%)):x=A%:PROCw("plus",STR$(x))
1730 REM Errors
1740 FOR E%=1 TO 10:PROCerror(E%):NEXT
1750 PROCflush:CLOSE#F%
1760 PRINT "BAD 0"
1770 END
1780 DEF PROCw(N$,V$)
1790 O$+=N$+" "+V$+CHR$(10):IF LEN(O$)>200 THEN PROCflush
1800 ENDPROC
1810 DEF PROCflush
1820 LOCAL I%:BPUT#F%,O$;:O$=""
1830 ENDPROC
1840 DEF PROCdown(N%)
1850 LOCAL ERROR:PROCw("proc",STR$(N%)):IF N%>0 THEN PROCdown(N%-1)
1860 PROCw("proc",STR$(N%)):ENDPROC
1870 DEF FNsum(N%):IF N%=0 THEN =0 ELSE =N%+FNsum(N%-1)
1880 G%=0:FOR I%=1 TO 3:GOSUB 1890:NEXT:RETURN
1890 G%=G%*10+I%:IF I%=2 THEN FOR J%=1 TO 9:RETURN
1900 RETURN
1910 DEF PROCassign(x)
1920 LOCAL ERROR:ON ERROR LOCAL PROCw("range",STR$(ERR)):ENDPROC
1930 A%=1:A%=x:PROCw("range",STR$(A%)):a%=1:a%=x:PROCw("range",STR$(a%)):x%=x
1940 ENDPROC
1950 DEF PROCerror(N%)
1960 LOCAL ERROR:ON ERROR LOCAL PROCw("error",STR$(N%)+" "+STR$(ERR)+" "+REPORT$):ENDPROC
1970 CASE N% OF
1980 WHEN 1:A%="A"
1990 WHEN 2:A%=1 2
2000 WHEN 3:x="A"
2010 WHEN 4:A%=A%/0
2020 WHEN 5:A%=A% DIV 0
2030 WHEN 6:RETURN
2040 WHEN 7:NEXT
2050 WHEN 8:x=LN(0)
2060 WHEN 9:IF "A" THEN PRINT
2070 WHEN 10:A%=1+"A"
2080 ENDCASE
2090 ENDPROC
2100 DATA 0,1,-1,2,127,128,255,256,-32768,32767,32768,-32769,65536,1000003,2147483647,-2147483648
2110 DATA 0,0.5,-0.5,1,-1,3.25,255,-100000.5,2147483648,1E10,-9.5E15,1E-20
2120 DATA 2147483647,2147483647.5,2147483648,-2147483648,-2147483648.5,-2147483649,4294967295,0.9,-0.9,1E30,-1E30,255,256,1E-30
