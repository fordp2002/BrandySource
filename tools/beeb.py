"""beeb.py - runs a BBC Micro with the CoPro ROM in Beebium, and drives it from Python

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0
"""

import os
import subprocess
import time

from beebium.client import Beebium

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SERVER = os.environ.get("BEEBIUM", "/opt/beebium/bin/beebium-model-b")
EXTENSIONS = os.environ.get("BEEBIUM_EXTENSIONS", os.path.join(ROOT, "../working/beebium-extensions"))
ROM = os.path.join(ROOT, "build/copro.rom")


def server_command(port, disc, rom=ROM, memory=4):
	return [
		SERVER, "start", "--port", str(port),
		"--extension-dir", EXTENSIONS,
		"--tube-aes", f"rom={rom}:multiply=on:ram={memory}",
		"--fdc", "acorn-1770",
		"--sideways", "slot=14:type=rom:image=acorn-dfs_2_26.rom",
		"--sideways", "slot=13:type=rom:image=acorn-adfs_1_30.rom",
		"--floppy", f"0:{disc}",
	]


class TimedOut(Exception):
	pass


class Beeb:
	"""A BBC Micro of its own, running as fast as it can, with ADFS chosen."""

	def __init__(self, port, disc, log, memory=4):
		self.log = open(log, "w")
		self.server = subprocess.Popen(
			server_command(port, disc, memory=memory),
			stdin=subprocess.DEVNULL, stdout=self.log, stderr=subprocess.STDOUT)
		try:
			self.connect(port)
			self.beeb.system.set_speed_multiplier(0.0)
			self.wait_for(lambda text: text.endswith("*"))
			self.type("ADFS")
			self.wait_for(lambda text: text.endswith("*ADFS\n*"))
		except BaseException:
			self.close()
			raise

	def connect(self, port):
		give_up = time.monotonic() + 15
		while True:
			try:
				self.beeb = Beebium.connect(f"localhost:{port}")
				return
			except Exception:
				if self.server.poll() is not None:
					with open(self.log.name, encoding="utf-8", errors="replace") as log:
						raise RuntimeError("Beebium stopped: " + log.read()) from None
				if time.monotonic() > give_up:
					raise
				time.sleep(0.2)

	def text(self):
		"""The text on the screen, without the spaces at the ends of lines."""
		screen = self.beeb.video.screen_text()
		lines = str(getattr(screen, "text", screen)).splitlines()
		return "\n".join(line.rstrip() for line in lines).strip("\n")

	def type(self, line):
		self.beeb.keyboard.type(line + "\r")

	def key(self, characters):
		self.beeb.keyboard.type(characters)

	def escape(self):
		self.beeb.keyboard.press_escape()

	def wait_for(self, wanted, limit=30):
		"""Waits for a text, or for a function of the screen's text to be true."""
		give_up = time.monotonic() + limit
		while True:
			text = self.text()
			if wanted(text) if callable(wanted) else wanted in text:
				return text
			if time.monotonic() > give_up:
				raise TimedOut(text)
			time.sleep(0.05)

	def command(self, line, limit=30):
		"""Clears the screen, gives BASIC a line, and returns what it shows before the next prompt."""
		self.type("CLS")
		self.wait_for(lambda text: text == ">")
		self.type(line)
		text = self.wait_for(lambda text: text.endswith("\n>") and len(text) > len(line) + 1, limit)
		return text[:-2]

	def start_brandy(self):
		self.type("BRANDY")
		return self.wait_for(lambda text: "bytes free" in text and text.endswith(">"))

	def close(self):
		self.server.terminate()
		try:
			self.server.wait(10)
		except subprocess.TimeoutExpired:
			self.server.kill()
		self.log.close()
