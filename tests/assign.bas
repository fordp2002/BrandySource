10 REM assign.bas - assignment operators, parameters, LOCAL, RETURN and parts of strings
20 REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
30 REM Licence: GPL-3.0
40 BAD%=0:DIM m% 15,n% 15,p% 63,i%(2),b&(2),l%%(2),r(2),s$(2),t$(2)
50 REM Every operator on every kind of number. Each is run twice as Brandy changes a statement the first time it runs
60 FOR T%=1 TO 2:A%=13:A%+=9:A%-=3:A% AND=22:A% OR=5:A% EOR=3:A% DIV=3:A% MOD=4:A%^=3:PROCc("A% operators",A%=8):NEXT
70 FOR T%=1 TO 2:i%=13:i%+=9:i%-=3:i% AND=22:i% OR=5:i% EOR=3:i% DIV=3:i% MOD=4:i%^=3:PROCc("i% operators",i%=8):NEXT
80 FOR T%=1 TO 2:b&=13:b&+=9:b&-=3:b& AND=22:b& OR=5:b& EOR=3:b& DIV=3:b& MOD=4:b&^=3:PROCc("b& operators",b&=8):NEXT
90 FOR T%=1 TO 2:l%%=13:l%%+=9:l%%-=3:l%% AND=22:l%% OR=5:l%% EOR=3:l%% DIV=3:l%% MOD=4:l%%^=3:PROCc("l%% operators",l%%=8):NEXT
100 FOR T%=1 TO 2:r=13:r+=9:r-=3:r AND=22:r OR=5:r EOR=3:r DIV=3:r MOD=4:r^=3:PROCc("r operators",r=8):NEXT
110 FOR T%=1 TO 2:?m%=13:?m%+=9:?m%-=3:?m% AND=22:?m% OR=5:?m% EOR=3:?m% DIV=3:?m% MOD=4:?m%^=3:PROCc("?m% operators",?m%=8):NEXT
120 FOR T%=1 TO 2:!m%=13:!m%+=9:!m%-=3:!m% AND=22:!m% OR=5:!m% EOR=3:!m% DIV=3:!m% MOD=4:!m%^=3:PROCc("!m% operators",!m%=8):NEXT
130 FOR T%=1 TO 2:]m%=13:]m%+=9:]m%-=3:]m% AND=22:]m% OR=5:]m% EOR=3:]m% DIV=3:]m% MOD=4:]m%^=3:PROCc("]m% operators",]m%=8):NEXT
140 FOR T%=1 TO 2:|m%=13:|m%+=9:|m%-=3:|m% AND=22:|m% OR=5:|m% EOR=3:|m% DIV=3:|m% MOD=4:|m%^=3:PROCc("|m% operators",|m%=8):NEXT
150 FOR T%=1 TO 2:i%(1)=13:i%(1)+=9:i%(1)-=3:i%(1) AND=22:i%(1) OR=5:i%(1) EOR=3:i%(1) DIV=3:i%(1) MOD=4:i%(1)^=3:PROCc("i%(1) operators",i%(1)=8):NEXT
160 FOR T%=1 TO 2:b&(1)=13:b&(1)+=9:b&(1)-=3:b&(1) AND=22:b&(1) OR=5:b&(1) EOR=3:b&(1) DIV=3:b&(1) MOD=4:b&(1)^=3:PROCc("b&(1) operators",b&(1)=8):NEXT
170 FOR T%=1 TO 2:l%%(1)=13:l%%(1)+=9:l%%(1)-=3:l%%(1) AND=22:l%%(1) OR=5:l%%(1) EOR=3:l%%(1) DIV=3:l%%(1) MOD=4:l%%(1)^=3:PROCc("l%%(1) operators",l%%(1)=8):NEXT
180 FOR T%=1 TO 2:r(1)=13:r(1)+=9:r(1)-=3:r(1) AND=22:r(1) OR=5:r(1) EOR=3:r(1) DIV=3:r(1) MOD=4:r(1)^=3:PROCc("r(1) operators",r(1)=8):NEXT
190 REM Neighbours in memory and in arrays must be left alone
200 !m%=-1:m%!4=-1:m%?1=0:m%?1+=5:PROCc("?",!m%=&FFFF05FF AND m%!4=-1)
210 m%!1=0:m%!1-=2:PROCc("! at an odd address",m%!1=-2 AND ?m%=&FF AND m%?5=&FF)
220 b&()=1:b&(1)+=255:PROCc("byte wraps",b&(0)=1 AND b&(1)=0 AND b&(2)=1)
230 l%%=1:l%%+=70000000000:l%%-=1:PROCc("64-bit",l%%=70000000000)
240 REM Values passed to each kind of parameter, which must have its old value afterwards
250 A%=77:PROCv0(5,6):y&=6:A%=77:PROCv0(y&,7):y%%=7:A%=77:PROCv0(y%%,8):y=8:A%=77:PROCv0(y,9):PROCc("A% parameter",A%=77)
260 i%=77:PROCv1(5,6):y&=6:i%=77:PROCv1(y&,7):y%%=7:i%=77:PROCv1(y%%,8):y=8:i%=77:PROCv1(y,9):PROCc("i% parameter",i%=77)
270 b&=77:PROCv2(5,6):y&=6:b&=77:PROCv2(y&,7):y%%=7:b&=77:PROCv2(y%%,8):y=8:b&=77:PROCv2(y,9):PROCc("b& parameter",b&=77)
280 l%%=77:PROCv3(5,6):y&=6:l%%=77:PROCv3(y&,7):y%%=7:l%%=77:PROCv3(y%%,8):y=8:l%%=77:PROCv3(y,9):PROCc("l%% parameter",l%%=77)
290 r=77:PROCv4(5,6):y&=6:r=77:PROCv4(y&,7):y%%=7:r=77:PROCv4(y%%,8):y=8:r=77:PROCv4(y,9):PROCc("r parameter",r=77)
300 ?m%=77:PROCv5(5,6):y&=6:?m%=77:PROCv5(y&,7):y%%=7:?m%=77:PROCv5(y%%,8):y=8:?m%=77:PROCv5(y,9):PROCc("?m% parameter",?m%=77)
310 !m%=77:PROCv6(5,6):y&=6:!m%=77:PROCv6(y&,7):y%%=7:!m%=77:PROCv6(y%%,8):y=8:!m%=77:PROCv6(y,9):PROCc("!m% parameter",!m%=77)
320 ]m%=77:PROCv7(5,6):y&=6:]m%=77:PROCv7(y&,7):y%%=7:]m%=77:PROCv7(y%%,8):y=8:]m%=77:PROCv7(y,9):PROCc("]m% parameter",]m%=77)
330 |m%=77:PROCv8(5,6):y&=6:|m%=77:PROCv8(y&,7):y%%=7:|m%=77:PROCv8(y%%,8):y=8:|m%=77:PROCv8(y,9):PROCc("|m% parameter",|m%=77)
340 REM LOCAL
350 A%=77:PROCl0:PROCc("LOCAL A%",A%=77)
360 i%=77:PROCl1:PROCc("LOCAL i%",i%=77)
370 b&=77:PROCl2:PROCc("LOCAL b&",b&=77)
380 l%%=77:PROCl3:PROCc("LOCAL l%%",l%%=77)
390 r=77:PROCl4:PROCc("LOCAL r",r=77)
400 REM RETURN: from each kind of parameter to each kind of variable
410 RESTORE 2560:FOR I%=1 TO 13:READ N$:A%=77:R%=FNr0(I%):PROCc("RETURN A% to "+N$,R%=6 AND A%=77):NEXT
420 RESTORE 2560:FOR I%=1 TO 13:READ N$:i%=77:R%=FNr1(I%):PROCc("RETURN i% to "+N$,R%=6 AND i%=77):NEXT
430 RESTORE 2560:FOR I%=1 TO 13:READ N$:b&=77:R%=FNr2(I%):PROCc("RETURN b& to "+N$,R%=6 AND b&=77):NEXT
440 RESTORE 2560:FOR I%=1 TO 13:READ N$:l%%=77:R%=FNr3(I%):PROCc("RETURN l%% to "+N$,R%=6 AND l%%=77):NEXT
450 RESTORE 2560:FOR I%=1 TO 13:READ N$:r=77:R%=FNr4(I%):PROCc("RETURN r to "+N$,R%=6 AND r=77):NEXT
460 RESTORE 2560:FOR I%=1 TO 13:READ N$:?m%=77:R%=FNr5(I%):PROCc("RETURN ?m% to "+N$,R%=6 AND ?m%=77):NEXT
470 RESTORE 2560:FOR I%=1 TO 13:READ N$:!m%=77:R%=FNr6(I%):PROCc("RETURN !m% to "+N$,R%=6 AND !m%=77):NEXT
480 RESTORE 2560:FOR I%=1 TO 13:READ N$:]m%=77:R%=FNr7(I%):PROCc("RETURN ]m% to "+N$,R%=6 AND ]m%=77):NEXT
490 RESTORE 2560:FOR I%=1 TO 13:READ N$:|m%=77:R%=FNr8(I%):PROCc("RETURN |m% to "+N$,R%=6 AND |m%=77):NEXT
500 REM Strings
510 q$="abcdefghijkl":FOR T%=1 TO 2:a$=q$:a$+="xy":PROCc("$+=",a$="abcdefghijklxy" AND q$="abcdefghijkl"):NEXT
520 a$=q$:a$+=a$:PROCc("a$+=a$",a$=q$+"abcdefghijkl"):a$=a$:PROCc("a$=a$",a$=q$+q$)
530 a$="":a$+="":PROCc("null",a$=""):a$+=q$:PROCc("null+=",a$=q$)
540 $p%="abc":$p%+="def":PROCc("$p%",$p%="abcdef" AND p%?6=13)
550 s$()="one","two","three":t$()=s$():s$()="":PROCc("array copy",t$(0)+t$(1)+t$(2)="onetwothree" AND s$(0)+s$(1)+s$(2)="")
560 s$()="oneone","twotwo","threethree":s$()=s$(0):PROCc("s$()=s$(0)",s$(0)=t$(0)+t$(0) AND s$(1)=s$(0) AND s$(2)=s$(0))
570 s$()="oneone","twotwo","threethree":s$()+=s$(0):PROCc("s$()+=s$(0)",s$(0)=STRING$(4,t$(0)) AND RIGHT$(s$(0),3)=RIGHT$(t$(0),3) AND LEFT$(s$(2),10)="threethree")
580 s$()="oneone","twotwo","threethree":s$()=s$(1):PROCc("s$()=s$(1)",s$(0)=t$(1)+t$(1) AND s$(1)=s$(0) AND s$(2)=s$(0))
590 s$()="oneone","twotwo","threethree":s$()+=s$(1):PROCc("s$()+=s$(1)",s$(1)=STRING$(4,t$(1)) AND RIGHT$(s$(0),3)=RIGHT$(t$(1),3) AND LEFT$(s$(2),10)="threethree")
600 s$()="oneone","twotwo","threethree":s$()=s$(2):PROCc("s$()=s$(2)",s$(0)=t$(2)+t$(2) AND s$(1)=s$(0) AND s$(2)=s$(0))
610 s$()="oneone","twotwo","threethree":s$()+=s$(2):PROCc("s$()+=s$(2)",s$(2)=STRING$(4,t$(2)) AND RIGHT$(s$(0),3)=RIGHT$(t$(2),3) AND LEFT$(s$(2),10)="threethree")
620 s$()=t$():s$()+=t$():s$()+=s$():PROCc("s$()+=t$()",s$(0)="oneoneoneone" AND s$(2)=STRING$(4,"three") AND t$(2)="three")
630 s$()=t$()+"!":PROCc("s$()=t$()+",s$(0)="one!" AND s$(2)="three!"):s$()="x"+"y":PROCc("s$()=temporary",s$(0)="xy" AND s$(2)="xy")
640 a$="abcdef":LEFT$(a$,2)="XYZ":PROCc("LEFT$()=",a$="XYcdef"):MID$(a$,3,2)="123":PROCc("MID$()=",a$="XY12ef"):RIGHT$(a$,2)="78":PROCc("RIGHT$()=",a$="XY1278")
650 REM Parts of a string that is a variable, and of one that is not
660 a$="abcde":b$="abc":c$="":RESTORE 2570:REPEAT:READ n%,w$,x$,y$
670 IF n%<>99 THEN PROCc("LEFT$ "+STR$(n%),LEFT$(a$,n%)=w$ AND LEFT$(b$+"de",n%)=w$):PROCc("RIGHT$ "+STR$(n%),RIGHT$(a$,n%)=x$ AND RIGHT$(b$+"de",n%)=x$)
680 IF n%<>99 THEN PROCc("MID$ "+STR$(n%),MID$(a$,n%)=y$ AND MID$(b$+"de",n%)=y$ AND MID$(a$,n%,2)=LEFT$(y$,2))
690 UNTIL n%=99:PROCc("strings kept",a$="abcde" AND b$="abc")
700 PROCc("LEFT$ and RIGHT$ with no length",LEFT$(a$)="abcd" AND RIGHT$(a$)="e" AND LEFT$(c$)="" AND RIGHT$(c$)="" AND LEFT$("x")="")
710 PROCc("MID$ with a length",MID$(a$,2,3)="bcd" AND MID$(a$,2,-1)="bcde" AND MID$(a$,2,0)="" AND MID$(c$,1,1)="")
720 PROCc("LEN and ASC",LEN(b$+"de")=5 AND LEN(c$)=0 AND ASC(c$)=-1 AND ASC(a$)=97 AND ASC(b$+a$)=97)
730 REM Nothing may be lost each time: 20,000 temporary strings of 200 characters are 4 MB
740 b$=STRING$(100,"b"):F%=END:FOR I%=1 TO 2000:a$=MID$(b$+b$,1):a$=LEFT$(b$+b$,200):a$=RIGHT$(b$+b$,200):s$()=b$+b$:NEXT:PROCc("memory lost",END-F%<4000)
750 PRINT "BAD ";BAD%
760 END
770 DEF PROCc(N$,C%)
780 IF NOT C% THEN PRINT "Wrong: ";N$:BAD%+=1
790 ENDPROC
800 DEF PROCv0(A%,W%):A%+=1:PROCc("value",A%=W%):ENDPROC
810 DEF PROCv1(i%,W%):i%+=1:PROCc("value",i%=W%):ENDPROC
820 DEF PROCv2(b&,W%):b&+=1:PROCc("value",b&=W%):ENDPROC
830 DEF PROCv3(l%%,W%):l%%+=1:PROCc("value",l%%=W%):ENDPROC
840 DEF PROCv4(r,W%):r+=1:PROCc("value",r=W%):ENDPROC
850 DEF PROCv5(?m%,W%):?m%+=1:PROCc("value",?m%=W%):ENDPROC
860 DEF PROCv6(!m%,W%):!m%+=1:PROCc("value",!m%=W%):ENDPROC
870 DEF PROCv7(]m%,W%):]m%+=1:PROCc("value",]m%=W%):ENDPROC
880 DEF PROCv8(|m%,W%):|m%+=1:PROCc("value",|m%=W%):ENDPROC
890 DEF PROCl0:LOCAL A%:PROCc("LOCAL starts at 0",A%=0):A%=5:ENDPROC
900 DEF PROCl1:LOCAL i%:PROCc("LOCAL starts at 0",i%=0):i%=5:ENDPROC
910 DEF PROCl2:LOCAL b&:PROCc("LOCAL starts at 0",b&=0):b&=5:ENDPROC
920 DEF PROCl3:LOCAL l%%:PROCc("LOCAL starts at 0",l%%=0):l%%=5:ENDPROC
930 DEF PROCl4:LOCAL r:PROCc("LOCAL starts at 0",r=0):r=5:ENDPROC
940 DEF FNr0(C%)
950 CASE C% OF
960 WHEN 1:B%=5:PROCr0(B%):=B%
970 WHEN 2:j%=5:PROCr0(j%):=j%
980 WHEN 3:c&=5:PROCr0(c&):=c&
990 WHEN 4:k%%=5:PROCr0(k%%):=k%%
1000 WHEN 5:s=5:PROCr0(s):=s
1010 WHEN 6:?n%=5:PROCr0(?n%):=?n%
1020 WHEN 7:!n%=5:PROCr0(!n%):=!n%
1030 WHEN 8:]n%=5:PROCr0(]n%):=]n%
1040 WHEN 9:|n%=5:PROCr0(|n%):=|n%
1050 WHEN 10:i%(1)=5:PROCr0(i%(1)):=i%(1)
1060 WHEN 11:b&(1)=5:PROCr0(b&(1)):=b&(1)
1070 WHEN 12:l%%(1)=5:PROCr0(l%%(1)):=l%%(1)
1080 WHEN 13:r(1)=5:PROCr0(r(1)):=r(1)
1090 ENDCASE
1100 =0
1110 DEF PROCr0(RETURN A%):A%+=1:ENDPROC
1120 DEF FNr1(C%)
1130 CASE C% OF
1140 WHEN 1:B%=5:PROCr1(B%):=B%
1150 WHEN 2:j%=5:PROCr1(j%):=j%
1160 WHEN 3:c&=5:PROCr1(c&):=c&
1170 WHEN 4:k%%=5:PROCr1(k%%):=k%%
1180 WHEN 5:s=5:PROCr1(s):=s
1190 WHEN 6:?n%=5:PROCr1(?n%):=?n%
1200 WHEN 7:!n%=5:PROCr1(!n%):=!n%
1210 WHEN 8:]n%=5:PROCr1(]n%):=]n%
1220 WHEN 9:|n%=5:PROCr1(|n%):=|n%
1230 WHEN 10:i%(1)=5:PROCr1(i%(1)):=i%(1)
1240 WHEN 11:b&(1)=5:PROCr1(b&(1)):=b&(1)
1250 WHEN 12:l%%(1)=5:PROCr1(l%%(1)):=l%%(1)
1260 WHEN 13:r(1)=5:PROCr1(r(1)):=r(1)
1270 ENDCASE
1280 =0
1290 DEF PROCr1(RETURN i%):i%+=1:ENDPROC
1300 DEF FNr2(C%)
1310 CASE C% OF
1320 WHEN 1:B%=5:PROCr2(B%):=B%
1330 WHEN 2:j%=5:PROCr2(j%):=j%
1340 WHEN 3:c&=5:PROCr2(c&):=c&
1350 WHEN 4:k%%=5:PROCr2(k%%):=k%%
1360 WHEN 5:s=5:PROCr2(s):=s
1370 WHEN 6:?n%=5:PROCr2(?n%):=?n%
1380 WHEN 7:!n%=5:PROCr2(!n%):=!n%
1390 WHEN 8:]n%=5:PROCr2(]n%):=]n%
1400 WHEN 9:|n%=5:PROCr2(|n%):=|n%
1410 WHEN 10:i%(1)=5:PROCr2(i%(1)):=i%(1)
1420 WHEN 11:b&(1)=5:PROCr2(b&(1)):=b&(1)
1430 WHEN 12:l%%(1)=5:PROCr2(l%%(1)):=l%%(1)
1440 WHEN 13:r(1)=5:PROCr2(r(1)):=r(1)
1450 ENDCASE
1460 =0
1470 DEF PROCr2(RETURN b&):b&+=1:ENDPROC
1480 DEF FNr3(C%)
1490 CASE C% OF
1500 WHEN 1:B%=5:PROCr3(B%):=B%
1510 WHEN 2:j%=5:PROCr3(j%):=j%
1520 WHEN 3:c&=5:PROCr3(c&):=c&
1530 WHEN 4:k%%=5:PROCr3(k%%):=k%%
1540 WHEN 5:s=5:PROCr3(s):=s
1550 WHEN 6:?n%=5:PROCr3(?n%):=?n%
1560 WHEN 7:!n%=5:PROCr3(!n%):=!n%
1570 WHEN 8:]n%=5:PROCr3(]n%):=]n%
1580 WHEN 9:|n%=5:PROCr3(|n%):=|n%
1590 WHEN 10:i%(1)=5:PROCr3(i%(1)):=i%(1)
1600 WHEN 11:b&(1)=5:PROCr3(b&(1)):=b&(1)
1610 WHEN 12:l%%(1)=5:PROCr3(l%%(1)):=l%%(1)
1620 WHEN 13:r(1)=5:PROCr3(r(1)):=r(1)
1630 ENDCASE
1640 =0
1650 DEF PROCr3(RETURN l%%):l%%+=1:ENDPROC
1660 DEF FNr4(C%)
1670 CASE C% OF
1680 WHEN 1:B%=5:PROCr4(B%):=B%
1690 WHEN 2:j%=5:PROCr4(j%):=j%
1700 WHEN 3:c&=5:PROCr4(c&):=c&
1710 WHEN 4:k%%=5:PROCr4(k%%):=k%%
1720 WHEN 5:s=5:PROCr4(s):=s
1730 WHEN 6:?n%=5:PROCr4(?n%):=?n%
1740 WHEN 7:!n%=5:PROCr4(!n%):=!n%
1750 WHEN 8:]n%=5:PROCr4(]n%):=]n%
1760 WHEN 9:|n%=5:PROCr4(|n%):=|n%
1770 WHEN 10:i%(1)=5:PROCr4(i%(1)):=i%(1)
1780 WHEN 11:b&(1)=5:PROCr4(b&(1)):=b&(1)
1790 WHEN 12:l%%(1)=5:PROCr4(l%%(1)):=l%%(1)
1800 WHEN 13:r(1)=5:PROCr4(r(1)):=r(1)
1810 ENDCASE
1820 =0
1830 DEF PROCr4(RETURN r):r+=1:ENDPROC
1840 DEF FNr5(C%)
1850 CASE C% OF
1860 WHEN 1:B%=5:PROCr5(B%):=B%
1870 WHEN 2:j%=5:PROCr5(j%):=j%
1880 WHEN 3:c&=5:PROCr5(c&):=c&
1890 WHEN 4:k%%=5:PROCr5(k%%):=k%%
1900 WHEN 5:s=5:PROCr5(s):=s
1910 WHEN 6:?n%=5:PROCr5(?n%):=?n%
1920 WHEN 7:!n%=5:PROCr5(!n%):=!n%
1930 WHEN 8:]n%=5:PROCr5(]n%):=]n%
1940 WHEN 9:|n%=5:PROCr5(|n%):=|n%
1950 WHEN 10:i%(1)=5:PROCr5(i%(1)):=i%(1)
1960 WHEN 11:b&(1)=5:PROCr5(b&(1)):=b&(1)
1970 WHEN 12:l%%(1)=5:PROCr5(l%%(1)):=l%%(1)
1980 WHEN 13:r(1)=5:PROCr5(r(1)):=r(1)
1990 ENDCASE
2000 =0
2010 DEF PROCr5(RETURN ?m%):?m%+=1:ENDPROC
2020 DEF FNr6(C%)
2030 CASE C% OF
2040 WHEN 1:B%=5:PROCr6(B%):=B%
2050 WHEN 2:j%=5:PROCr6(j%):=j%
2060 WHEN 3:c&=5:PROCr6(c&):=c&
2070 WHEN 4:k%%=5:PROCr6(k%%):=k%%
2080 WHEN 5:s=5:PROCr6(s):=s
2090 WHEN 6:?n%=5:PROCr6(?n%):=?n%
2100 WHEN 7:!n%=5:PROCr6(!n%):=!n%
2110 WHEN 8:]n%=5:PROCr6(]n%):=]n%
2120 WHEN 9:|n%=5:PROCr6(|n%):=|n%
2130 WHEN 10:i%(1)=5:PROCr6(i%(1)):=i%(1)
2140 WHEN 11:b&(1)=5:PROCr6(b&(1)):=b&(1)
2150 WHEN 12:l%%(1)=5:PROCr6(l%%(1)):=l%%(1)
2160 WHEN 13:r(1)=5:PROCr6(r(1)):=r(1)
2170 ENDCASE
2180 =0
2190 DEF PROCr6(RETURN !m%):!m%+=1:ENDPROC
2200 DEF FNr7(C%)
2210 CASE C% OF
2220 WHEN 1:B%=5:PROCr7(B%):=B%
2230 WHEN 2:j%=5:PROCr7(j%):=j%
2240 WHEN 3:c&=5:PROCr7(c&):=c&
2250 WHEN 4:k%%=5:PROCr7(k%%):=k%%
2260 WHEN 5:s=5:PROCr7(s):=s
2270 WHEN 6:?n%=5:PROCr7(?n%):=?n%
2280 WHEN 7:!n%=5:PROCr7(!n%):=!n%
2290 WHEN 8:]n%=5:PROCr7(]n%):=]n%
2300 WHEN 9:|n%=5:PROCr7(|n%):=|n%
2310 WHEN 10:i%(1)=5:PROCr7(i%(1)):=i%(1)
2320 WHEN 11:b&(1)=5:PROCr7(b&(1)):=b&(1)
2330 WHEN 12:l%%(1)=5:PROCr7(l%%(1)):=l%%(1)
2340 WHEN 13:r(1)=5:PROCr7(r(1)):=r(1)
2350 ENDCASE
2360 =0
2370 DEF PROCr7(RETURN ]m%):]m%+=1:ENDPROC
2380 DEF FNr8(C%)
2390 CASE C% OF
2400 WHEN 1:B%=5:PROCr8(B%):=B%
2410 WHEN 2:j%=5:PROCr8(j%):=j%
2420 WHEN 3:c&=5:PROCr8(c&):=c&
2430 WHEN 4:k%%=5:PROCr8(k%%):=k%%
2440 WHEN 5:s=5:PROCr8(s):=s
2450 WHEN 6:?n%=5:PROCr8(?n%):=?n%
2460 WHEN 7:!n%=5:PROCr8(!n%):=!n%
2470 WHEN 8:]n%=5:PROCr8(]n%):=]n%
2480 WHEN 9:|n%=5:PROCr8(|n%):=|n%
2490 WHEN 10:i%(1)=5:PROCr8(i%(1)):=i%(1)
2500 WHEN 11:b&(1)=5:PROCr8(b&(1)):=b&(1)
2510 WHEN 12:l%%(1)=5:PROCr8(l%%(1)):=l%%(1)
2520 WHEN 13:r(1)=5:PROCr8(r(1)):=r(1)
2530 ENDCASE
2540 =0
2550 DEF PROCr8(RETURN |m%):|m%+=1:ENDPROC
2560 DATA "B%","j%","c&","k%%","s","?n%","!n%","]n%","|n%","i%(1)","b&(1)","l%%(1)","r(1)"
2570 DATA -1,"abcde","","",0,"","","abcde",1,"a","e","abcde",3,"abc","cde","cde",5,"abcde","abcde","e",6,"abcde","abcde","",10,"abcde","abcde","",99,"","",""
