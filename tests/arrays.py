"""arrays.py - arithmetic on whole arrays, for every operator and pair of types

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

program() makes a BASIC program that writes a line of results for each case to the file ARROUT.
check() compares them with what is worked out here, in exact arithmetic where it can be.
"""

import math
from fractions import Fraction

LEFT = {"&": (200, 3, 7, 1), "%": (20, -7, 300, 4), "%%": (9, -70000000000, 3, 5), "": (2.5, -3.25, 1000, 8)}
RIGHT = {"&": (3, 2, 5, 7), "%": (3, 2, -5, 7), "%%": (3, 2, -5, 7), "": (3, 2, -5, 7)}
NUMBERS = {"3": 3, "n&": 3, "n%%": 3, "2.5": 2.5}
OPERATORS = ("+", "-", "*", "/", " DIV ", " MOD ")
ASSIGNMENTS = ("+", "-", " DIV", " MOD", " AND", " OR", " EOR", "^")

# Statements, the array to show afterwards, and its contents or the number of the error
OTHERS = (
	# Intermediate results, on either side and of each size
	("c()=l%()+r%()+l%()", "c()", (43, -12, 595, 15)),
	("c%()=l%()+r%()+l%()*2", "c%()", (63, -19, 895, 19)),
	("c()=l()+(r()*2)", "c()", (8.5, 0.75, 990, 22)),
	("c()=(l()+r())*(l()-r())", "c()", (-2.75, 6.5625, 999975, 15)),
	("c()=l&()+(r%()*0.5)", "c()", (201.5, 4, 4.5, 4.5)),
	("c()=(l&()+1)*(r()+0.5)-l%%()", "c()", (694.5, 70000000010, -39, 10)),
	("c()=(l&() DIV 2)/(r%%()+1)", "c()", (25, 1 / 3, -0.75, 0)),
	("c()=1-(2-(3-(4-r%())))", "c()", (1, 0, -7, 5)),
	("c()=l%%()+(l&()+(l%()+(l()+1)))", "c()", (232.5, -70000000006.25, 1311, 19)),
	("c%()+=r%()*2", "c%()", (7, 5, -9, 15)),
	("c&()+=r%()+l&()", "c&()", (204, 6, 3, 9)),
	("l()=l()", "l()", LEFT[""]),
	("l()+=l()", "l()", (5, -6.5, 2000, 16)),
	("l%()=l%()*l%()-l%()", "l%()", (380, 56, 89700, 12)),
	# Numbers in a list
	("c%()=5,6.9,-7.9", "c%()", (5, 6, -7, 1)),
	("c&()=300,2", "c&()", (44, 2, 1, 1)),
	("c()=1.5,2,n%%,n&", "c()", (1.5, 2, 3, 3)),
	("c%%()=1,2,3,4,5", "", 15),
	("c%()=1,l%()", "", 6),
	("c%()=1,l$()", "", 6),
	# Conversion
	("c%()=l()", "c%()", (2, -3, 1000, 8)),
	("c&()=l%()", "c&()", (20, 249, 44, 4)),
	("c%%()=l()", "c%%()", (2, -3, 1000, 8)),
	("c%()=l%%()", "", 20),
	("c%()=7E9", "", 20),
	("c%%()=1E30", "", 20),
	("c()=7E9", "c()", (7e9,) * 4),
	("LET c%()=l%()", "c%()", LEFT["%"]),
	# The limits of the types
	("c%()=&7FFFFFFF:c%()=c%()+1", "c%()", (-(2 ** 31),) * 4),
	("c%()=&80000000:c%()-=1", "c%()", (2 ** 31 - 1,) * 4),
	("c%()=&7FFFFFFF:c()=c%()+n%%", "c()", (2 ** 31 + 2,) * 4),
	("c%()=&7FFFFFFF:c()=c%()+0.5", "c()", (2 ** 31 - 0.5,) * 4),
	("c%()=65536:c%()=c%()*c%()", "", 20),
	("c%()=65536:c()=c%()*n%%", "c()", (196608,) * 4),
	("c%()=&80000000:c%()=c%() MOD -1", "c%()", (0,) * 4),
	("c%()=&80000000:c()=c%()/-1", "c()", (2 ** 31,) * 4),
	("c%()+=7E9", "", 20),
	("c%()+=l%%()", "", 20),
	("c%%()=4E18:c%%()=c%%()*n%%", "", 20),
	("c()=1E300:c()=c()*c()", "", 20),
	("c()=1E300:c()^=2", "", 20),
	# Division by zero
	("c()=l()/0", "", 18),
	("c()=0/r():c()=r()/c()", "", 18),
	("c%()=l%() DIV 0", "", 18),
	("c%()=l%() MOD 0", "", 18),
	("c%()=0:c%%()=5 MOD c%()", "", 18),
	("c&() MOD=0", "", 18),
	# Operands that do not fit together
	("c()=l()+m()", "", 6),
	("c()=m()", "", 6),
	("c()+=m()", "", 6),
	("c()=l()+t()", "", 6),
	("c()=l()+l$()", "", 6),
	("c()=l()+\"A\"", "", 6),
	("c()=\"A\"+l()", "", 6),
	("c()=\"A\"", "", 6),
	("c()+=\"A\"", "", 6),
	("c%()=l$()", "", 6),
	("c%()-=l$()", "", 6),
	("c()=l()^2", "", 6),
	("c()=(l()+1)=2", "", 6),
	# More dimensions
	("t()=2:t(1,1)=5:t()=t()*3+t():c()=t(0,0),t(0,1),t(1,0),t(1,1)", "c()", (8, 8, 8, 20)),
	# Strings
	("c$()=l$()+r$()", "c$()", ("A1", "BB", "3", "DDD4")),
	("c$()=l$()+\"x\"", "c$()", ("Ax", "BBx", "x", "DDDx")),
	("c$()=\"x\"+l$()", "c$()", ("xA", "xBB", "x", "xDDD")),
	("c$()=l$()+\"\"", "c$()", ("A", "BB", "", "DDD")),
	("c$()=\"\"+l$()", "c$()", ("A", "BB", "", "DDD")),
	("c$()=l$()+\"x\"+\"y\"", "c$()", ("Axy", "BBxy", "xy", "DDDxy")),
	("c$()=l$()+(r$()+\"z\")", "c$()", ("A1z", "BBz", "3z", "DDD4z")),
	("c$()=(l$()+\"-\")+(\"+\"+r$())", "c$()", ("A-+1", "BB-+", "-+3", "DDD-+4")),
	("c$()=STR$(n%%)+l$()+CHR$(65)", "c$()", ("3AA", "3BBA", "3A", "3DDDA")),
	("l$()=l$()+l$()", "l$()", ("AA", "BBBB", "", "DDDDDD")),
	("l$()+=l$()", "l$()", ("AA", "BBBB", "", "DDDDDD")),
	("c$()=l$()+m$()", "", 6),
	("c$()=l$()+1", "", 6),
	("c$()=1+l$()", "", 6),
	("c$()=l$()+l()", "", 6),
	("c$()=STRING$(40000,\"A\"):c$()=c$()+c$()", "", 19),
	# None of these leaves anything on BASIC's stack
	("PROCk:c()=K%", "c()", (0, 0, 0, 0)),
	# 300 rounds would run out of memory if strings were lost
	("FOR I%=1 TO 300:c$()=(l$()+STRING$(4000,\"A\"))+(\"B\"+r$()):NEXT:c()=LEN(c$(0)),LEN(c$(1)),LEN(c$(2)),LEN(c$(3))", "c()", (4003, 4003, 4002, 4005)),
)

