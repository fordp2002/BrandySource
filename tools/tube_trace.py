"""tube_trace.py - records what a co-processor asks of the BBC Micro, from Beebium's trace of the Tube

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

The bytes are turned into calls by docs/SPEC-TUBE-CLIENT.md. Only the co-processor's own side of
each transfer is used, so the calls and the characters are in the order in which it made them.
"""

from beebium.client._proto import debugger_pb2
from beebium.client.tube_ula import TubeTraceConfig

CHUNK = 40000		# 2 MHz cycles between readings. The trace holds only the last 512 bytes


class Lost(Exception):
	pass


class Decoder:
	"""Turns bytes into calls. It must start while the co-processor waits for a typed line, or for a
	key if by_key is true."""

	def __init__(self, by_key=False):
		self.output = bytearray()
		self.calls = []		# (Characters printed before it, name, what was sent, what came back)
		self.errors = 0
		self._sent = bytearray()
		self._received = bytearray()
		self._name = "OSRDCH" if by_key else "read line"
		self._call = self._several("receive", 2) if by_key else self._line_answer()
		self._wants = next(self._call)
		self._error = None
		self._r4 = []

	def byte(self, register, to_host, value):
		if register == 1:
			if to_host:
				self.output.append(value)
		elif register == 2:
			if to_host:
				self._step("send", value)
			elif self._error is not None:
				self._error.append(value)
				if len(self._error) > 2 and value == 0:
					self._finish(f"error {self._error[1]} {bytes(self._error[2:-1]).decode('latin-1')}")
					self.errors += 1
					self._error = None
			else:
				self._step("receive", value)
		elif register == 4 and not to_host:
			self._r4.append(value)
			kind = self._r4[0]
			if kind & 0x80:
				self._error = bytearray()
				self._r4 = []
			elif len(self._r4) == (2 if kind == 5 else 7):
				self._r4 = []

	def _finish(self, result):
		if self._call is not None:
			self.calls.append((len(self.output), self._name, bytes(self._sent), result))
		self._call = None

	def _step(self, way, value):
		if self._call is None:
			if way != "send":
				raise Lost(f"&{value:02X} came from the host after {self.calls[-3:]}")
			self._sent = bytearray()
			self._received = bytearray()
			self._name = f"call &{value:02X}"
			self._call = self._start(value)
			self._wants = next(self._call)
			return
		if way != self._wants:
			raise Lost(f"{self._name} should {self._wants} next, after {bytes(self._sent)}")
		(self._sent if way == "send" else self._received).append(value)
		try:
			self._wants = self._call.send(value)
		except StopIteration:
			self._finish(bytes(self._received))

	def _several(self, way, count):
		for _ in range(count):
			yield way

	def _string(self, way):
		while (yield way) != 13:
			pass

	def _line_answer(self):
		if (yield "receive") < 0x80:
			yield from self._string("receive")

	def _start(self, call):
		"""What each call sends and receives."""
		if call == 0x00:
			self._name = "OSRDCH"
			yield from self._several("receive", 2)
		elif call == 0x02:
			self._name = "OSCLI"
			yield from self._string("send")
			yield "receive"
		elif call == 0x04:
			self._name = "OSBYTE"
			yield from self._several("send", 2)
			yield "receive"
		elif call == 0x06:
			self._name = "OSBYTE"
			yield from self._several("send", 2)
			a = yield "send"
			yield from self._several("receive", {0x8E: 1, 0x9D: 0}.get(a, 3))
		elif call == 0x08:
			self._name = "OSWORD"
			yield "send"
			yield from self._several("send", (yield "send"))
			yield from self._several("receive", (yield "send"))
		elif call == 0x0A:
			self._name = "read line"
			yield from self._several("send", 5)
			yield from self._line_answer()
		elif call == 0x0C:
			self._name = "OSARGS"
			yield from self._several("send", 6)
			yield from self._several("receive", 5)
		elif call == 0x0E:
			self._name = "OSBGET"
			yield "send"
			yield from self._several("receive", 2)
		elif call == 0x10:
			self._name = "OSBPUT"
			yield from self._several("send", 2)
			yield "receive"
		elif call == 0x12:
			self._name = "OSFIND"
			if (yield "send") == 0:
				yield "send"
			else:
				yield from self._string("send")
			yield "receive"
		elif call == 0x14:
			self._name = "OSFILE"
			yield from self._several("send", 16)
			yield from self._string("send")
			yield "send"
			yield from self._several("receive", 17)
		elif call == 0x16:
			self._name = "OSGBPB"
			yield from self._several("send", 14)
			yield from self._several("receive", 15)
		else:
			raise Lost(f"There is no call &{call:02X}")


def record(beeb, command, finished, by_key=False, limit=40):
	"""Types a command at a language's prompt, and records until finished(output) is true.

	Returns the decoder. by_key is true for a language that reads the command key by key. limit is in seconds of the BBC's own time."""
	debugger = beeb.debugger
	tube = beeb.tube_ula
	tube.set_trace_config(TubeTraceConfig(mute_r3_h2p=True, mute_r3_p2h=True))
	debugger.stop()
	request = debugger_pb2.GetTubeStateRequest()
	seen = tube._stub.GetTubeState(request).trace_total_count
	decoder = Decoder(by_key)
	beeb.keyboard.type(command + "\r")
	cycle = debugger.cycle_count
	end = cycle + limit * 2000000
	try:
		while not finished(decoder.output):
			if cycle > end:
				raise Lost(f"not finished after {limit} s: {bytes(decoder.output[-900:])}")
			cycle += CHUNK
			debugger.run_to_cycle(cycle, clock_hz=2000000, wall_timeout=30)
			state = tube._stub.GetTubeState(request)
			new = state.trace_total_count - seen
			seen = state.trace_total_count
			if new > len(state.trace):
				raise Lost(f"{new} entries came at once, and the trace holds {len(state.trace)}")
			for entry in state.trace[len(state.trace) - new:]:
				to_host = bool(entry.tag & 8)
				if bool(entry.tag & 4):
					decoder.byte(entry.tag >> 4, to_host, entry.value)
	finally:
		debugger.ensure_running()
	return decoder
