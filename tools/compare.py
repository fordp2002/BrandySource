#!/usr/bin/env python3
"""compare.py - runs tests/compare.txt in four BASICs and compares what they do

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    compare.py [REPORT]

REPORT is where the differences are written, build/compare/report.txt if left out.

    basic4  BASIC IV in a Master 128's internal 65C102
    arm     Acorn's ARM BASIC V 1.00 in the ARM Evaluation System
    brandy  Our Brandy in the same ARM with multiply
    br68000 Our Brandy in our 68000

For each test it compares what is printed, and then the calls made to the BBC Micro. The tests of
BASIC V's own features are not for BASIC IV. Our two must do exactly the same. Last, ClockSp measures
the speed of each.
The Acorn software comes from Beebium's own library, and only build/ gets a copy.
"""

import concurrent.futures
import os
import re
import shutil
import sys

import make_adfs
import run_tests
import tube_trace
from beeb import BEEBIUM, BUILD, Beeb, free_port

ARM_BASIC_DISC = os.path.join(BEEBIUM, "../share/beebium/discs/library/acorn-aes-disc-3-basic-and-utilities-2.adl")
CLOCKSP = os.path.join(run_tests.BUILD, "../../working/MatrixBrandy/tests/ClockSp")
OUTPUT = os.path.join(run_tests.BUILD, "compare")
MACHINES = {
	"basic4": {"ours": False, "tube": "65c102"},
	"arm": {"ours": False, "tube": "aes", "prompt": "A*"},
	"brandy": {"cpu": "arm2"},
	"br68000": {"cpu": "m68k", "model": "68000", "clock": 8},
}
# Those whose speed is measured as well
ONLY_SPEED = {
	"br68000-16": {"cpu": "m68k", "model": "68000", "clock": 16},
	"br68010": {"cpu": "m68k", "model": "68010", "clock": 8},
	"br68020-8": {"cpu": "m68k", "model": "68020", "clock": 8},
	"br68020-16": {"cpu": "m68k", "model": "68020", "clock": 16},
	"br68030": {"cpu": "m68k", "model": "68030", "clock": 50},
	"br68882": {"cpu": "m68kfpu", "model": "68030", "clock": 50},
}
OURS = ("brandy", "br68000", "br68882")
# This prints PAGE, which comes after Brandy itself, and that is not the same size on both
MAY_DIFFER = {"HIMEM PAGE order"}
FIRST = 1000
STEP = 20
LONGEST_LINE = 230


def read_tests(path):
	"""Returns the sections of the file: lists of (name, lines), and the lines of the definitions."""
	sections = {}
	with open(path, encoding="ascii") as file:
		for line in file:
			line = line.rstrip("\n")
			if line.startswith("["):
				section = sections.setdefault(line[1:-1], [])
			elif line.startswith("\t"):
				section[-1][1].append(line[1:])
			elif line and not line.startswith("#"):
				if line[0].isdigit():
					section.append(line)
				else:
					name, statements = line.split(": ", 1)
					section.append((name, [statements]))
	return sections


def make_program(tests, definitions):
	"""Each test starts with "@number|". An error prints "!", its number and its message."""
	lines = [
		"10 T%=0",
		f'20 ON ERROR PRINT"!";ERR;" ";:REPORT:PRINT:T%=T%+1:GOTO({FIRST}+T%*{STEP})',
		f"30 GOTO {FIRST}",
	]
	for number, (name, statements) in enumerate(tests):
		at = FIRST + number * STEP
		if len(statements) > STEP - 2:
			raise SystemExit(f"{name}: too many lines")
		lines.append(f'{at} @%=&90A:PRINT"@{number}|";')
		lines += [f"{at + 1 + n} {statement}" for n, statement in enumerate(statements)]
		lines.append(f"{at + STEP - 1} T%=T%+1:GOTO({FIRST}+T%*{STEP})")
	lines.append(f'{FIRST + len(tests) * STEP} PRINT"@END|":END')
	lines += definitions
	for line in lines:
		if len(line) > LONGEST_LINE:
			raise SystemExit(f"This line is too long: {line}")
	return "\r".join(lines) + '\rPRINT "@";"READY"\r'


