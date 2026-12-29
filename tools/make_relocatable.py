#!/usr/bin/env python3
"""make_relocatable.py - makes a program that Panos can load at any address, and that still runs without Panos

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
Licence: GPL-3.0

    make_relocatable.py PROGRAM OTHER BASE OTHER_BASE OUTPUT

PROGRAM and OTHER are the same program linked for two addresses, which are in hexadecimal. Whatever differs between them
is an address. OUTPUT is PROGRAM with a table of those after it, as ports/panos/library/panosapi.h describes. The ROM
loads the table too, but the program clears that memory for its variables.
"""

import struct
import sys

PROGRAM_MAGIC = b"CoPr"
RELOCATION_MAGIC = 0x636F6C52
END = 0
FAR = 255


def find_places(program, other, distance, order):
	"""Where the addresses are. The distance has only its third byte set, so the first difference in each is there, or
	above it if the CPU puts the high byte first and that has changed too."""
	places = []
	at = 0
	while at < len(program):
		if program[at] == other[at]:
			at += 1
			continue
		starts = (at - 2,) if order == "little" else (at - 1, at)
		for start in starts:
			values = [int.from_bytes(data[start:start + 4], order) for data in (program, other)]
			if start >= 0 and (values[1] - values[0]) & 0xFFFFFFFF == distance:
				break
		else:
			raise SystemExit(f"What differs at &{at:X} is not a word with an address")
		places.append(start)
		at = start + 4
	return places


def make_table(places):
	table = bytearray()
	last = 0
	for place in places:
		gap = place - last
		while gap >= FAR:
			table.append(FAR)
			gap -= FAR - 1
		if gap == 0:
			raise SystemExit("Two addresses are in the same place")
		table.append(gap)
		last = place
	table.append(END)
	return table


def main(program_file, other_file, base, other_base, output):
	with open(program_file, "rb") as file:
		program = file.read()
	with open(other_file, "rb") as file:
		other = file.read()
	base, distance = int(base, 16), int(other_base, 16) - int(base, 16)
	if distance & ~0xFF0000 or distance <= 0:
		raise SystemExit("The two addresses must differ only in their third byte")
	if len(program) != len(other):
		raise SystemExit("The two programs have different lengths")
	order = {PROGRAM_MAGIC: "little", PROGRAM_MAGIC[::-1]: "big"}.get(program[4:8])
	if order is None:
		raise SystemExit(f"{program_file} has no program header")
	places = find_places(program, other, distance, order)
	program += bytes(-len(program) % 4)
	table = make_table(places)
	footer = struct.pack(("<" if order == "little" else ">") + "4I", len(program), len(table), base, RELOCATION_MAGIC)
	with open(output, "wb") as file:
		file.write(program + table + bytes(-len(table) % 4) + footer)


if __name__ == "__main__":
	if len(sys.argv) != 6:
		raise SystemExit(__doc__)
	main(*sys.argv[1:])
