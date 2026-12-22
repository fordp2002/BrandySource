#!/usr/bin/env python3
"""test_pico2.py - tests BREAK on the emulated Raspberry Pi Pico 2 co-processor

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    CPU=pico2 test_pico2.py

Its Tube chip is software and runs on the same core as the program, so a reset is an interrupt that must end everything
else there, whatever that was doing.
"""

import concurrent.futures
import os
import sys
import time

import run_tests


def press_break(beeb, wait=0.5):
	"""BREAK starts the ROM again."""
	time.sleep(wait)
	beeb.beeb.keyboard.press_break()
	beeb.wait_for(lambda text: "Cortex-M33" in text and text.endswith("\n*"))


def check_brandy(beeb):
	beeb.start_brandy()
	run_tests.expect("after it", beeb.command("PRINT 6*7").split()[-1], "42")


def test_program(beeb):
	"""An endless loop in BASIC."""
	beeb.start_brandy()
	beeb.type("REPEAT:UNTIL FALSE")
	beeb.wait_for(lambda text: text.endswith("FALSE"))
	press_break(beeb)
	check_brandy(beeb)


def test_no_interrupts(beeb):
	"""An endless loop in machine code, with the client's interrupts off: MOVS R0,#&40; MSR BASEPRI,R0; B itself."""
	beeb.start_brandy()
	beeb.type("DIM P% 7:!P%=&F3802040:P%!4=&E7FE8811:CALL P%")
	beeb.wait_for(lambda text: text.endswith("P%"))
	press_break(beeb)
	check_brandy(beeb)


def test_output(beeb):
	"""The client in its interrupts most of the time."""
	beeb.start_brandy()
	beeb.type("REPEAT:VDU 65:A%=TIME:UNTIL FALSE")
	beeb.wait_for(lambda text: text.endswith("AAAA"))
	press_break(beeb)
	check_brandy(beeb)


def test_loading(beeb):
	"""At several moments in the loading of Brandy. This is from a floppy disc, as Beebium's hard disc can stop working when
	BREAK is pressed while it is in use, even on a Master with no co-processor."""
	for tenths in range(1, 15):
		beeb.type("DIR :4")
		beeb.wait_for(lambda text: text.endswith("\n*") and "DIR :4" in text)
		beeb.type("BRANDY")
		press_break(beeb, tenths / 10)
	check_brandy(beeb)


def run(test):
	name = test.__name__.removeprefix("test_")
	options = {}
	if test is test_loading:
		options["floppy"] = os.path.join(run_tests.OUTPUT, "break-loading.adl")
		run_tests.make_disc(options["floppy"])
	beeb = run_tests.start(f"break-{name}", **options)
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
		for good, result in pool.map(run, (test_program, test_no_interrupts, test_output, test_loading)):
			print(result, flush=True)
			failed += not good
	print(f"{failed} failed" if failed else "All passed")
	return 1 if failed else 0


if __name__ == "__main__":
	sys.exit(main())
