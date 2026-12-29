"""beeb.py - runs a BBC Micro with the CoPro ROM in Beebium, and drives it from Python

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0
"""

import os
import socket
import subprocess
import time

from beebium.client import Beebium

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
BEEBIUM = os.environ.get("BEEBIUM", "/opt/beebium/bin")
HOSTS = {"master": "beebium-master-128", "b": "beebium-model-b"}
EXTENSIONS = os.environ.get("BEEBIUM_EXTENSIONS", os.path.join(ROOT, "../working/beebium-extensions"))
BUILD = os.path.join(ROOT, "build")
CPU = os.environ.get("CPU", "arm2")		# Which co-processor of ours: a directory in arch
CPU_BUILD = os.path.join(BUILD, CPU)
# With m68k and m68kfpu, which of the family the emulator has. With pinative, which Raspberry Pi: 1 or 2
MODEL = os.environ.get("MODEL", {"m68kfpu": "68030", "pinative": "1"}.get(CPU, "68000"))
CLOCK = os.environ.get("CLOCK") or None		# With m68k and m68kfpu, the speed in MHz. If not given, it depends on MODEL
# PiTubeDirect's files, as they are for the Pi's SD card, and which of them each Pi starts
PITUBEDIRECT = os.environ.get("PITUBEDIRECT", os.path.join(ROOT, "../working/PiTubeDirect-indigo-beta1"))
PI_KERNELS = {"1": "kernel.img", "2": "kernel7.img"}


def server_command(port, disc, machine=None, floppy=None, memory=None, host="master", ours=True, gxr=False, tube=None, cpu=CPU, model=MODEL, clock=CLOCK, fpu=True):
	"""The disc is a hard disc's .dat file. host is "master" for a Master 128, or "b" for a Model B
	with a 1770, ADFS and DFS. machine is the saved Master (see make_master.py), which remembers in its
	CMOS memory to start with the hard disc. gxr gives a Model B the Graphics Extension ROM, which
	turn_on_gxr() must then turn on. With ours=False, tube can be one of Acorn's own co-processors: "65c102"
	for the Master's internal one, or "aes" for the ARM Evaluation System.
	Or it can be our 68000 plug-in with its settings, "68000:rom=...". memory is in MB:
	if not given, 64 for amd64, 1 for ns32016 and ns32016soft, and 4 for the others. A 32016 can have 0.125, 0.25, 0.5 or 1.
	cpu is which co-processor of ours to have. With pinative it is not ours but PiTubeDirect's Native ARM, which
	always has 200 MB. ns32016 is Beebium's own, with Acorn's ROM, and so is ns32016soft, which leaves its 32081 alone. pico2 has what the chip has. model is which of the 68000 family, and clock is its speed
	in MHz, one that beebium/tube-68000/Clock.hpp allows it: if not given, 16 for a 68020, 50 for a 68030 and 8 for the others.
	m68kfpu has a 68882 as well, unless fpu is False."""
	command = [os.path.join(BEEBIUM, HOSTS[host]), "start", "--port", str(port)]
	# Beebium looks for the files of a saved machine beside it, so their paths are made absolute
	if machine:
		command += ["--machine", os.path.abspath(machine)]
	if disc:
		command += ["--acorn-scsi", "--scsi-hdd", f"scsi-id=0:image={os.path.abspath(disc)}"]
	if floppy:
		command += ["--floppy", f"0:{os.path.abspath(floppy)}"]
	if ours:
		rom = os.path.join(BUILD, cpu, "copro.rom")
		command += ["--extension-dir", EXTENSIONS]
		memory = memory or {"amd64": 64, "ns32016": 1, "ns32016soft": 1}.get(cpu, 4)
		if cpu in ("ns32016", "ns32016soft"):
			command += ["--tube-32016", f"ram={int(memory * 1024)}"]
		elif cpu == "pinative":
			kernel = os.path.join(os.path.abspath(PITUBEDIRECT), PI_KERNELS[model])
			command += ["--tube-pi", f"kernel={kernel}:model={model}:check={os.environ.get('PI_CHECK', 'off')}"]
		elif cpu == "pico2":
			command += ["--tube-pico2", f"rom={rom}:check={os.environ.get('PICO_CHECK', 'off')}"]
		elif cpu == "amd64":
			command += ["--tube-amd64", f"rom={rom}:ram={memory}"]
		elif cpu in ("m68k", "m68kfpu"):
			clock = clock or {"68020": 16, "68030": 50}.get(model, 8)
			command += ["--tube-68000", f"rom={rom}:cpu={model}:ram={memory}:clock={clock}"]
			if fpu and cpu == "m68kfpu":
				command[-1] += ":fpu=68882"
		else:
			command += ["--tube-aes", f"rom={rom}:multiply=on:ram={memory}"]
	elif tube == "65c102":
		command += ["--tube-65c102", "at=internal-tube"]
	elif tube is not None and tube.startswith("68000:"):
		command += ["--extension-dir", EXTENSIONS, "--tube-68000", tube.removeprefix("68000:")]
	elif tube == "aes":
		command += ["--tube-aes"]
	if host == "b":
		command += [
			"--fdc", "acorn-1770",
			# ADFS is above DFS so as to be the one chosen at the start. DFS has the Tube's host code
			"--sideways", "slot=14:type=rom:image=acorn-adfs_1_30.rom",
			"--sideways", "slot=13:type=rom:image=acorn-dfs_2_26.rom",
		]
		if gxr:
			command += ["--sideways", "slot=12:type=rom:image=acornsoft-gxr_1_20.rom"]
	return command