def arm_basic():
	"""ARM BASIC from Acorn's disc, an .adl file, which has the tracks of its two sides in turn."""
	with open(ARM_BASIC_DISC, "rb") as file:
		image = file.read()
	track = make_adfs.SECTORS_PER_TRACK * make_adfs.SECTOR
	sides = [b"".join(image[at:at + track] for at in range(side * track, len(image), 2 * track)) for side in (0, 1)]
	files = make_adfs.read_directory(b"".join(sides), make_adfs.ROOT)[1]
	return next(item.data for item in files if item.key() == b"AB")


def start(which, name, files):
	"""Starts a machine with these files on its hard disc, and BASIC running."""
	stem = os.path.join(OUTPUT, f"{which}-{name}")
	if os.path.exists(stem + ".dat"):
		os.remove(stem + ".dat")
	options = {**MACHINES, **ONLY_SPEED}[which]
	if "cpu" in options:
		files = files + [os.path.join(BUILD, options["cpu"], "BRANDY") + ",BRANDY,8000,8000"]
	elif which == "arm":
		with open(stem + ".ab", "wb") as file:
			file.write(arm_basic())
		files = files + [stem + ".ab,AB,1000,1000"]
	make_adfs.main([stem + ".dat"] + files)
	machine = stem + ".beebium-machine"
	shutil.copytree(run_tests.MASTER, machine, ignore=shutil.ignore_patterns("lock"), dirs_exist_ok=True)
	beeb = Beeb(free_port(), stem + ".dat", stem + ".log", machine=machine, **options)
	if "cpu" in options:
		beeb.start_brandy()
	elif which == "arm":
		beeb.type("AB")
		beeb.wait_for(lambda text: text.endswith("\n>"))
	return beeb


def run(which, program, name, count):
	"""Runs the program, and returns what each of its tests printed and called."""
	text = os.path.join(OUTPUT, f"{which}-{name}.txt")
	with open(text, "w", encoding="ascii", newline="") as file:
		file.write(program)
	beeb = start(which, name, [text + ",PROG"])
	try:
		beeb.type("*EXEC PROG")
		beeb.wait_for("@READY", 60)
		result = tube_trace.record(beeb.beeb, "RUN", lambda output: b"@END|" in output, by_key=which == "arm")
	finally:
		beeb.close()
	return split(result, count)


def speed(which):
	"""ClockSp's combined average: the speed in MHz of a BBC Micro as fast as this."""
	beeb = start(which, "speed", [CLOCKSP + ",CLOCKSP,FFFF0E00,FFFF802B"])
	try:
		beeb.type('CHAIN "CLOCKSP"')
		text = beeb.wait_for(lambda text: re.search(r"[Aa]verage.*?[\d.]+ *MHz", text, re.S), 100)
	finally:
		beeb.close()
	return re.search(r"[Aa]verage.*?([\d.]+) *MHz", text, re.S)[1]


def split(result, count):
	"""Cuts what was recorded into the tests: for each, what it printed and the calls it made."""
	output = bytes(result.output)
	starts = []
	at = 0
	for number in list(range(count)) + ["END"]:
		mark = f"@{number}|".encode()
		at = output.index(mark, at)
		starts.append((at, at + len(mark)))
		at += len(mark)
	parts = []
	for number in range(count):
		start, end = starts[number][1], starts[number + 1][0]
		calls = [call[1:] for call in result.calls if start <= call[0] <= end]
		parts.append((output[start:end], calls))
	return parts


def printed(output):
	"""What a test printed, without the order of CR and LF, which differs. An error's wording is apart."""
	text = output.decode("latin-1").replace("\n\r", "\n").replace("\r\n", "\n")
	wording = re.findall(r"!\d+ \n(.*)\n", text)
	return re.sub(r"(!\d+) \n.*\n", r"\1\n", text), wording


