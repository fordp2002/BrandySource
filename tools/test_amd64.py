#!/usr/bin/env python3
"""test_amd64.py - tests what is special about having the PC's own CPU as a co-processor

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    CPU=amd64 test_amd64.py

The CPU is not emulated, so nothing but the plug-in can stop it. These tests are of that, and of how much
work it gives the PC. The BBC runs at its true speed once the test begins.
"""

import concurrent.futures
import os
import re
import sys
import time

import run_tests

LEAST_FREE = 0.6	# When idle, this much of one of the PC's processors at least must be free


def work(beeb, seconds):
	"""How many of the PC's processors the emulator keeps busy."""
	def used():
		with open(f"/proc/{beeb.server.pid}/stat", encoding="ascii") as file:
			fields = file.read().rsplit(")", 1)[1].split()
		return (int(fields[11]) + int(fields[12])) / os.sysconf("SC_CLK_TCK")
	before, started = used(), time.monotonic()
	time.sleep(seconds)
	return (used() - before) / (time.monotonic() - started)


def press_break(beeb):
	"""BREAK resets the CPU, and the ROM starts again."""
	time.sleep(0.5)
	beeb.beeb.keyboard.press_break()
	beeb.wait_for(lambda text: "AMD64" in text and text.endswith("*"))


def test_break(beeb):
	"""BREAK ends an endless loop, in BASIC and in machine code without interrupts."""
	beeb.start_brandy()
	beeb.type("10 REPEAT:UNTIL FALSE")
	beeb.type("RUN")
	beeb.wait_for(lambda text: text.endswith("RUN"))
	press_break(beeb)
	beeb.start_brandy()
	beeb.type("DIM P% 9:?P%=&FA:P%?1=&EB:P%?2=&FE:CALL P%")	# CLI: JMP to itself
	beeb.wait_for(lambda text: text.endswith("P%"))
	press_break(beeb)
	beeb.start_brandy()
	run_tests.expect("after it", beeb.command("PRINT 6*7").split()[-1], "42")


def test_dead(beeb):
	"""BREAK also starts a CPU that has stopped itself, by an exception it had no means to handle."""
	beeb.start_brandy()
	# LIDT with a table of no length, which is after the code: UD2
	beeb.type("DIM P% 20:FOR I%=0 TO 20:P%?I%=0:NEXT:!P%=&021D010F:P%?7=&F:P%?8=&B:CALL P%")
	beeb.wait_for(lambda text: text.endswith("P%"))
	press_break(beeb)
	beeb.start_brandy()


def test_idle(beeb):
	"""Waiting for a key gives the PC little to do, and so does a program that waits."""
	busy = work(beeb, 3)
	beeb.start_brandy()
	busy = max(busy, work(beeb, 3))
	print(f"     idle: {busy:.2f} of a processor")
	run_tests.expect("little work", busy < 1 - LEAST_FREE + work_of_host(), True)


def work_of_host():
	"""The same for a BBC without a co-processor."""
	beeb = run_tests.start("idle-host", ours=False)
	try:
		beeb.beeb.system.set_speed_multiplier(1.0)
		result = work(beeb, 3)
	finally:
		beeb.close()
	print(f"     without the co-processor: {result:.2f}")
	return result


def test_close(beeb):
	"""The emulator ends at once, even when the CPU is in an endless loop."""
	beeb.start_brandy()
	beeb.type("REPEAT:UNTIL FALSE")
	beeb.wait_for(lambda text: text.endswith("FALSE"))
	time.sleep(0.5)
	started = time.monotonic()
	beeb.server.terminate()
	run_tests.expect("the server's result", beeb.server.wait(10), 0)
	run_tests.expect("soon", time.monotonic() - started < 5, True)


def test_time(beeb):
	"""TIME goes on as it should. Reading it uses the Tube all the time, for which the BBC waits, so when the
	PC is busy this takes longer than its 5 seconds."""
	beeb.start_brandy()
	beeb.type("10 REPEAT:UNTIL TIME>T%:PRINT TIME-T%")
	beeb.type("20 PRINT \"START\":T%=TIME+500:GOTO 10")
	beeb.type("GOTO 20")
	beeb.wait_for("\nSTART")
	started = time.monotonic()
	text = beeb.wait_for(lambda text: text.count("\nSTART") == 2)
	seconds = time.monotonic() - started
	print(f"     time: {seconds:.2f} s")
	if not 4.7 < seconds < 6.5 or not re.search(r"\n +[1-3]\nSTART", text):
		raise AssertionError(f"TIME: {seconds:.2f} s, not 5\n{text}")


def run(test):
	name = test.__name__.removeprefix("test_")
	beeb = run_tests.start(f"own-{os.getpid()}-{name}")
	try:
		beeb.beeb.system.set_speed_multiplier(1.0)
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
	with concurrent.futures.ThreadPoolExecutor(5) as pool:
		for good, result in pool.map(run, (test_break, test_dead, test_idle, test_close, test_time)):
			print(result, flush=True)
			failed += not good
	print(f"{failed} failed" if failed else "All passed")
	return 1 if failed else 0


if __name__ == "__main__":
	sys.exit(main())