USER_FLAG = 0x281
FRAME_CYCLES = 80000		# 2 MHz cycles in two fields


def free_port():
	with socket.socket() as sock:
		sock.bind(("127.0.0.1", 0))
		return sock.getsockname()[1]


class TimedOut(Exception):
	pass


def screen_text(beeb):
	"""The text on the screen, without the spaces at the ends of lines."""
	screen = beeb.video.screen_text()
	lines = str(getattr(screen, "text", screen)).splitlines()
	return "\n".join(line.rstrip() for line in lines).strip("\n")


def wait_for_text(beeb, wanted, limit=30):
	"""Waits for a text, or for a function of the screen's text to be true."""
	give_up = time.monotonic() + limit * (8 if "PI_CHECK" in os.environ or "PICO_CHECK" in os.environ else 1)	# They make it slow
	while True:
		text = screen_text(beeb)
		if wanted(text) if callable(wanted) else wanted in text:
			return text
		if time.monotonic() > give_up:
			raise TimedOut(text)
		time.sleep(0.05)


def connect(port, server):
	"""Connects to a server that has just been started."""
	give_up = time.monotonic() + 15
	while True:
		try:
			return Beebium.connect(f"localhost:{port}")
		except Exception:
			if server.poll() is not None or time.monotonic() > give_up:
				raise
			time.sleep(0.2)


def turn_on_gxr(beeb, prompt="*"):
	"""The Graphics Extension ROM starts turned off, and takes its memory when BREAK is pressed."""
	wait_for_text(beeb, lambda text: text.endswith(prompt))
	beeb.keyboard.type("*GXR\r")
	wait_for_text(beeb, "press BREAK")
	beeb.keyboard.press_break()
	wait_for_text(beeb, lambda text: "GXR" not in text and text.endswith(prompt))


class Beeb:
	"""A BBC Micro of its own, running as fast as it can. The options are server_command()'s."""

	def __init__(self, port, disc, log, ours=True, gxr=False, prompt=None, **options):
		self.log = open(log, "w")
		self.server = subprocess.Popen(
			server_command(port, disc, ours=ours, gxr=gxr, **options),
			stdin=subprocess.DEVNULL, stdout=self.log, stderr=subprocess.STDOUT)
		try:
			try:
				self.beeb = connect(port, self.server)
			except Exception:
				if self.server.poll() is None:
					raise
				with open(self.log.name, encoding="utf-8", errors="replace") as text:
					raise RuntimeError("Beebium stopped: " + text.read()) from None
			self.beeb.system.set_speed_multiplier(0.0)
			prompt = prompt or ("*" if ours else ">")
			self.wait_for(lambda text: text.endswith(prompt))
			if gxr:
				turn_on_gxr(self.beeb, prompt)
		except BaseException:
			self.close()
			raise

	def text(self):
		return screen_text(self.beeb)

	def type(self, line):
		self.beeb.keyboard.type(line + "\r")

	def key(self, characters):
		self.beeb.keyboard.type(characters)

	def escape(self):
		self.beeb.keyboard.press_escape()

	def wait_for(self, wanted, limit=30):
		return wait_for_text(self.beeb, wanted, limit)

	def command(self, line, limit=30):
		"""Clears the screen, gives BASIC a line, and returns what it shows before the next prompt."""
		self.type("CLS")
		self.wait_for(lambda text: text == ">")
		self.type(line)
		text = self.wait_for(lambda text: text.endswith("\n>") and len(text) > len(line) + 1, limit)
		return text[:-2]

	def start_brandy(self, command="BRANDY"):
		self.type(command)
		return self.wait_for(lambda text: "bytes free" in text and text.endswith(">"))

	def flag(self):
		"""The MOS's user flag, which *FX 1 sets."""
		return self.beeb.memory.address.peek[USER_FLAG]

	def picture(self):
		"""What is on the screen now: its width, height and pixels (blue, green, red, unused)."""
		cycle = self.beeb.video.capture_frame().cycle_count
		frame = self.beeb.video.capture_frame(after_cycle=cycle + 3 * FRAME_CYCLES)
		return frame.width, frame.height, frame.pixels

	def close(self):
		self.server.terminate()
		try:
			self.server.wait(10)
		except subprocess.TimeoutExpired:
			self.server.kill()
		self.log.close()