def made(calls):
	"""A test's calls as text, leaving out the clock and what each BASIC does about its own errors."""
	names = []
	for name, sent, received in calls:
		if name == "OSBYTE":
			x, a = sent[0], sent[-1]
			if a in (126, 208, 217, 218):
				continue
			names.append(f"OSBYTE {a}" + ("" if a == 134 else f",{x}"))
		elif name == "OSWORD":
			if sent[0] not in (1, 2):
				names.append(f"OSWORD {sent[0]}")
		elif name == "OSCLI":
			names.append("*" + sent.decode("latin-1").strip("*\r"))
		elif name in ("OSBGET", "OSBPUT", "OSGBPB", "OSARGS"):
			if name not in names[-1:]:
				names.append(name)
		else:
			names.append(name)
	return names


def compare(tests, results, report):
	"""Writes each difference to the report, and returns the number of tests of each kind."""
	counts = {"the same": 0, "the same but for an error's wording": 0, "different": 0, "calls the same": 0}
	for number, (name, statements) in enumerate(tests):
		outputs = {which: printed(parts[number][0]) for which, parts in results.items()}
		calls = {which: made(parts[number][1]) for which, parts in results.items()}
		texts = {text for text, wording in outputs.values()}
		wordings = {tuple(wording) for text, wording in outputs.values()}
		kind = "different" if len(texts) > 1 else "the same but for an error's wording" if len(wordings) > 1 else "the same"
		counts[kind] += 1
		same_calls = all(made == calls["brandy"] for made in calls.values())
		counts["calls the same"] += same_calls
		if kind == "the same" and same_calls:
			continue
		report.write(f"\n{name}\n")
		report.writelines(f"\t{statement}\n" for statement in statements)
		for which, (text, wording) in outputs.items():
			if kind != "the same":
				report.write(f"  {which:7} {text!r} {'; '.join(wording)}\n")
		for which, names in calls.items():
			if not same_calls:
				report.write(f"  {which:7} calls {', '.join(names) or 'nothing'}\n")
	return counts


def unlike_ours(tests, results, report):
	"""Returns in how many tests ours print anything different, or make different calls."""
	count = 0
	for number, (name, statements) in enumerate(tests):
		done = {which: (parts[number][0], made(parts[number][1])) for which, parts in results.items()}
		if any(this != done[OURS[0]] for this in done.values()) and name not in MAY_DIFFER:
			count += 1
			report.write(f"\n{name}: OURS DIFFER\n" + "".join(f"  {which:7} {this}\n" for which, this in done.items()))
	return count


def main(path=os.path.join(OUTPUT, "report.txt")):
	os.makedirs(OUTPUT, exist_ok=True)
	sections = read_tests(os.path.join(run_tests.TESTS, "compare.txt"))
	definitions = sections["defs"]
	parts = (
		("all", "BASIC IV's features", sections["all"], definitions, list(MACHINES)),
		("v", "BASIC V's features", sections["basic v"], definitions + sections["defs basic v"], ["arm", "brandy", "br68000"]),
	)
	unlike = 0
	with concurrent.futures.ThreadPoolExecutor(run_tests.AT_ONCE) as pool:
		running = {}
		for key, title, tests, lines, machines in parts:
			program = make_program(tests, lines)
			running[key] = {which: pool.submit(run, which, program, key, len(tests)) for which in dict.fromkeys((*machines, *OURS))}
		speeds = {which: pool.submit(speed, which) for which in (*MACHINES, *ONLY_SPEED)}
		with open(path, "w", encoding="utf-8") as report:
			for key, title, tests, lines, machines in parts:
				report.write(f"\n=== {title} ===\n")
				counts = compare(tests, {which: running[key][which].result() for which in machines}, report)
				summary = ", ".join(f"{count} {kind}" for kind, count in counts.items())
				print(f"{title}: {len(tests)} tests on {', '.join(machines)}: {summary}")
				unlike += unlike_ours(tests, {which: running[key][which].result() for which in OURS}, report)
		print("ClockSp: " + ", ".join(f"{which} {job.result()} MHz" for which, job in speeds.items()))
	print(f"The differences are in {os.path.relpath(path)}")
	if unlike:
		raise SystemExit(f"Brandy does {unlike} of the tests differently on our co-processors")
	print("Brandy does the same on our co-processors")


if __name__ == "__main__":
	main(*sys.argv[1:])
