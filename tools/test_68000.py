#!/usr/bin/env python3
"""test_68000.py - tests the 68000 plug-in in Beebium, with its own small ROM

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    test_68000.py ROM LOG

ROM is beebium/tube-68000/test_rom.s, assembled. The plug-in's other test, test.cpp, looks closer at
the plug-in. This one is of what only Beebium can show: that it loads, is run, and can be debugged.
"""

import os
import sys
import time

from beeb import BEEBIUM, Beeb, free_port

TITLE = "68000 plug-in test"


def check(what, got, wanted):
	if got != wanted:
		raise SystemExit(f"FAILED {what}: {got!r}, not {wanted!r}")


def try_settings(rom, log, model, ram, clock, fpu=0):
	beeb = Beeb(free_port(), None, log, host="b", ours=False, tube=f"68000:rom={rom}:cpu={model}:ram={ram}:clock={clock}:fpu={fpu}", prompt="BASIC")
	try:
		check("title", TITLE in beeb.text(), True)
		beeb.type("HELLO")
		beeb.wait_for(lambda text: "IFMMP" in text)
		beeb.beeb.keyboard.press_break()
		beeb.wait_for(lambda text: "IFMMP" not in text and TITLE in text)
		beeb.type("AGAIN")
		beeb.wait_for(lambda text: "BHBJO" in text)

		with beeb.beeb.coprocessor() as cpu:
			debugger = cpu.debugger
			debugger.stop()
			stub = beeb.beeb._connection.coprocessor_debugger_stub
			from beebium.client._proto import debugger_pb2
			registers = {r.name: r.value for r in stub.GetCpuState(debugger_pb2.Empty()).registers}
			check("PC in the ROM", registers["PC"] >> 16, 0xFFFF)
			check("A5", registers["A5"], 0xFFFE0000)
			check("FPU's registers", ("FP0" in registers, "FPCR" in registers), (fpu != 0, fpu != 0))
			regions = {r.name: (r.base_address, r.size) for r in
				stub.GetMemoryRegions(debugger_pb2.GetMemoryRegionsRequest()).regions}
			top = 0xFFF80000 if model >= "68020" else 0xF80000 if ram == 16 else 0x380000
			check("regions", regions, {"ram": (0, ram << 20), "tube": (top + 0x60000, 8), "rom": (top + 0x70000, 0x4000)})
			language = stub.PeekMemory(debugger_pb2.PeekMemoryRequest(address=0x8000, length=0x4000)).data
			with open(os.path.join(BEEBIUM, "../share/beebium/roms/bbc-basic_2.rom"), "rb") as file:
				check("BASIC as the BBC sent it", language, file.read())
			before = debugger.cycle_count
			step = debugger.step(10)
			check("steps", step.instructions_executed, 10)
			check("time goes on", debugger.cycle_count > before, True)

			# How many of its own cycles it runs for each of the BBC's
			debugger.run()
			host = beeb.beeb.debugger
			host.stop()
			start = (host.cycle_count, debugger.cycle_count)
			host.run()
			began = time.monotonic()
			time.sleep(1)
			host.stop()
			taken = time.monotonic() - began
			cycles = (host.cycle_count - start[0], debugger.cycle_count - start[1])
			host.run()
			check("clock", abs(cycles[1] / cycles[0] - clock / 2) < 0.001, True)
			print(f"ok   {model}{' and 68882' if fpu else ''}, {ram} MB, {clock} MHz, at {cycles[0] / 2e6 / taken:.0f} times a BBC's speed")
	finally:
		beeb.close()


def try_too_fast(rom, log, model, clock):
	"""Beebium must refuse to start, and say why."""
	try:
		beeb = Beeb(free_port(), None, log, host="b", ours=False, tube=f"68000:rom={rom}:cpu={model}:clock={clock}", prompt="BASIC")
	except RuntimeError as error:
		check("reason", f"the fastest {model} was" in str(error), True)
		print(f"ok   {model} at {clock} MHz is refused")
	else:
		beeb.close()
		raise SystemExit(f"FAILED: a {model} ran at {clock} MHz")


def main(rom, log):
	for settings in (("68000", 1, 8), ("68000", 4, 8), ("68000", 4, 12.5), ("68000", 4, 20), ("68010", 4, 8), ("68010", 16, 16.67),
			("68020", 16, 16), ("68020", 4, 33.33), ("68030", 4, 50), ("68030", 16, 50, 68882)):
		try_settings(rom, log, *settings)
	try_too_fast(rom, log, "68000", 25)
	try_too_fast(rom, log, "68010", 20)


if __name__ == "__main__":
	main(sys.argv[1], sys.argv[2])