START = """10 REM Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026
20 REM Licence: GPL-3.0
30 F%=OPENOUT("ARROUT"):@%=&1100
40 n&=3:n%=3:n%%=3
50 DIM l&(3),l%(3),l%%(3),l(3),l$(3),L&(3),L%(3),L%%(3),L(3),L$(3)
60 DIM r&(3),r%(3),r%%(3),r(3),r$(3),c&(3),c%(3),c%%(3),c(3),c$(3)
70 DIM m(4),m$(4),t(1,1),b&(999),b%(999),b(999)
80 L$()="A","BB","","DDD":r$()="1","","3","4"
"""
END = """CLOSE#F%:PRINT "DONE"
END
DEF PROCs:l&()=L&():l%()=L%():l%%()=L%%():l()=L():l$()=L$():c&()=1:c%()=1:c%%()=1:c()=1:c$()="":ENDPROC
DEF PROCk:DIM P% LOCAL -1:DIM Q% LOCAL -1:b()=b()*2+b%():b%()+=b()*0+b&():b()=b()+(b%()+(b()*0+1)):b()=b()*0+b&()+(b%()*n%%+(b()*0+1)):c$()=l$()+(r$()+"x")+"y":DIM R% LOCAL -1:K%=(P%-Q%)-(Q%-R%):ENDPROC
DEF PROCn(a,b,c,d):BPUT#F%,STR$(a)+" "+STR$(b)+" "+STR$(c)+" "+STR$(d):ENDPROC
DEF PROCt(a$,b$,c$,d$):BPUT#F%,a$+" "+b$+" "+c$+" "+d$:ENDPROC
"""


