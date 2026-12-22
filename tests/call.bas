REM call.bas - CALL and USR to machine code, for the ARM2, the 68000, a PC's CPU and a Pico 2
REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
REM Licence: GPL-3.0
bad%=0
ON ERROR PRINT REPORT$;" at line ";ERL:PRINT "BAD 99":END
DIM code% 2000,out% 200,mem% 100
REM Each CPU's code is in its own units: words for the ARM, 16 bits for the 68000 and a Pico 2, and bytes for a PC's CPU.
REM The program's header says which CPU this is. Programs start at &8000, but a Pico 2's RAM is higher up.
header%=&8000:IF PAGE>&20000000 header%=&20004000
thumb%=header%?16=3:arm%=header%?12=40 AND NOT thumb%:cpu$="68000":unit%=2:IF arm% cpu$="arm":unit%=4
REM PiTubeDirect's Native ARM is an ARM without the 26-bit forms of these instructions
native%=arm% AND header%?16=0
amd64%=header%?12=62:IF amd64% cpu$="amd64":unit%=1
IF thumb% cpu$="thumb"
low_first%=arm% OR amd64% OR thumb%
P%=code%
REPEAT
READ for$,name$,units%
IF for$=cpu$ OR (native% AND for$="arm32") THEN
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
WHEN "divide":divide%=P%
WHEN "trap":trap%=P%
ENDCASE
ENDIF
IF units%>0 FOR I%=1 TO units%:READ value%:PROCstore(value%):NEXT
UNTIL units%=0
REM registers: stores the 12 registers at H%, and returns 42
DATA arm,registers,3
DATA &E8870FFF,&E3A0002A,&E1A0F00E
REM list: copies the parameter list to A%
DATA arm,list,7
DATA &E1B0118A,&01A0F00E,&E4992004,&E4802004,&E2511004,&1AFFFFFB
DATA &E1B0F00E
REM follow: stores at A% the word that the first entry points to
DATA arm,follow,4
DATA &E5991000,&E5911000,&E5801000,&E1B0F00E
REM double: doubles an integer
DATA arm,double,5
DATA &E5991000,&E5910000,&E0800000,&E5810000,&E1B0F00E
REM negate: changes the sign of a real
DATA arm,negate,5
DATA &E5991000,&E5910000,&E2200102,&E5810000,&E1B0F00E
REM sum: adds up an integer array, puts the answer in it all, and the number of dimensions in A% there
DATA arm,sum,17
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E3A03000,&E1A04001,&E1A05002,&E4940004,&E0833000,&E2555001
DATA &1AFFFFFB,&E4813004,&E2522001,&1AFFFFFC,&E1B0F00E
REM negateall: changes the sign of each real in an array
DATA arm,negateall,12
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E5910000,&E2200102,&E4810008,&E2522001,&1AFFFFFA,&E1B0F00E
REM byte: adds 1 to a byte
DATA arm,byte,5
DATA &E5991000,&E5D10000,&E2800001,&E5C10000,&E1B0F00E
REM shorten: takes the last character off a string
DATA arm,shorten,5
DATA &E5991000,&E5D10004,&E2400001,&E5C10004,&E1B0F00E
REM fill: gives a string 200 characters "A" made in the string accumulator
DATA arm,fill,15
DATA &E5991000,&E3A020C8,&E5C12004,&E3A00041,&E2522001,&E7CB0002
DATA &1AFFFFFC,&E4C1B001,&E1A0B42B,&E4C1B001,&E1A0B42B,&E4C1B001
DATA &E1A0B42B,&E4C1B001,&E1B0F00E
REM swap: exchanges the information blocks of two strings
DATA arm,swap,9
DATA &E899000E,&E3A02005,&E5D10000,&E5D34000,&E4C14001,&E4C30001
DATA &E2522001,&1AFFFFF9,&E1B0F00E
REM ends: exchanges the first and last strings of an array
DATA arm,ends,17
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E2422001,&E0822102,&E0813002,&E3A02005,&E5D10000,&E5D34000
DATA &E4C14001,&E4C30001,&E2522001,&1AFFFFF9,&E1B0F00E
REM fail: returns an error, 77 "Oops"
DATA arm,fail,5
DATA &E28F0000,&E39EF201,&0000004D,&73706F4F,&00000000
REM stray: returns with V set and R0 no address
DATA arm,stray,4
DATA &E3A00102,&E2501001,&E3A00001,&E1A0F00E
REM write: prints "*" with the table's oswrch
DATA arm,write,5
DATA &E52DE004,&E3A0002A,&E1A0E00F,&E598F018,&E8FD8000
REM wreck: loses every register but R13
DATA arm,wreck,14
DATA &E3A01000,&E3A02000,&E3A03000,&E3A04000,&E3A05000,&E3A06000
DATA &E3A07000,&E3A08000,&E3A09000,&E3A0A000,&E3A0B000,&E3A0C000
DATA &E3A00007,&E1B0F00E
REM Some again for PiTubeDirect: an ARM without the 26-bit forms, and with a real's low word first
DATA arm32,negate,5
DATA &E5991000,&E5910004,&E2200102,&E5810004,&E1A0F00E
DATA arm32,negateall,13
DATA &E5991000,&E5911000,&E4912004,&E3520000,&1AFFFFFC,&E4912004
DATA &E5910004,&E2200102,&E5810004,&E2811008,&E2522001,&1AFFFFF9
DATA &E1A0F00E
DATA arm32,fail,6
DATA &E28F0004,&E328F201,&E1A0F00E,&0000004D,&73706F4F,&00000000
DATA arm32,write,6
DATA &E92D4010,&E3A0002A,&E1A0E00F,&E598F018,&E1500000,&E8BD8010
REM The same for the 68000, and:
REM divide: divides by 0
REM trap: calls OS_CLI with a bad command, and returns the ROM's error
DATA 68000,registers,5
DATA &2047,&48D0,&3CFF,&702A,&4E75
DATA 68000,list,9
DATA &2040,&320C,&6000,&6,&20DB,&20DB,&51C9,&FFFA,&4E75
DATA 68000,follow,4
DATA &2040,&2253,&2091,&4E75
DATA 68000,double,4
DATA &2053,&2010,&D190,&4E75
DATA 68000,negate,4
DATA &2053,&850,&7,&4E75
DATA 68000,sum,20
DATA &2053,&2050,&74FF,&5282,&4A98,&6600,&FFFA,&2218,&2248,&2001,&7600,&D699
DATA &5380,&6600,&FFFA,&20C3,&5381,&6600,&FFFA,&4E75
DATA 68000,negateall,13
DATA &2053,&2050,&4A98,&6600,&FFFC,&2218,&850,&7,&5088,&5381,&6600,&FFF6
DATA &4E75
DATA 68000,byte,3
DATA &2053,&5210,&4E75
DATA 68000,shorten,4
DATA &2053,&5328,&4,&4E75
DATA 68000,fill,11
DATA &2053,&20CD,&10BC,&C8,&323C,&C7,&1AFC,&41,&51C9,&FFFA,&4E75
DATA 68000,swap,10
DATA &2053,&226B,&8,&7404,&1010,&10D1,&12C0,&51CA,&FFF8,&4E75
DATA 68000,ends,18
DATA &2053,&2050,&4A98,&6600,&FFFC,&2218,&5381,&C2FC,&5,&43F0,&1800,&7404
DATA &1010,&10D1,&12C0,&51CA,&FFF8,&4E75
DATA 68000,fail,10
DATA &41FA,&A,&2008,&3C,&2,&4E75,&4D,&4F6F,&7073,&0
DATA 68000,stray,4
DATA &7001,&3C,&2,&4E75
DATA 68000,write,8
DATA &4878,&2A,&206A,&18,&4E90,&588F,&4A80,&4E75
DATA 68000,wreck,16
DATA &7200,&7400,&7600,&7800,&7A00,&7C00,&7E00,&2047,&2247,&2447,&2647,&2847
DATA &2A47,&2C47,&7007,&4E75
DATA 68000,divide,3
DATA &80FC,&0,&4E75
DATA 68000,trap,11
DATA &41FA,&C,&2008,&91C8,&5A48,&4E4C,&4E75,&4E4F,&5355,&4348,&0
REM The same for the PC's CPU, in bytes
DATA amd64,registers,65
DATA &67,&41,&89,&1,&67,&41,&89,&59,&4,&67,&41,&89,&49,&8,&67,&41
DATA &89,&51,&C,&67,&41,&89,&71,&10,&67,&41,&89,&79,&14,&67,&45,&89
DATA &41,&18,&67,&45,&89,&49,&1C,&67,&45,&89,&51,&20,&67,&45,&89,&59
DATA &24,&67,&45,&89,&61,&28,&67,&45,&89,&69,&2C,&B8,&2A,&0,&0,&0
DATA &C3
DATA amd64,list,12
DATA &89,&C7,&44,&89,&DE,&43,&8D,&C,&24,&F3,&A5,&C3
DATA amd64,follow,10
DATA &41,&8B,&13,&8B,&12,&89,&C0,&89,&10,&C3
DATA amd64,double,12
DATA &41,&8B,&13,&8B,&2,&1,&C0,&89,&2,&85,&C0,&C3
DATA amd64,negate,8
DATA &41,&8B,&13,&80,&72,&7,&80,&C3
DATA amd64,sum,43
DATA &41,&8B,&13,&8B,&12,&83,&C2,&4,&83,&7A,&FC,&0,&75,&F7,&8B,&32
DATA &83,&C2,&4,&89,&D7,&89,&F1,&31,&C0,&3,&7,&83,&C7,&4,&FF,&C9
DATA &75,&F7,&89,&F1,&89,&D7,&F3,&AB,&85,&C0,&C3
DATA amd64,negateall,33
DATA &41,&8B,&13,&8B,&12,&83,&C2,&4,&83,&7A,&FC,&0,&75,&F7,&8B,&A
DATA &83,&C2,&4,&80,&72,&7,&80,&83,&C2,&8,&FF,&C9,&75,&F5,&85,&C0
DATA &C3
DATA amd64,byte,8
DATA &41,&8B,&13,&FE,&2,&85,&C0,&C3
DATA amd64,shorten,9
DATA &41,&8B,&13,&FE,&4A,&4,&85,&C0,&C3
DATA amd64,fill,23
DATA &41,&8B,&13,&C6,&42,&4,&C8,&44,&89,&2A,&44,&89,&EF,&B0,&41,&B9
DATA &C8,&0,&0,&0,&F3,&AA,&C3
DATA amd64,swap,23
DATA &41,&8B,&13,&41,&8B,&7B,&8,&8B,&2,&87,&7,&89,&2,&8A,&42,&4
DATA &86,&47,&4,&88,&42,&4,&C3
DATA amd64,ends,44
DATA &41,&8B,&13,&8B,&12,&83,&C2,&4,&83,&7A,&FC,&0,&75,&F7,&8B,&A
DATA &83,&C2,&4,&FF,&C9,&8D,&3C,&89,&1,&D7,&8B,&2,&87,&7,&89,&2
DATA &8A,&42,&4,&86,&47,&4,&88,&42,&4,&85,&C0,&C3
DATA amd64,fail,20
DATA &8D,&5,&5,&0,&0,&0,&B1,&7F,&FE,&C1,&C3,&4D,&0,&0,&0,&4F
DATA &6F,&70,&73,&0
DATA amd64,stray,10
DATA &B8,&1,&0,&0,&0,&B1,&7F,&FE,&C1,&C3
DATA amd64,write,16
DATA &55,&BF,&2A,&0,&0,&0,&41,&8B,&42,&18,&FF,&D0,&5D,&85,&C0,&C3
DATA amd64,wreck,42
DATA &31,&DB,&31,&C9,&31,&D2,&31,&F6,&31,&FF,&31,&ED,&45,&31,&C0,&45
DATA &31,&C9,&45,&31,&D2,&45,&31,&DB,&45,&31,&E4,&45,&31,&ED,&45,&31
DATA &F6,&45,&31,&FF,&B8,&7,&0,&0,&0,&C3
DATA amd64,divide,5
DATA &31,&C9,&F7,&F1,&C3
REM The same for the Raspberry Pi Pico 2, in Thumb code. Each has an even number of units, as ADR needs.
DATA thumb,registers,4
DATA &E887,&FFF,&202A,&4770
DATA thumb,list,12
DATA &EA5F,&14A,&D005,&F859,&2B04,&F840,&2B04,&3901,&D1F9,&4280,&4770,&BF00
DATA thumb,follow,6
DATA &F8D9,&1000,&6809,&6001,&4770,&BF00
DATA thumb,double,8
DATA &F8D9,&1000,&6808,&40,&6008,&4280,&4770,&BF00
DATA thumb,negate,8
DATA &F8D9,&1000,&6848,&F080,&4000,&6048,&4770,&BF00
DATA thumb,sum,24
DATA &F8D9,&1000,&6809,&F851,&2B04,&2A00,&D1FB,&F851,&2B04,&2300,&460C,&4615
DATA &F854,&6B04,&4433,&3D01,&D1FA,&F841,&3B04,&3A01,&D1FB,&4280,&4770,&BF00
DATA thumb,negateall,18
DATA &F8D9,&1000,&6809,&F851,&2B04,&2A00,&D1FB,&F851,&2B04,&6848,&F080,&4000
DATA &6048,&3108,&3A01,&D1F8,&4280,&4770
DATA thumb,byte,8
DATA &F8D9,&1000,&7808,&3001,&7008,&4280,&4770,&BF00
DATA thumb,shorten,8
DATA &F8D9,&1000,&7908,&3801,&7108,&4280,&4770,&BF00
DATA thumb,fill,14
DATA &F8D9,&1000,&22C8,&710A,&F8C1,&B000,&2041,&3A01,&F80B,&2,&D1FB,&4280
DATA &4770,&BF00
DATA thumb,swap,16
DATA &F8D9,&1000,&F8D9,&3008,&2205,&7808,&781C,&F801,&4B01,&F803,&B01,&3A01
DATA &D1F7,&4280,&4770,&BF00
DATA thumb,ends,24
DATA &F8D9,&1000,&6809,&F851,&2B04,&2A00,&D1FB,&F851,&2B04,&3A01,&EB02,&282
DATA &188B,&2205,&7808,&781C,&F801,&4B01,&F803,&B01,&3A01,&D1F7,&4280,&4770
DATA thumb,fail,12
DATA &F04F,&4100,&3901,&A001,&4770,&BF00,&4D,&0,&6F4F,&7370,&0,&0
DATA thumb,stray,6
DATA &F04F,&4100,&3901,&F04F,&1,&4770
DATA thumb,write,8
DATA &B510,&202A,&F8D8,&1018,&4788,&4280,&BD10,&BF00
DATA thumb,wreck,16
DATA &2100,&2200,&2300,&2400,&2500,&2600,&2700,&4688,&4689,&468A,&468B,&468C
DATA &2007,&4280,&4770,&BF00
DATA end,end,0
REM Registers and USR
A%=1:B%=-2:C%=3:D%=4:E%=5:F%=6:G%=7:H%=out%
PROCcheck("USR",USR(registers%),42)
PROCcheck("first",FNword(out%+0),1):PROCcheck("second",FNword(out%+4),-2):PROCcheck("seventh",FNword(out%+24),7):PROCcheck("eighth",FNword(out%+28),out%)
PROCcheck("table",FNword(FNword(out%+32))>=2,TRUE):PROCcheck("USR's count",FNword(out%+40),0)
CALL registers%:PROCcheck("empty list",FNword(out%+36)>&8000,TRUE):PROCcheck("count",FNword(out%+40),0)
CALL registers%,x%,y%,z%:PROCcheck("three",FNword(out%+40),3)
PROCcheck("A% stays",A%,1)
PROCcheck("lost registers",USR(wreck%)+USR wreck%,14)
REM The parameter list, last first
DIM i%(9),r(4),s$(3),t%(2,3)
A%=out%:x%=5:x=1.5:x$="text"
CALL list%,x%,x,i%(3),r(2),?mem%,mem%!4,|(mem%+8),$(mem%+20),A%,x$,s$(1),i%(),r(),s$()
FOR I%=0 TO 13:READ want%:PROCcheck("type "+STR$I%,FNword(out%+(I%*8+4)),want%):NEXT
DATA &180,&108,&104,&80,&80,4,&81,8,4,0,8,4,8,4
PROCcheck("$",FNword(out%+48),mem%+20):PROCcheck("|",FNword(out%+56),mem%+8):PROCcheck("!",FNword(out%+64),mem%+4):PROCcheck("?",FNword(out%+72),mem%)
PROCcheck("x%",FNword(FNword(out%+104)),5):PROCcheck("x",|FNword(out%+96),1.5)
PROCcheck("A% itself",FNword(FNword(out%+40)),out%)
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
A%=mem%:CALL follow%,t%():a%=FNword(mem%):t%(0,0)=99
PROCcheck("sizes",FNword(a%)=3 AND FNword(a%+4)=4 AND FNword(a%+8)=0 AND FNword(a%+12)=12,TRUE):PROCcheck("start",FNword(a%+16),99)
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
REM Beebium's Pico 2 has no trap for a division by 0
IF NOT arm% AND NOT thumb% FOR N%=14 TO 16+amd64%:READ want%:PROCfails(N%,want%):NEXT
DATA 18,18,254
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
WHEN 3:IF amd64% CALL &7FFF ELSE CALL code%+1
WHEN 4:CALL &FFF4,x%
WHEN 5:x%=USR(&70000000)
WHEN 6:CALL list%,long$
WHEN 7:s$(2)=long$:CALL list%,s$()
WHEN 8:CALL list%,b&
WHEN 9:CALL list%,c%%
WHEN 10:CALL list%,](mem%)
WHEN 11:CALL list%,u$()
WHEN 12:CALL list%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%,x%
WHEN 13:CALL list% x%
WHEN 14:CALL divide%
WHEN 15:x%=USR divide%
WHEN 16:CALL trap%
ENDCASE
PROCcheck("no error "+STR$N%,0,want%)
ENDPROC
DEF PROCcheck(what$,got,wanted)
IF got<>wanted PRINT what$;": got ";got;" not ";wanted:bad%+=1
ENDPROC
DEF PROCstore(value%)
IF for$=cpu$ OR (native% AND for$="arm32") THEN
IF native% AND value%=&E1B0F00E value%=&E1A0F00E
IF arm% !P%=value%
IF amd64% ?P%=value%
IF thumb% ?P%=value%:P%?1=value% DIV 256
IF unit%=2 AND NOT thumb% ?P%=value% DIV 256:P%?1=value%
P%+=unit%
ENDIF
ENDPROC
REM A word that machine code or BASIC itself stored. ! has the low byte first on every CPU.
DEF FNword(P%)
IF low_first% THEN =!P%
=?P%<<24 OR P%?1<<16 OR P%?2<<8 OR P%?3
