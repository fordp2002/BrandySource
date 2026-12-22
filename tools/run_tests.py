#!/usr/bin/env python3
"""run_tests.py - runs the tests on the ARM in Beebium

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    run_tests.py [TEST ...]		(all of them if none is named)

Each test has a BBC Micro and a disc of its own, and several run at once. It needs the Python
package beebium, of the same version as the emulator ("make setup" installs it).
"""

import concurrent.futures
import os
import re
import socket
import sys
import time
import traceback

import make_adfs
from beeb import ROOT, Beeb, TimedOut

BUILD = os.path.join(ROOT, "build")
OUTPUT = os.path.join(BUILD, "test")
TESTS = os.path.join(ROOT, "tests")
AT_ONCE = max(1, min(6, (os.cpu_count() or 2) // 2))


def read(name):
	with open(os.path.join(TESTS, name), encoding="ascii") as file:
		return file.read()


def make_disc(path):
	files = [
		f"{BUILD}/BRANDY,BRANDY,8000,8000",
		f"{BUILD}/tests/arith,ARITH,8000,8000",
	]
	for name in sorted(os.listdir(TESTS)):
		stem, extension = os.path.splitext(name)
		if extension == ".bas":
			files.append(f"{TESTS}/{name},{stem.upper()}")
	make_adfs.main([path] + files)


def expect(what, got, wanted):
	if got != wanted:
		raise AssertionError(f"{what}: got\n{got}\nnot\n{wanted}")


def expect_in(what, got, wanted):
	if wanted not in got:
		raise AssertionError(f"{what}: got\n{got}\nwithout\n{wanted}")


def test_arith(beeb):
	"""The compiler's arithmetic and printf() give what they give on a PC."""
	beeb.type("ARITH")
	text = beeb.wait_for(lambda text: "printf" in text and text.endswith("*"))
	expect("arith", re.findall(r"^\S.* [0-9A-F]{8}$", text, re.M), read("arith.txt").splitlines())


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


def run_program(beeb, name):
	beeb.start_brandy()
	beeb.type(f'CHAIN "{name}"')
	text = beeb.wait_for(lambda text: re.search(r"^BAD \d+$", text, re.M), 40)
	expect_in(name, text, "BAD 0")
	return text


def test_files(beeb):
	"""files.bas: reading, writing, *SAVE, *LOAD and errors from the filing system."""
	expect_in("error", run_program(beeb, "FILES"), "214 Cannot find file 'NOTHERE'")


def test_machine(beeb):
	"""machine.bas: graphics, sound, time, keys and OS calls."""
	run_program(beeb, "MACHINE")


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


def test_quit(beeb):
	"""QUIT goes back to the ROM, and Brandy can be started again."""
	beeb.start_brandy()
	beeb.type("QUIT")
	beeb.wait_for(lambda text: text.endswith("\n*"))
	beeb.type("FX 0")
	expect_in("*FX 0", beeb.wait_for(lambda text: "OS 1.20" in text), "OS 1.20")
	beeb.type("BRANDY")
	beeb.wait_for(lambda text: text.count("bytes free") >= 2 or text.endswith("free\n\n>"))


def test_two_megabytes(beeb):
	"""Brandy uses what memory there is."""
	text = beeb.start_brandy()
	free = int(re.search(r"(\d+) bytes free", text).group(1))
	if not 1000000 < free < 2 * 1024 * 1024:
		raise AssertionError(f"{free} bytes free")
	beeb.command("DIM A%(200000):A%(200000)=5")
	expect("a large array", beeb.command("PRINT A%(200000)+A%(1)").split()[-1], "5")


MEMORY = {"two_megabytes": 2}


def free_port():
	with socket.socket() as sock:
		sock.bind(("127.0.0.1", 0))
		return sock.getsockname()[1]


def run(name):
	started = time.monotonic()
	try:
		disc = os.path.join(OUTPUT, name + ".adl")
		make_disc(disc)
		beeb = Beeb(free_port(), disc, os.path.join(OUTPUT, name + ".log"), MEMORY.get(name, 4))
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
	unknown = set(names) - set(every)
	if unknown:
		raise SystemExit(f"No such test: {', '.join(sorted(unknown))}. There are: {', '.join(every)}")
	os.makedirs(OUTPUT, exist_ok=True)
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
