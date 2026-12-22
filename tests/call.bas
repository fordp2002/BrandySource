REM call.bas - CALL and USR to machine code for the ARM2
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
REM Licence: GPL-3.0
bad%=0
ON ERROR PRINT REPORT$;" at line ";ERL:PRINT "BAD 99":END
DIM code% 2000,out% 200,mem% 100
P%=code%
REPEAT
READ name$,words%
CASE name$ OF
WHEN "registers":registers%=P%
WHEN "list":list%=P%
WHEN "follow":follow%=P%
WHEN "double":double%=P%
WHEN "negate":negate%=P%
WHEN "sum":sum%=P%
WHEN "negateall":negateall%=P%
WHEN "byte":byte%=P%
WHEN "shorten":shorten%=P%
WHEN "fill":fill%=P%
WHEN "swap":swap%=P%
WHEN "ends":ends%=P%
WHEN "fail":fail%=P%
WHEN "stray":stray%=P%
WHEN "write":write%=P%
WHEN "wreck":wreck%=P%
ENDCASE
IF words%>0 FOR I%=1 TO words%:READ word:!P%=word:P%+=4:NEXT
UNTIL words%=0
REM registers: stores R0 to R11 at H%, and returns 42
DATA registers,3
DATA &E8870FFF,&E3A0002A,&E1A0F00E
REM list: copies the parameter list to A%
DATA list,7
DATA &E1B0118A,&01A0F00E,&E4992004,&E4802004,&E2511004,&1AFFFFFB
DATA &E1B0F00E
REM follow: stores at A% the word that the first entry points to
DATA follow,4
DATA &E5991000,&E5911000,&E5801000,&E1B0F00E
REM double: doubles an integer
DATA double,5
DATA &E5991000,&E5910000,&E0800000,&E5810000,&E1B0F00E
REM negate: changes the sign of a real
DATA negate,5
DATA &E5991000,&E5910000,&E2200102,&E5810000,&E1B0F00E
REM sum: adds up an integer array, puts the answer in it all, and the number of dimensions in A% there
DATA sum,17
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E3A03000,&E1A04001,&E1A05002,&E4940004,&E0833000,&E2555001
DATA &1AFFFFFB,&E4813004,&E2522001,&1AFFFFFC,&E1B0F00E
REM negateall: changes the sign of each real in an array
DATA negateall,12
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E5910000,&E2200102,&E4810008,&E2522001,&1AFFFFFA,&E1B0F00E
REM byte: adds 1 to a byte
DATA byte,5
DATA &E5991000,&E5D10000,&E2800001,&E5C10000,&E1B0F00E
REM shorten: takes the last character off a string
DATA shorten,5
DATA &E5991000,&E5D10004,&E2400001,&E5C10004,&E1B0F00E
REM fill: gives a string 200 characters "A" made in the string accumulator
DATA fill,15
DATA &E5991000,&E3A020C8,&E5C12004,&E3A00041,&E2522001,&E7CB0002
DATA &1AFFFFFC,&E4C1B001,&E1A0B42B,&E4C1B001,&E1A0B42B,&E4C1B001
DATA &E1A0B42B,&E4C1B001,&E1B0F00E
REM swap: exchanges the information blocks of two strings
DATA swap,9
DATA &E899000E,&E3A02005,&E5D10000,&E5D34000,&E4C14001,&E4C30001
DATA &E2522001,&1AFFFFF9,&E1B0F00E
REM ends: exchanges the first and last strings of an array
DATA ends,17
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E2422001,&E0822102,&E0813002,&E3A02005,&E5D10000,&E5D34000
DATA &E4C14001,&E4C30001,&E2522001,&1AFFFFF9,&E1B0F00E
REM fail: returns an error, 77 "Oops"
DATA fail,5
DATA &E28F0000,&E39EF201,&0000004D,&73706F4F,&00000000
REM stray: returns with V set and R0 no address
DATA stray,4
DATA &E3A00102,&E2501001,&E3A00001,&E1A0F00E
REM write: prints "*" with the table's oswrch
DATA write,5
DATA &E52DE004,&E3A0002A,&E1A0E00F,&E598F018,&E8FD8000
REM wreck: loses every register but R13
DATA wreck,14
DATA &E3A01000,&E3A02000,&E3A03000,&E3A04000,&E3A05000,&E3A06000
DATA &E3A07000,&E3A08000,&E3A09000,&E3A0A000,&E3A0B000,&E3A0C000
DATA &E3A00007,&E1B0F00E
DATA end,0
REM Registers and USR
A%=1:B%=-2:C%=3:D%=4:E%=5:F%=6:G%=7:H%=out%
PROCcheck("USR",USR(registers%),42)
PROCcheck("R0",out%!0,1):PROCcheck("R1",out%!4,-2):PROCcheck("R6",out%!24,7):PROCcheck("R7",out%!28,out%)
PROCcheck("table",!(out%!32)>=2,TRUE):PROCcheck("USR's R10",out%!40,0)
CALL registers%:PROCcheck("empty list",out%!36>&8000,TRUE):PROCcheck("R10",out%!40,0)
CALL registers%,x%,y%,z%:PROCcheck("three",out%!40,3)
PROCcheck("A% stays",A%,1)
PROCcheck("lost registers",USR(wreck%)+USR wreck%,14)
REM The parameter list, last first
DIM i%(9),r(4),s$(3),t%(2,3)
A%=out%:x%=5:x=1.5:x$="text"
CALL list%,x%,x,i%(3),r(2),?mem%,mem%!4,|(mem%+8),$(mem%+20),A%,x$,s$(1),i%(),r(),s$()
FOR I%=0 TO 13:READ want%:PROCcheck("type "+STR$I%,out%!(I%*8+4),want%):NEXT
DATA &180,&108,&104,&80,&80,4,&81,8,4,0,8,4,8,4
PROCcheck("$",out%!48,mem%+20):PROCcheck("|",out%!56,mem%+8):PROCcheck("!",out%!64,mem%+4):PROCcheck("?",out%!72,mem%)
PROCcheck("x%",!(out%!104),5):PROCcheck("x",|(out%!96),1.5)
PROCcheck("A% itself",!(out%!40),out%)
REM Numbers
x%=21:CALL double%,x%:PROCcheck("double",x%,42)
i%(4)=100:CALL double%,y%,i%(4):PROCcheck("element",i%(4),200)
mem%!1=-3:CALL byte%,mem%!1:PROCcheck("!odd",mem%!1,-2)
x=0.1:CALL negate%,x:PROCcheck("real",x,-0.1)
r(3)=1E30:CALL negate%,r(3):PROCcheck("real element",r(3),-1E30)
|mem%=PI:CALL negate%,|mem%:PROCcheck("real |",|mem%,-PI)
?mem%=8:CALL byte%,?mem%:PROCcheck("byte",?mem%,9)
$mem%="Ant":CALL byte%,$mem%:PROCcheck("$ string",$mem%="Bnt",TRUE)
CALL double%,new%:PROCcheck("new variable",new%,0)
REM Arrays
FOR I%=0 TO 9:i%(I%)=I%:NEXT:CALL sum%,i%():PROCcheck("array",i%(0),45):PROCcheck("array's end",i%(9),45)
t%()=2:CALL sum%,t%():PROCcheck("two dimensions",t%(2,3),24)
A%=mem%:CALL follow%,t%():a%=!mem%:t%(0,0)=99
PROCcheck("sizes",a%!0=3 AND a%!4=4 AND a%!8=0 AND a%!12=12,TRUE):PROCcheck("start",a%!16,99)
r()=1.25:CALL negateall%,r():PROCcheck("reals",r(0)=-1.25 AND r(4)=-1.25,TRUE)
PROClocal
DIM HIMEM h%(50):h%()=1:CALL sum%,h%():PROCcheck("off heap",h%(50),51):CLEAR HIMEM h%()
REM Strings
x$="hello":CALL shorten%,x$:PROCcheck("shorten",x$="hell",TRUE)
x$="h":CALL shorten%,x$:PROCcheck("to nothing",x$="",TRUE)
CALL fill%,x$:PROCcheck("fill",x$=STRING$(200,"A"),TRUE):x$+="B":PROCcheck("longer",LEN(x$),201)
CALL fill%,s$(2):PROCcheck("fill element",s$(2)=STRING$(200,"A"),TRUE)
x$="first":y$="the second":CALL swap%,x$,y$:PROCcheck("swap",x$="the second" AND y$="first",TRUE)
CALL swap%,x$,x$:PROCcheck("swap with itself",x$="the second",TRUE)
FOR I%=0 TO 3:s$(I%)="string "+STR$I%:NEXT
CALL ends%,s$():PROCcheck("ends",s$(0)="string 3" AND s$(1)="string 1" AND s$(3)="string 0",TRUE)
CALL shorten%,s$(),s$(1):PROCcheck("element of array",s$(1)="string ",TRUE)
CALL ends%,s$(0),s$():PROCcheck("both",s$(0)="string 0" AND s$(3)="string 3",TRUE)
x$=STRING$(255,"L"):CALL shorten%,x$:PROCcheck("longest",LEN(x$),254)
FOR I%=1 TO 3000:x$="some text":CALL swap%,x$,y$:CALL ends%,s$():CALL sum%,t%():t%()=1:NEXT
PROCcheck("many times",x$="some text" AND y$="some text",TRUE)
REM The operating system, and errors
P%=POS:CALL write%:PROCcheck("oswrch",POS,P%+1):PRINT
PROCcheck("USR's V",USR(fail%)>code%,TRUE):CALL stray%
FOR N%=1 TO 13:READ want%:PROCfails(N%,want%):NEXT
DATA 77,242,242,242,242,19,19,6,6,6,14,31,16
PROCcheck("FN in the list",FNagain(3),8)
PRINT "BAD ";bad%
END
DEF PROClocal
LOCAL l%(),l$():DIM l%(4),l$(2)
l%()=3:CALL sum%,l%():PROCcheck("local",l%(4),15)
l$(0)="p":l$(2)="q":CALL ends%,l$():PROCcheck("local strings",l$(0)="q" AND l$(2)="p",TRUE)
ENDPROC
DEF FNagain(N%):LOCAL v%:v%=N%
IF N%>0 CALL double%,i%(0),i%(FNagain(N%-1)*0+1),v%:=v%+2
=0
DEF PROCfails(N%,want%)
LOCAL b&,c%%,long$,u$():long$=STRING$(256,"x")
LOCAL ERROR
ON ERROR LOCAL PROCcheck("error "+STR$N%,ERR,want%):IF N%=1 PROCcheck("message",REPORT$="Oops",TRUE):ENDPROC ELSE ENDPROC
CASE N% OF
WHEN 1:CALL fail%
WHEN 2:CALL &1000
WHEN 3:CALL code%+2
WHEN 4:CALL &FFF4,x%
WHEN 5:x%=USR(&7000000)
WHEN 6:CALL list%,long$
WHEN 7:s$(2)=long$:CALL list%,s$()
WHEN 8:CALL list%,b&
WHEN 9:CALL list%,c%%
WHEN 10:CALL list%,](mem%)
WHEN 11:CALL list%,u$()
WHEN 12:CALL list%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%
WHEN 13:CALL list% x%
ENDCASE
PROCcheck("no error "+STR$N%,0,want%)
ENDPROC
DEF PROCcheck(what$,got,wanted)
IF got<>wanted PRINT what$;": got ";got;" not ";wanted:bad%+=1
ENDPROC
