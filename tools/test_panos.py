#!/usr/bin/env python3
"""test_panos.py - types commands at Panos on one of our co-processors in Beebium, and checks what they print

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
Licence: GPL-3.0

    test_panos.py [TEST ...]		(all of them if none is named)

"make panos" makes the program and the file of messages first. Each test has a BBC and a disc of its own, and several
run at once. What a command prints must match a regular expression, with the ends of lines taken as spaces.
"""

import concurrent.futures
import glob
import os
import re
import shutil
import sys
import time
import traceback

import make_adfs
from beeb import BUILD, CPU, CPU_BUILD, Beeb, TimedOut, free_port

OUTPUT = os.path.join(CPU_BUILD, "test-panos")
MASTER = os.path.join(BUILD, "master.beebium-machine")
PROMPT = "arm>*" if CPU == "pinative" else "*"		# The supervisor's
LOAD = "4000" if CPU == "pico2" else "8000"
DATE = r"20\d\d-\d\d-\d\d \d\d:\d\d"
SMALLEST = {"amd64": 4, "arm2": 2, "m68k": 1, "m68kfpu": 1, "ns32016": 0.5, "ns32016soft": 0.5}		# Memory in MB
CRASH = "Undefined instruction" if CPU in ("arm2", "pico2") else "Divide by zero"		# What "tester crash" gives
PROGRAM = "0*[4-9A-F][0-9A-F]{3}" if CPU == "pico2" else "0*[89A-F][0-9A-F]{3}"		# Its addresses, of 24 bits
# What cannot be tried. 1/0 is no exception on an ARM, and PiTubeDirect stops at those that are.
# On a real Pico 2 it is one, but not in the emulator. A program there leaves too little memory to run another.
LEFT_OUT = {"arm2": "crash", "pico2": "crash|tester nested|cat open-txt", "pinative": ".*crash|tester handled"}.get(CPU, "$")
AT_ONCE = max(1, min(4, (os.cpu_count() or 2) // 2))

LONG_TEXT = "".join(f"This is line {n} of a long text\n" for n in range(5000))
COMMAND_FILE = "$ .key From/A,Count/C[2] LOUD/S\n$ .echo <from>: <count> <loud>\n"


class Panos(Beeb):
	def __init__(self, name, **options):
		stem = os.path.join(OUTPUT, name)
		files = [f"{CPU_BUILD}/panos/PANOS,PANOS,{LOAD},{LOAD}", f"{CPU_BUILD}/panos/PERROR,!PError"]
		files += [f"{CPU_BUILD}/tests/panos.rif,{file},{LOAD},{LOAD}" for file in ("_rif.TESTER", "ALONE")]
		for path in glob.glob(f"{CPU_BUILD}/tests/steps/*.rif") if name == "steps" else ():
			files.append(f"{path},_rif.{os.path.basename(path)[:-4].upper()},{LOAD},{LOAD}")
		for file, text in (("LONG", LONG_TEXT), ("_cmd.JOB", COMMAND_FILE)):
			path = f"{stem}-{file}"
			with open(path, "w", encoding="ascii", newline="") as output:
				output.write(text)
			files.append(f"{path},{file}")
		if os.path.exists(stem + ".dat"):
			os.remove(stem + ".dat")
		make_adfs.main([stem + ".dat"] + files)
		if options.get("host") != "b":
			options["machine"] = stem + ".beebium-machine"
			shutil.copytree(MASTER, options["machine"], ignore=shutil.ignore_patterns("lock"), dirs_exist_ok=True)
		if "floppy" in options:
			make_adfs.main([options["floppy"], f"{CPU_BUILD}/panos/PERROR,!PError"])
		super().__init__(free_port(), stem + ".dat", stem + ".log", prompt=PROMPT, **options)
		try:
			self.type("FX202,48")		# Caps lock off
			self.wait_for(lambda text: "FX" in text and text.endswith(PROMPT))
			self.type("PANOS")
			self.wait_for(lambda text: "Type .help" in text and text.endswith("->"))
		except BaseException:
			self.close()
			raise

	def clear(self):
		self.type("vdu 12")
		self.wait_for(lambda text: text.strip() == "->")

	def try_command(self, line, wanted):
		"""Gives Panos a line, and checks what comes before the next prompt."""
		if re.match(LEFT_OUT, line):
			return
		self.clear()
		self.type(line)
		text = self.wait_for(lambda text: text.endswith("->") and len(text) > len(line) + 4)
		self.expect(line, text, wanted)

	def expect(self, what, text, wanted):
		"""The screen has 40 columns, so a line can be cut anywhere: spaces do not matter."""
		text = "".join(text.split())
		wanted = "".join(re.sub(r"\\ ", "", wanted).split())
		found = text.removeprefix("->").removesuffix("->")[len("".join(what.split())):]
		if not re.fullmatch(wanted, found, re.IGNORECASE):
			raise AssertionError(f"{what}: got\n{found}\nnot\n{wanted}")


def test_files(panos):
	for line, wanted in (
		("save hello-text some text", ""),
		("cat hello-text", "some text"),
		("copy hello-text plain", ""),
		("mkdir dir", ""),
		("mkdir dir", ".*already exists.*"),
		("copy *-text dir.*-copy", ""),
		("dir", rf"!PError 6298 ALONE \d+ dir directory hello-text 9 {DATE} job-cmd 63 long \d+ PANOS \d+ plain 9 {DATE} TESTER-rif \d+"),
		("delete dir", ".*(not empty|contains).*"),
		("cd dir", r"adfs::0\.\$\.dir"),
		("dir ^...*-*", rf"\^\.hello-text 9 {DATE} \^\.job-cmd 63 \^\.TESTER-rif \d+ \^\.dir\.hello-copy 9 {DATE}"),
		("cat hello-copy", "some text"),
		("rename hello-copy again", ""),
		("cat ^.dir.again", "some text"),
		("delete again", ""),
		("dir", ""),
		("cd $", r"adfs::0\.\$"),
		("delete dir", ""),
		("dir di*", ""),
	):
		panos.try_command(line, wanted)


def test_streams(panos):
	for line, wanted in (
		("save a-txt one", ""),
		("append a-txt two", ""),
		("append a-txt three", ""),
		("type a-txt", "onetwo three"),
		("copy a-txt store:copy", ""),
		("dir store:", "copy 13.*"),
		("cat store:copy", "onetwo three"),
		("copy store:copy b-txt", ""),
		("cat b-txt", "onetwo three"),
		("copy PANOS p2", ""),
		("copy p2 store:p", ""),
	):
		panos.try_command(line, wanted)
	wanted = os.path.getsize(f"{CPU_BUILD}/panos/PANOS")
	panos.try_command("dir p2*", f"p2 {wanted}")		# The file on the disc has no date to copy


def test_errors(panos):
	for line, wanted in (
		("cat nothere", "File: File 'nothere' not found.*"),
		("save a,b text", "File: File name 'a,b' is illegal.*"),
		("dir nowhere", "File: Directory .* not found.*"),
		("nosuch a b", r"\+\+\+ nosuch not found \+\+\+ Detected by module Control"),
		(".nothing", r"\+\+\+ '\.nothing' is not a known built-in command.*"),
		(".run PANOS", r"\+\+\+ .*"),
		("signal 16_F0303E05", r"\*\*\* Exception: Illegal operation \*\*\* Detecting facility: IO .*"),
		("catch 16_F0F0FE03", "caught 16.F0F0FE03 the command went on"),
		("crash", r"\*\*\* Exception: Divide by zero trap .* Executing at PC: 16.[0-9A-F]*[1-9A-F]0* in module Prompt.*"),
		("echo after that", "after that"),
	):
		panos.try_command(line, wanted)


def test_commands(panos):
	for line, wanted in (
		("clock", rf"{DATE}:.*"),
		("clock 29 feb 88 00:00:00", ""),
		("clock", r"1988-02-29 00:0\d:.*"),
		("save dated text", ""),
		("dir dat*", r"dated 4 1988-02-29 00:0\d"),
		(".set CLI$Echo false", ""),
		("job a", "a: 2"),
		("job b 5 -loud", "b: 5 -LOUD"),
		("job", r"\+\+\+ Argument '-From' needs a parameter .*"),
		(".set CLI$Prompt -:->", "-:"),		# The start of the new prompt
	):
		panos.try_command(line, wanted)


def test_escape(panos):
	panos.clear()
	panos.key("save nothing")
	panos.escape()
	panos.wait_for(lambda text: text.endswith("->") and "nothing" in text.lower())
	panos.try_command("echo one", "one")
	panos.clear()
	for line in ("cat long", "tester print"):
		panos.clear()
		panos.type(line)
		panos.wait_for(lambda text: "of a long text" in text)
		panos.escape()
		text = panos.wait_for(lambda text: text.endswith("->"))
		last = int(re.findall(r"line (\d+)", text)[-1])
		if line == "tester print" and last > 2500:
			raise AssertionError(f"Escape stopped the program only at line {last} of 5000")
		# Panos's cat looks for Escape only when it has printed the whole file
		if line == "cat long" and "Escape" not in text:
			raise AssertionError(f"Escape was not reported:\n{text}")
	panos.try_command("echo two", "two")


def test_quit(panos):
	panos.try_command("save kept text", "")
	panos.type(".quit")
	panos.wait_for(lambda text: text.endswith(PROMPT))
	panos.type("TYPE KEPT")
	panos.wait_for(lambda text: re.search(r"KEPT\ntext\n", text, re.IGNORECASE))
	panos.type("PANOS")
	panos.wait_for(lambda text: text.endswith("->"))


def test_steps(panos):
	"""The small programs in tests/steps, in order"""
	for line, wanted in (
		("s1hello", "Hello, world"),
		("s2args", "0 in all"),
		("s2args one \"two three\" 4", "1 is one 2 is two three 3 is 4 3 in all"),
		("s3sums", r"-14 -2 7340032 571428571 3 8641975230861 176366841446 1\.414214 0\.285714 0\.909297 3 1"),
		("s4memory", "5 of 5 sorts are right"),
	):
		panos.try_command(line, wanted)
	panos.clear()
	panos.type("s5keys")
	panos.wait_for(lambda text: text.endswith("Name?"))
	panos.type("Acorn")
	panos.wait_for(lambda text: "Hello, Acorn" in text and text.endswith("Number?"))
	panos.type("21")
	panos.wait_for(lambda text: "Twice that is 42" in text and text.endswith("->"))
	for line, wanted in (
		("s6file store:s6 1", "All 1 bytes are right"),
		("s6file store:s6 5000", "All 5000 bytes are right"),
		("s6file s6-dat 255", "All 255 bytes are right"),
		("s6file s6-dat 256", "All 256 bytes are right"),
		("s6file s6-dat 5001", "All 5001 bytes are right"),
		("s7panos", r"The time is .*\d\d:\d\d.* The directory is adfs::0\.\$ The string is kept"),
	):
		panos.try_command(line, wanted)


def test_programs(panos):
	for line, wanted in (
		("tester", "1::"),
		("tester one two", "3:one:two"),
		("tester files work-dat", "files are right"),
		("tester files store:work", "files are right"),
		("tester procedures", "procedures are right"),
		("tester missing", r"Panos is here, and DeleteFile gives -\d+"),
		("tester leave", ""),
		("cat left-txt", "left"),
		("tester nested leave", "Invoke gave no error 0"),
		("cat open-txt", "before after"),
		("tester nested \"stop 7\"", "Invoke gave no error 7"),
		("tester nested crash", r".*Exception.*trap.*Invoke gave an error -\d+"),
		("cat open-txt", "before after"),
	):
		panos.try_command(line, wanted)
	panos.type(".quit")
	panos.wait_for(lambda text: text.endswith(PROMPT))
	panos.type("ALONE missing")
	panos.wait_for(lambda text: re.search(r"Panos is not here, and DeleteFile gives\s-1\n", text, re.IGNORECASE))


def test_program_errors(panos):
	for line, wanted in (
		("tester x", r"\*\*\* Exception: File 'nothere' not found .*"),
		("tester crash", rf"\*\*\* Exception: {CRASH} trap .* Executing at PC: 16.{PROGRAM} .*"),
		("tester handled", "handled: .* near .*"),
		("tester one", "2:one:"),
		("rename tester-rif good-rif", ""),
		("save tester-rif not a program", ""),
		("tester", r"\+\+\+ .*tester.*"),
		("good one", "2:one:"),
	):
		panos.try_command(line, wanted)
	panos.clear()
	panos.type("good loop")
	panos.wait_for(lambda text: text.endswith("looping"))
	panos.escape()
	panos.wait_for(lambda text: text.endswith("->"))
	panos.try_command("echo still here", "still here")
	for _ in range(4):		# Its memory must be given back
		panos.try_command("good full", r"got (128|256|512|1024|2048|4096|8192) KB")


def test_floppy(panos):
	"""With a hard disc, a floppy is drive 4. The commands are found on the hard disc."""
	for line, wanted in (
		("save adfs::4.$.a-txt text", ""),
		("cat adfs::4.$.a-txt", "text"),
		("copy PANOS adfs::4.$.p2", ""),
		("mkdir adfs::4.$.dir", ""),
		("copy adfs::4.$.a-txt adfs::4.$.dir.b-txt", ""),
		("rename adfs::4.$.dir.b-txt adfs::4.$.dir.c-txt", ""),
		("cat adfs::4.$.dir.c-txt", "text"),
		("cat adfs::0.$.a-txt", "File: .*not found.*"),
		("dir adfs::8.$", "File: .*"),
		("delete adfs::4.$.a-txt", ""),
		("cd adfs::4.$.dir", r"adfs::4\.\$\.dir"),
		("cd adfs::0.$", r"adfs::0\.\$"),
	):
		panos.try_command(line, wanted)
	panos.clear()
	panos.type("dir adfs::4.$.*")
	panos.wait_for(lambda text: re.search(rf"p2\s+{os.path.getsize(f'{CPU_BUILD}/panos/PANOS')}\s", text) and text.endswith("->"))


def few_commands(panos):
	for line, wanted in (
		("save a-txt text", ""),
		("cat a-txt", "text"),
		("tester files work-dat", "files are right"),
		("copy PANOS p2", ""),
		("copy ALONE store:p", ""),
		("tester files store:work", "files are right"),
		("echo done", "done"),
	):
		panos.try_command(line, wanted)


TESTS = {
	"files": (test_files, {}),
	"streams": (test_streams, {}),
	"errors": (test_errors, {}),
	"commands": (test_commands, {}),
	"escape": (test_escape, {}),
	"quit": (test_quit, {}),
	"steps": (test_steps, {}),
	"programs": (test_programs, {}),
	"program_errors": (test_program_errors, {}),
	"model_b": (few_commands, {"host": "b"}),
	"floppy": (test_floppy, {"floppy": os.path.join(OUTPUT, "floppy.adl")}),
	"small_memory": (few_commands, {"memory": SMALLEST.get(CPU)}),
}


def run(name):
	procedure, options = TESTS[name]
	start = time.monotonic()
	try:
		panos = Panos(name, **options)
		try:
			procedure(panos)
		except TimedOut as error:
			raise AssertionError(f"Timed out, with this on the screen:\n{error}") from None
		finally:
			panos.close()
	except Exception as error:
		print(f"FAIL {name}\n{error if isinstance(error, AssertionError) else traceback.format_exc()}", flush=True)
		return False
	print(f"ok   {name} ({time.monotonic() - start:.0f} s)", flush=True)
	return True


def main():
	names = sys.argv[1:] or list(TESTS)
	os.makedirs(OUTPUT, exist_ok=True)
	with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
		worked = list(pool.map(run, names))
	print("All passed" if all(worked) else "Some failed")
	return 0 if all(worked) else 1


if __name__ == "__main__":
	sys.exit(main())