def whole(value):
	return int(value)		# Towards 0, as BASIC does


def divide(left, right):
	quotient = abs(left) // abs(right)
	return quotient if (left < 0) == (right < 0) else -quotient


def work_out(operator, left, right):
	"""The result for one element of an expression."""
	left, right = Fraction(left), Fraction(right)
	if operator in ("+", "-", "*", "/"):
		return {"+": left + right, "-": left - right, "*": left * right, "/": left / right}[operator]
	left, right = whole(left), whole(right)
	return divide(left, right) if operator == " DIV " else left - right * divide(left, right)


def assign(kind, operator, left, right):
	"""What an element of this kind has after <left> <operator>= <right>, or None if it is out of range."""
	if operator == "^":
		if left < 0 and right != whole(right):
			return None
		result = Fraction(left) ** whole(right) if right == whole(right) else Fraction(math.pow(left, right))
	elif kind == "" and operator in ("+", "-"):
		result = Fraction(left) + Fraction(right) * (1 if operator == "+" else -1)
	else:
		left, right = whole(left), whole(right)
		result = {
			"+": left + right, "-": left - right, " DIV": divide(left, right), " MOD": left - right * divide(left, right),
			" AND": left & right, " OR": left | right, " EOR": left ^ right,
		}[operator]
	if kind == "":
		return result
	result = whole(result)
	if kind == "&":
		return result % 256
	limit = 2 ** (31 if kind == "%" else 63)
	return result if -limit <= result < limit else None


def cases():
	"""Each statement, the array to show after it, and its contents or the number of an error."""
	for operator in OPERATORS:
		for kind, values in LEFT.items():
			for other, others in RIGHT.items():
				yield (f"c()=l{kind}(){operator}r{other}()", "c()", [work_out(operator, *pair) for pair in zip(values, others)])
			for number, value in NUMBERS.items():
				yield (f"c()=l{kind}(){operator}{number}", "c()", [work_out(operator, element, value) for element in values])
				yield (f"c()={number}{operator}r{kind}()", "c()", [work_out(operator, value, element) for element in RIGHT[kind]])
	for operator in ASSIGNMENTS:
		for kind, values in LEFT.items():
			for name, others in [(f"r{other}()", others) for other, others in RIGHT.items()] + [(name, (value,) * 4) for name, value in NUMBERS.items()]:
				wanted = [assign(kind, operator, *pair) for pair in zip(values, others)]
				yield (f"l{kind}(){operator}={name}", f"l{kind}()", 20 if None in wanted else wanted)
	yield from OTHERS


def program():
	lines = START.splitlines()
	for letter, arrays in (("L", LEFT), ("r", RIGHT)):
		for kind, values in arrays.items():
			lines.append(f"{len(lines) * 10 + 10} {letter}{kind}()=" + ",".join(map(str, values)))
	for statement, array, _ in cases():
		number = len(lines) * 10 + 10
		array = array or "c()"
		elements = ",".join(array.replace("()", f"({index})") for index in range(4))
		lines.append(f"{number} ON ERROR BPUT#F%,\"ERR \"+STR$(ERR):GOTO {number + 20}")
		lines.append(f"{number + 10} PROCs:{statement}:PROC{'t' if '$' in array else 'n'}({elements})")
	lines.append(f"{len(lines) * 10 + 10} ON ERROR OFF")
	for line in END.splitlines():
		lines.append(f"{len(lines) * 10 + 10} {line}")
	return lines


def matches(got, wanted):
	if isinstance(wanted, int):
		return got == f"ERR {wanted}"
	if isinstance(wanted[0], str):
		return got == " ".join(wanted)
	try:
		values = [float(value) for value in got.split()]
	except ValueError:
		return False
	return len(values) == 4 and all(math.isclose(value, result, rel_tol=1e-14) for value, result in zip(values, wanted))


def check(output):
	"""Returns a line for each case that is wrong."""
	lines = output.split("\n")
	wrong = []
	for index, (statement, _, wanted) in enumerate(cases()):
		got = lines[index] if index < len(lines) else "nothing"
		if not matches(got, wanted):
			wanted = f"ERR {wanted}" if isinstance(wanted, int) else " ".join(str(float(value)) if not isinstance(value, str) else value for value in wanted)
			wrong.append(f"{statement}: got {got}, not {wanted}")
	return wrong
