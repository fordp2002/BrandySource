#!/usr/bin/env python3
"""test_pi.py - tests what is special about PiTubeDirect's Native ARM co-processor

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    CPU=pinative [MODEL=1|2] test_pi.py

PiTubeDirect's own supervisor is in charge of the Pi, not a ROM of ours, so these are of how Brandy lives with it.
"""

import concurrent.futures
import os
import re
import sys
import time

import run_tests


def press_break(beeb):
	"""BREAK starts the supervisor again, whatever the Pi was doing."""
	time.sleep(0.5)
	beeb.beeb.keyboard.press_break()
	beeb.wait_for(lambda text: "Native ARM" in text and text.endswith(run_tests.PROMPT))


def answer(beeb, expression):
	return beeb.command(f"PRINT {expression}").split()[-1]


def test_break(beeb):
	"""BREAK ends an endless loop, and machine code that stops the supervisor."""
	beeb.start_brandy()
	beeb.type("REPEAT:UNTIL FALSE")
	beeb.wait_for(lambda text: text.endswith("FALSE"))
	press_break(beeb)
	beeb.start_brandy()
	beeb.type("DIM P% 7:!P%=&E7F000F0:CALL P%")	# UDF
	beeb.wait_for(lambda text: text.endswith("P%"))
	press_break(beeb)
	beeb.start_brandy()
	run_tests.expect("after it", answer(beeb, "6*7"), "42")


def test_arm_basic(beeb):
	"""Brandy started from Acorn's ARM BASIC, which PiTubeDirect holds, and that after Brandy."""
	beeb.type("ARMBASIC")
	beeb.wait_for(lambda text: "ARM BBC BASIC" in text and text.endswith(">"))
	beeb.start_brandy()
	run_tests.expect_in("an error", beeb.command("*NOTHERE"), "Bad command")
	beeb.type("QUIT")
	beeb.wait_for(lambda text: text.endswith("\n" + run_tests.PROMPT))
	beeb.type("ARMBASIC")
	beeb.wait_for(lambda text: text.count("ARM BBC BASIC") >= 1 and text.endswith(">") and "QUIT" in text)
	run_tests.expect_in("ARM BASIC's own errors", beeb.command("*NOTHERE"), "Bad command")
	run_tests.expect("ARM BASIC", answer(beeb, "6*7"), "42")


def test_program(beeb):
	"""A program started from Brandy takes its place, and the supervisor has its prompt afterwards."""
	beeb.start_brandy()
	beeb.type("*CLIB")
	beeb.wait_for(lambda text: text.endswith("\n" + run_tests.PROMPT))
	beeb.start_brandy()


def test_late_error(beeb):
	"""The BBC can be late with an error from output, when the program is in no call. It is a BASIC error then.
	The program must be slow at the end, and not call the BBC. PiTubeDirect takes an error's bytes one by one while
	the program goes on, and a call then would be mixed up with them."""
	beeb.start_brandy()
	free = int(re.search(r"([0-9A-F]+) Sectors", beeb.command("*FREE"))[1], 16)
	beeb.command(f"*CREATE T {(free - 8) * 256:X}")	# All but 8 sectors of the disc
	beeb.type("10 ON ERROR GOTO 50")
	beeb.type("20 OSCLI \"SPOOL S\":FOR I%=1 TO 1900:VDU 42:NEXT")
	beeb.type("30 FOR I%=1 TO 600:VDU 42:FOR J%=1 TO 100000:NEXT:NEXT")
	beeb.type("40 PRINT \"NO ERROR\";I%:END")
	beeb.type("50 E%=ERR:OSCLI \"SPOOL\":CLS:PRINT \"GOT \";E%;\" \";REPORT$:END")
	beeb.type("RUN")
	text = beeb.wait_for(lambda text: re.search(r"(NO ERROR|GOT )\d.*\n>$", text, re.S))
	run_tests.expect_in("the error", text, "GOT 198 Disc full")
	run_tests.expect("after it", answer(beeb, "6*7"), "42")


def run(test):
	name = test.__name__.removeprefix("test_")
	beeb = run_tests.start(f"pi-{name}")
	try:
		test(beeb)
		return True, f"ok   {name}"
	except Exception as error:
		return False, f"FAIL {name}: {error!r}"
	finally:
		beeb.close()


def main():
	os.makedirs(run_tests.OUTPUT, exist_ok=True)
	run_tests.DISC_FILES.extend(run_tests.make_files())
	failed = 0
	with concurrent.futures.ThreadPoolExecutor(4) as pool:
		for good, result in pool.map(run, (test_break, test_arm_basic, test_program, test_late_error)):
			print(result, flush=True)
			failed += not good
	print(f"{failed} failed" if failed else "All passed")
	return 1 if failed else 0


if __name__ == "__main__":
	sys.exit(main())
