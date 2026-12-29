#!/usr/bin/env python3
"""run_tests.py - runs the tests on one of our co-processors in Beebium

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    run_tests.py [TEST ...]		(all of them if none is named)

Each test has a Master 128 (or a Model B) and a hard disc of its own, and several run at once. It
needs the Python package beebium, of the same version as the emulator ("make setup" installs it).
"""

import concurrent.futures
import hashlib
import os
import re
import shutil
import struct
import sys
import time
import traceback
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tests"))

import arrays
import graphics
import make_adfs
from beeb import BUILD, CPU, CPU_BUILD, MODEL, ROOT, Beeb, TimedOut, free_port

OUTPUT = os.path.join(CPU_BUILD, "test" if MODEL == {"m68kfpu": "68030", "pinative": "1"}.get(CPU, "68000") else f"test-{MODEL}")
TESTS = os.path.join(ROOT, "tests")
MASTER = os.path.join(BUILD, "master.beebium-machine")
# The byte order, the kind of CPU and the calling convention that a program's header has
HEADER = {"arm2": ("<", 40, 1), "m68k": (">", 4, 0), "m68kfpu": (">", 4, 0), "amd64": ("<", 62, 2), "pinative": ("<", 40, 0), "pico2": ("<", 40, 3), "ns32016": ("<", 97, 0), "ns32016soft": ("<", 97, 0)}[CPU]
# The least and the most memory it can have, in MB
MEMORY_SIZES = {"arm2": (2, 4), "m68k": (1, 16), "m68kfpu": (1, 16), "amd64": (4, 64), "pinative": (200, 200), "pico2": (0.5, 0.5), "ns32016": (1, 1), "ns32016soft": (1, 1)}[CPU]
PROMPT = "arm>*" if CPU == "pinative" else "*"		# The supervisor's
# The first Raspberry Pi and the Pico 2 take the smallest numbers as 0, so their results are in files of their own.
# But the Pico 2 does that only with doubles
FLUSH = "-flush" if (CPU == "pinative" and MODEL == "1") or CPU == "pico2" else ""
SINGLES = ("float ", "single ")		# The tests' names for the others
# Where files say that they load: programs, the test of the ROM's calls, and those that are not programs. A Pico 2's
# RAM is not at 0, but its ROM allows for that. The 32016 has only 1 MB
LOAD, LOAD_API, LOAD_OTHERS = {"pico2": ("4000", "40000", "60000"), "ns32016": ("8000", "80000", "60000"), "ns32016soft": ("8000", "80000", "60000")}.get(CPU, ("8000", "100000", "80000"))
BRANDY = not CPU.startswith("ns32016")		# It has only the C library
ARITHMETIC_TIME = 400 if CPU == "ns32016soft" else 100		# In seconds. Software for it is slow at 6 MHz
# The tests of that
LIBRARY_TESTS = ("arith", "api", "model_b_api", "floppy_api", "clib", "cstandard", "floppy_clib", "clibmath")
DISC_FILES = []		# Made once, as several tests make discs from them at the same time
FLOPPY_FILES = ("BRANDY", "api", "clib", "files.bas")
AT_ONCE = max(1, min(6, (os.cpu_count() or 2) // 2))


def read(name):
	with open(os.path.join(TESTS, name), encoding="ascii") as file:
		return file.read()


def read_results(name):
	"""What a test of arithmetic should print."""
	lines = read(f"{name}{FLUSH}.txt").splitlines()
	if CPU == "pico2":
		lines = [other if line.startswith(SINGLES) else line for line, other in zip(lines, read(f"{name}.txt").splitlines())]
	return lines


def make_files():
	"""Makes the files for the discs, and returns what make_adfs needs to be told about each."""
	files = [f"{CPU_BUILD}/BRANDY,BRANDY,{LOAD},{LOAD}", f"{CPU_BUILD}/BHELP"] if BRANDY else []
	files += [
		f"{CPU_BUILD}/tests/arith,ARITH,{LOAD},{LOAD}",
		f"{CPU_BUILD}/tests/api,API,{LOAD_API},{LOAD_API}",
		f"{CPU_BUILD}/tests/clib,CLIB,{LOAD},{LOAD}",
		f"{CPU_BUILD}/tests/clibmath,CLIBMATH,{LOAD},{LOAD}",
		f"{CPU_BUILD}/tests/cstandard,CSTANDARD,{LOAD},{LOAD}",
	]
	if os.path.exists(f"{CPU_BUILD}/tests/small"):
		files.append(f"{CPU_BUILD}/tests/small,SMALLMEM,{LOAD},{LOAD}")
	if os.path.exists(f"{CPU_BUILD}/tests/trap"):
		files.append(f"{CPU_BUILD}/tests/trap,TRAP,{LOAD},{LOAD}")
	for name in sorted(os.listdir(TESTS)):
		stem, extension = os.path.splitext(name)
		if extension == ".bas":
			files.append(f"{TESTS}/{name},{stem.upper()}")
	# Files that the ROM must refuse to enter: machine code for something else, and its own kind of
	# program but for another CPU, or needing a newer ROM
	order, machine, abi = HEADER
	for name, words in (
		("FOREIGN", (0x4C, 0, 0, 0, 0)),
		("WRONGCPU", (0, 0x72506F43, 1, 243, 0)),
		("TOONEW", (0, 0x72506F43, 9999, machine, abi)),
	):
		program = os.path.join(OUTPUT, name)
		with open(program, "wb") as file:
			file.write(struct.pack(order + "5I", *words))
		files.append(program + f",{name},{LOAD_OTHERS},{LOAD_OTHERS}")
	for name, chosen, brandy, end in (
		("GBRANDY", graphics.SCENES, True, "\n"),
		("GBASIC", graphics.SCENES, False, "\r"),
		("CBRANDY", graphics.ROM_CIRCLES, True, "\n"),
		("CBASIC", graphics.ROM_CIRCLES, False, "\r"),
	):
		text = os.path.join(OUTPUT, name)
		with open(text, "w", encoding="ascii", newline="") as file:
			file.write("".join(line + end for line in graphics.program(chosen, brandy)))
		files.append(text)
	text = os.path.join(OUTPUT, "ARRAYS")
	with open(text, "w", encoding="ascii", newline="") as file:
		file.write("".join(line + "\n" for line in arrays.program()))
	files.append(text)
	return files


def make_disc(path):
	if os.path.exists(path):
		os.remove(path)		# Or make_adfs would keep what the last test saved
	# There is no room on a floppy for everything, so those have only what their tests need
	files = [file for file in DISC_FILES if not path.endswith(".adl") or os.path.basename(file.split(",")[0]) in FLOPPY_FILES]
	make_adfs.main([path] + files)


def start(name, **options):
	"""Starts a machine with a hard disc of its own."""
	stem = os.path.join(OUTPUT, name)
	make_disc(stem + ".dat")
	if options.get("host") != "b":
		options["machine"] = stem + ".beebium-machine"
		shutil.copytree(MASTER, options["machine"], ignore=shutil.ignore_patterns("lock"), dirs_exist_ok=True)
	return Beeb(free_port(), stem + ".dat", stem + ".log", **options)


def expect(what, got, wanted):
	if got != wanted:
		raise AssertionError(f"{what}: got\n{got}\nnot\n{wanted}")


def expect_in(what, got, wanted):
	if wanted not in got:
		raise AssertionError(f"{what}: got\n{got}\nwithout\n{wanted}")


def test_arith(beeb):
	"""The compiler's arithmetic and printf() give what they give on a PC."""
	beeb.type("ARITH")
	text = beeb.wait_for(lambda text: "printf" in text and text.endswith("*"), ARITHMETIC_TIME)
	expect("arith", re.findall(r"^\S.* [0-9A-F]{8}$", text, re.M), read_results("arith"))


def test_api(beeb):
	"""api.c: the ROM's calls, their errors, and refusing programs that are not for it."""
	beeb.type("API HERE")
	expect_in("api", beeb.wait_for(lambda text: re.search(r"^BAD \d+$", text, re.M), 100), "BAD 0")
	if CPU in ("pinative", "ns32016", "ns32016soft"):
		return		# What has the prompt enters whatever it is given
	beeb.type("FOREIGN")
	beeb.wait_for("Not a program for this co-processor")
	beeb.type("TOONEW")
	beeb.wait_for("Program needs a newer co-processor ROM")
	beeb.start_brandy()


def test_model_b_api(beeb):
	"""api.c on a Model B."""
	test_api(beeb)


def test_floppy_api(beeb):
	"""api.c on a floppy disc, from which each byte comes with an interrupt."""
	beeb.type("DIR :4")
	test_api(beeb)


def test_clib(beeb):
	"""clib.c: the C library's strings, memory, conversions, files and so on."""
	beeb.type("CLIB")
	text = beeb.wait_for(lambda text: re.search(r"^BAD \d+$", text, re.M) and text.endswith("*"), 60)
	expect_in("clib", text, "BAD 0\n" + PROMPT)
	beeb.type('*RUN CLIB AGAIN "TWO WORDS" X')
	expect_in("clib again", beeb.wait_for(lambda text: re.search(r"^AGAIN \d+$", text, re.M)), "AGAIN 0")
	beeb.type("CLIB ABORT")
	beeb.wait_for("Program stopped: abort()\n" + PROMPT)


def test_cstandard(beeb):
	"""cstandard.c: what is in the C library for the standard's sake, the keyboard and the ways to stop."""
	beeb.type("CSTANDARD")
	text = beeb.wait_for(lambda text: re.search(r"^BAD \d+$", text, re.M) and text.endswith("*"), 60)
	expect_in("cstandard", text, "BAD 0\n" + PROMPT)
	expect_in("division by 0", text, f"DIVISIONS CAUGHT {2 if CPU in ('m68k', 'm68kfpu', 'amd64', 'ns32016', 'ns32016soft') else 0}\n")
	beeb.type("CSTANDARD KEYS")
	beeb.wait_for("Line? ".rstrip())
	beeb.type("HELLO THERE")
	beeb.wait_for(lambda text: "<HELLO THERE>" in text and "Numbers?" in text)
	beeb.type("42 -2.75")
	beeb.wait_for(lambda text: "-2.75>" in text and "Escape?" in text)
	beeb.escape()
	beeb.wait_for(lambda text: "SIGNAL 2" in text and "Again?" in text)
	beeb.type("Z")
	expect_in("keys", beeb.wait_for(lambda text: re.search(r"^KEYS \d+$", text, re.M)), "KEYS 0")
	beeb.type("CLS")
	beeb.type("CSTANDARD PRINT")
	text = beeb.wait_for(lambda text: "still on the screen" in text and text.endswith("*"))
	expect("what went to the file", "printed" in text or "called" in text, False)
	beeb.type("TYPE CPRINT")
	beeb.wait_for("printed\ncalled first\ncalled last")
	# The screen has 40 columns, so the message goes on on the next line
	beeb.type("CSTANDARD ASSERT")
	beeb.wait_for(lambda text: re.search(r"cstandard\.c, line \d+: not so: arg\n?c == 3\nProgram stopped: abort\(\)\n", text))
	beeb.type("CSTANDARD RAISE")
	beeb.wait_for("perror: File not found\n\nProgram stopped: SIGTERM\n")
	beeb.type("CSTANDARD DATE")
	text = beeb.wait_for(lambda text: re.search(r"DATE .*\d{4}\n", text))
	print("clock:", re.search(r"DATE .*", text)[0])


def test_floppy_clib(beeb):
	"""clib.c on a floppy disc."""
	beeb.type("DIR :4")
	test_clib(beeb)


def test_clibmath(beeb):
	"""The library's mathematical functions give what they give on a PC, to the last bit. An FPU's own
	functions are rounded better than the library's."""
	beeb.type("CLIBMATH")
	text = beeb.wait_for(lambda text: "parts" in text and text.endswith("*"), ARITHMETIC_TIME)
	expect("clibmath", re.findall(r"^\w+(?: [0-9A-F]{8}){2,3}$", text, re.M), read_results("clibmath-fpu" if CPU == "m68kfpu" else "clibmath"))


def test_without_fpu(beeb):
	"""A program that needs a floating point unit says so if there is none, and the ROM goes on."""
	for name in ("CLIB", "BRANDY"):
		beeb.type(name)
		beeb.wait_for(lambda text: "Needs a 68020 or 68030 with a 68882" in text and text.endswith("*"))
		beeb.type("HELP")
		beeb.wait_for(lambda text: "Needs a" not in text.split("HELP")[-1] and "HELP" in text)


def test_trap(beeb):
	"""trap.s: the calls by TRAP #12, on the 68000 only. It runs itself again at the end."""
	beeb.type("TRAP")
	text = beeb.wait_for(lambda text: "AGAIN" in text and text.endswith("*"))
	expect_in("trap", text, "ABCDEFGHI\n")
	expect_in("trap", text, "BAD 0")
	expect("after it", "ENDED" in text, False)


def test_maths(beeb):
	"""maths.bas prints what it prints in Matrix Brandy on a PC."""
	beeb.start_brandy()
	beeb.type('MODE 7:CHAIN "MATHS"')
	pages = read("maths.txt").split("--page--\n")
	shown = None
	for number, wanted in enumerate(pages):
		end = "END\n>" if number == len(pages) - 1 else "--page--"
		text = beeb.wait_for(lambda text: end in text and text != shown)
		shown = text
		beeb.key(" ")
		text = text.split("program\n")[-1].split("--page--")[0].removesuffix(">")
		# The screen is 40 characters wide, so only the characters themselves are compared
		expect(f"page {number + 1}", "".join(text.split()), "".join(wanted.split()))


def run_program(beeb, name, brandy="BRANDY"):
	beeb.start_brandy(brandy)
	beeb.type(f'CHAIN "{name}"')
	text = beeb.wait_for(lambda text: re.search(r"^BAD \d+$", text, re.M), 90)
	expect_in(name, text, "BAD 0")
	return text


def read_output(test, name):
	"""Returns a text file that a test's program has written to its disc, and keeps a copy."""
	with open(os.path.join(OUTPUT, test + ".dat"), "rb") as file:
		files = make_adfs.read_directory(file.read(), make_adfs.ROOT)[1]
	output = next(item.data for item in files if item.key() == name.encode("ascii")).decode("ascii")
	with open(os.path.join(OUTPUT, test + ".out"), "w", encoding="ascii") as file:
		file.write(output)
	return output


def test_files(beeb):
	"""files.bas: reading, writing, *SAVE, *LOAD and errors from the filing system."""
	expect_in("error", run_program(beeb, "FILES"), "214 Cannot find file 'NOTHERE'")


def test_numbers(beeb):
	"""numbers.bas: numbers of every size give what they gave before Brandy was made faster."""
	run_program(beeb, "NUMBERS")
	output = read_output("numbers", "NUMOUT")
	results = {}
	for line in output.splitlines():
		name, result = line.split(" ", 1)
		results.setdefault(name, []).append(result)
	summary = "".join(
		f"{name} {len(values)} {hashlib.md5(' '.join(values).encode()).hexdigest()}\n" for name, values in results.items()
	)
	expect("results of each kind, how many, and their MD5; all are in numbers.out", summary, read("numbers.txt"))


def test_fixes(beeb):
	"""fixes.bas: faults in Matrix Brandy that this project corrects."""
	run_program(beeb, "FIXES")


def test_assign(beeb):
	"""assign.bas: assignment operators, parameters, LOCAL, RETURN and parts of strings, for every kind of variable."""
	run_program(beeb, "ASSIGN")


def test_arrays(beeb):
	"""arrays.py: arithmetic on whole arrays, for every operator and pair of types."""
	beeb.start_brandy()
	beeb.type('CHAIN "ARRAYS"')
	beeb.wait_for("DONE", 90)
	expect("arrays", "\n".join(arrays.check(read_output("arrays", "ARROUT"))), "")


def test_machine(beeb):
	"""machine.bas: graphics, sound, time, keys and OS calls."""
	run_program(beeb, "MACHINE")


def test_call(beeb):
	"""call.bas: CALL and USR to machine code."""
	run_program(beeb, "CALL")


def test_model_b(beeb):
	"""machine.bas again on a Model B, which has fewer kinds of PLOT."""
	run_program(beeb, "MACHINE")


def test_floppy(beeb):
	"""files.bas on a floppy disc, which ADFS transfers another way."""
	beeb.type("DIR :4")
	run_program(beeb, "FILES")
	expect_in("*CAT", beeb.command("*CAT"), "Drive:4")


def test_disc(beeb):
	"""Large blocks go to the hard disc and come back, and making the disc again keeps other files."""
	expect_in("the first time", run_program(beeb, "DISC"), "Made")
	beeb.close()
	path = os.path.join(OUTPUT, "disc.dat")
	with open(path, "rb") as file:
		before = make_adfs.read_directory(file.read(), make_adfs.ROOT)[1]
	make_adfs.main([path, f"{CPU_BUILD}/BRANDY,BRANDY,{LOAD},{LOAD}"])
	with open(path, "rb") as file:
		after = make_adfs.read_directory(file.read(), make_adfs.ROOT)[1]
	expect("files kept", [item.key() for item in after], [item.key() for item in before])
	again = Beeb(free_port(), path, os.path.join(OUTPUT, "disc.log"), machine=os.path.join(OUTPUT, "disc.beebium-machine"))
	try:
		expect_in("the second time", run_program(again, "DISC"), "Found")
	finally:
		again.close()


def test_programs(beeb):
	"""Typing in, listing, saving, loading and running programs, and errors."""
	beeb.start_brandy()
	beeb.command("PRINT 2+2")
	for line in ("10 FOR I%=1 TO 3", "20 PRINT I%*I%", "30 NEXT"):
		beeb.type(line)
	expect("LIST", beeb.command("LIST").split("\n")[1:], ["   10FOR I%=1 TO 3", "   20PRINT I%*I%", "   30NEXT"])
	expect("RUN", beeb.command("RUN").split()[1:], ["1", "4", "9"])
	beeb.type('SAVE "SQUARES"')
	beeb.type("NEW")
	expect("LIST after NEW", beeb.command("LIST:PRINT 7").split()[-1], "7")
	beeb.type('LOAD "SQUARES"')
	expect_in("LIST after LOAD", beeb.command("LIST"), "   20PRINT I%*I%")
	expect("CHAIN", beeb.command('CHAIN "SQUARES"').split()[-3:], ["1", "4", "9"])
	expect_in("RENUMBER", beeb.command("RENUMBER 100,5:LIST"), "  105PRINT I%*I%")
	expect_in("error", beeb.command("PRINT 1/0"), "ivision by zero")
	expect_in("bad command", beeb.command("*NOSUCH"), "Bad command")
	expect_in("after errors", beeb.command('PRINT "STILL HERE"'), "\nSTILL HERE")


def test_help(beeb):
	"""HELP explains a keyword, from the file BHELP in this directory or the root."""
	beeb.start_brandy()
	with open(os.path.join(CPU_BUILD, "BHELP"), encoding="ascii", newline="") as file:
		entries = [entry.split("\r") for entry in file.read()[2:].rstrip("\r").split("\r* ")]
	# The first, the longest, one with a % and one with two names. There, words are split at column 40
	for keyword in ("ABS", "VDU", "DIM", "COLOR", "."):
		wanted = next(entry[1:] for entry in entries if f" {keyword} " in " " + entry[0])
		beeb.type("CLS")
		beeb.wait_for(lambda text: text == ">")
		beeb.type(f'HELP "{keyword}"')
		text = beeb.wait_for(lambda text: text.endswith("\n>"))
		expect_in(f'HELP "{keyword}"', re.sub(r"\s", "", text), re.sub(r"\s", "", "".join(wanted))[-200:])
	expect_in("unknown", beeb.command('HELP "FRED"'), "No help available for 'FRED'")
	beeb.command("*CDIR EMPTY")
	beeb.command("*DIR EMPTY")
	expect_in("in $", beeb.command('HELP "ABS"'), "magnitude")
	beeb.command("*DIR $")
	beeb.command("*RENAME BHELP HIDDEN")
	expect_in("no file", beeb.command('HELP "ABS"'), "is not here")
	beeb.type("HELP")
	beeb.wait_for(lambda text: text.endswith("\n>") and "keywords" in text)
	expect("after it", beeb.command("PRINT 6*7").split()[-1], "42")


def test_recursion(beeb):
	"""Too much recursion is an error, and Brandy still works after it."""
	beeb.start_brandy()
	beeb.type("10 PRINT FNDEEP(1)")
	beeb.type("20 DEF FNDEEP(N%):=FNDEEP(N%+1)+1")
	beeb.type("RUN")
	beeb.wait_for(lambda text: "FNDEEP was called" in text and text.endswith("\n>"), 40)
	expect("after it", beeb.command("PRINT 6*7").split()[-1], "42")


def test_escape(beeb):
	"""Escape stops a program, INPUT, INKEY and a listing, and can be trapped."""
	beeb.start_brandy()
	beeb.type("10 REPEAT:UNTIL FALSE")
	beeb.type("RUN")
	time.sleep(0.5)
	beeb.escape()
	beeb.wait_for(lambda text: "Escape" in text and text.endswith("\n>"))
	for line in ('10 INPUT A$', "10 A%=INKEY(30000)", "10 A$=GET$", "10 WAIT 30000"):
		beeb.type(line)
		beeb.type("CLS")
		beeb.wait_for(lambda text: text == ">")
		beeb.type("RUN")
		time.sleep(0.5)
		beeb.escape()
		try:
			beeb.wait_for(lambda text: "Escape" in text and text.endswith("\n>"), 10)
		except TimedOut as error:
			raise AssertionError(f"Escape in {line}:\n{error}") from None
	beeb.type('10 ON ERROR PRINT "TRAPPED ";ERR:END')
	beeb.type("20 REPEAT:UNTIL FALSE")
	beeb.type("CLS")
	beeb.type("RUN")
	time.sleep(0.5)
	beeb.escape()
	expect_in("ON ERROR", beeb.wait_for(lambda text: "TRAPPED 17" in text), "TRAPPED 17")
	expect("after it", beeb.command("PRINT 6*7").split()[-1], "42")


def test_errors(beeb):
	"""Neither Brandy nor the supervisor keeps some memory for each error that a program traps."""
	beeb.start_brandy()
	beeb.type("10 ON ERROR N%+=1:GOTO 20")
	beeb.type("20 IF N%<300 THEN OSCLI \"NOTHERE\"")
	beeb.type("30 PRINT \"DONE \";N%:END")
	expect_in("errors", beeb.command("RUN", 60), "\nDONE 300")


def test_quit(beeb):
	"""QUIT goes back to the supervisor, and Brandy can be started again."""
	beeb.start_brandy()
	beeb.type("QUIT")
	beeb.wait_for(lambda text: text.endswith("\n" + PROMPT))
	beeb.type("FX 0")
	expect_in("*FX 0", beeb.wait_for(lambda text: "OS 3.20" in text), "OS 3.20")
	beeb.type("BRANDY")
	beeb.wait_for(lambda text: text.count("bytes free") >= 2 or text.endswith("free\n\n>"))


def check_memory(beeb, megabytes):
	text = beeb.start_brandy()
	free = int(re.search(r"(\d+) bytes free", text).group(1))
	size = megabytes * 1024 * 1024
	if not size * 0.5 < free < size:
		raise AssertionError(f"{free} bytes free of {megabytes} MB")
	last = free // 5		# Of 4 bytes each, so most of it
	beeb.command(f"DIM A%({last}):A%({last})=5")
	expect("a large array", beeb.command(f"PRINT A%({last})+A%(1)").split()[-1], "5")


def test_least_memory(beeb):
	"""Brandy uses what memory there is, with the least that this CPU can have."""
	check_memory(beeb, MEMORY_SIZES[0])


def test_small_memory(beeb):
	"""small.bas: Brandy with only 512 KB. Programs are left at least what the Pico 2 needs, less the larger code."""
	text = run_program(beeb, "SMALL", "SMALLMEM")
	free = int(re.search(r"^FREE (\d+)$", text, re.M).group(1))
	size = 480 * 1024 - os.path.getsize(f"{CPU_BUILD}/BRANDY")
	if free < size - 112 * 1024:
		raise AssertionError(f"Brandy takes {size - free} bytes besides its code")


def test_most_memory(beeb):
	"""And with the most."""
	check_memory(beeb, MEMORY_SIZES[1])


def save_png(path, picture):
	width, height, pixels = picture
	rows = b"".join(
		b"\0" + b"".join(pixels[at + 2:at - 1 if at else None:-1] for at in range(y * width * 4, (y + 1) * width * 4, 4))
		for y in range(height))

	def chunk(kind, data):
		return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

	with open(path, "wb") as file:
		file.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
			+ chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def scenes(beeb, count):
	"""Yields each scene's picture, or the error message in place of it."""
	for number in range(1, count + 1):
		give_up = time.monotonic() + 30
		while beeb.flag() & 127 != number:
			if time.monotonic() > give_up:
				raise TimedOut(f"scene {number}\n{beeb.text()}")
			time.sleep(0.01)
		picture = beeb.picture()
		yield (beeb.text() if beeb.flag() & graphics.ERROR_FLAG else None), picture
		beeb.key(" ")


def test_graphics(beeb):
	"""Each graphics statement draws what BASIC IV's PLOT and VDU draw on a Master 128."""
	compare_graphics(beeb, "graphics")


def test_model_b_graphics(beeb):
	"""A Model B with the Graphics Extension ROM draws the same, but for the edges of some circles."""
	compare_graphics(beeb, "model_b_graphics", different=graphics.ROM_CIRCLES)


def test_model_b_circles(beeb):
	"""Those circles are what BASIC II draws on a Model B with the same ROM."""
	compare_graphics(beeb, "model_b_circles", "C", graphics.ROM_CIRCLES, host="b", gxr=True)


def compare_graphics(beeb, test, letter="G", chosen=graphics.SCENES, different=(), **options):
	"""Compares Brandy's pictures with those of BASIC on another machine, which has the options given."""
	basic = start(test + "-basic", ours=False, **options)
	try:
		beeb.start_brandy()
		beeb.type(f'CHAIN "{letter}BRANDY"')
		basic.type(f"*EXEC {letter}BASIC")
		basic.wait_for(lambda text: "MODE 7:END\n>" in text)
		basic.type("RUN")
		problems = []
		for scene, (error, ours), (basic_error, theirs) in zip(
				chosen, scenes(beeb, len(chosen)), scenes(basic, len(chosen))):
			name = scene[0]
			if basic_error:
				problems.append(f"{name}: BASIC says {basic_error}")
			elif error:
				problems.append(f"{name}: {error}")
			elif ours != theirs and scene not in different:
				path = os.path.join(OUTPUT, test + "-" + re.sub(r"\W+", "-", name))
				save_png(path + "-brandy.png", ours)
				save_png(path + "-basic.png", theirs)
				differ = sum(a != b for a, b in zip(memoryview(ours[2]).cast("I"), memoryview(theirs[2]).cast("I")))
				problems.append(f"{name}: {differ} pixels differ; see {path}-*.png")
			if KEEP_PICTURES:
				save_png(os.path.join(OUTPUT, test + "-scene-" + re.sub(r"\W+", "-", name) + ".png"), ours)
		beeb.key(" ")
		beeb.wait_for(lambda text: text == ">")
		refused = beeb.command("MODE 640,256,4")
		if "ode" not in refused.split("\n", 1)[-1]:
			problems.append(f"MODE 640,256,4 should be refused: {refused}")
		for statement, flashes in (("OFF", False), ("ON", True)):
			beeb.command(f"{statement}:PRINT")
			if (len({beeb.picture()[2] for _ in range(12)}) > 1) != flashes:
				problems.append(f"{statement}: the cursor is wrong")
		if problems:
			raise AssertionError(f"{len(problems)} of {len(chosen)} scenes are wrong\n" + "\n".join(problems))
	finally:
		basic.close()


KEEP_PICTURES = "KEEP_PICTURES" in os.environ
OPTIONS = {
	"least_memory": {"memory": MEMORY_SIZES[0]},
	"most_memory": {"memory": MEMORY_SIZES[1]},
	"without_fpu": {"fpu": False},
	"model_b": {"host": "b"},
	"model_b_api": {"host": "b"},
	"model_b_graphics": {"host": "b", "gxr": True},
	"model_b_circles": {"host": "b", "gxr": True},
	"floppy": {"floppy": os.path.join(OUTPUT, "floppy.adl")},
	"floppy_clib": {"floppy": os.path.join(OUTPUT, "floppy_clib.adl")},
	"floppy_api": {"floppy": os.path.join(OUTPUT, "floppy_api.adl")},
}


def run(name):
	started = time.monotonic()
	try:
		options = OPTIONS.get(name, {})
		if "floppy" in options:
			make_disc(options["floppy"])
		beeb = start(name, **options)
		try:
			globals()["test_" + name](beeb)
		finally:
			beeb.close()
		problem = None
	except AssertionError as error:
		problem = str(error)
	except TimedOut as error:
		where = traceback.extract_tb(error.__traceback__)
		line = [frame for frame in where if frame.name.startswith("test_") or frame.name == "run_program"]
		problem = f"timed out at {line[-1].line if line else 'the start'}, with this on the screen:\n{error}"
	except Exception:
		problem = traceback.format_exc()
	return name, problem, time.monotonic() - started


def main(names):
	every = [name[5:] for name in globals() if name.startswith("test_")]
	if CPU not in ("m68k", "m68kfpu"):
		every.remove("trap")
	if MEMORY_SIZES[0] == MEMORY_SIZES[1]:
		every.remove("least_memory")
	if CPU == "pinative":
		every.remove("small_memory")
	if CPU != "m68kfpu":
		every.remove("without_fpu")
	if not BRANDY:
		every = [name for name in every if name in LIBRARY_TESTS]
	unknown = set(names) - set(every)
	if unknown:
		raise SystemExit(f"No such test: {', '.join(sorted(unknown))}. There are: {', '.join(every)}")
	os.makedirs(OUTPUT, exist_ok=True)
	DISC_FILES.extend(make_files())
	failed = 0
	with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
		for name, problem, seconds in pool.map(run, names or every):
			print(f"{'FAIL' if problem else 'ok  '} {name} ({seconds:.0f} s)", flush=True)
			if problem:
				failed += 1
				print("     " + problem.replace("\n", "\n     "))
	print(f"{failed} failed" if failed else "All passed")
	return 1 if failed else 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
