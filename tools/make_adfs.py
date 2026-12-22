#!/usr/bin/env python3
"""make_adfs.py - makes a 640 KB ADFS disc image (.adl) from files

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    make_adfs.py IMAGE FILE[,NAME[,LOAD[,EXEC]]] ...

LOAD and EXEC are in hexadecimal. The name is the file's own unless given.
"""

import os
import sys

SECTOR = 256
SECTORS_PER_TRACK = 16
TRACKS = 80
SECTORS = 2 * TRACKS * SECTORS_PER_TRACK
ROOT = 2					# First sector of the root directory
DIRECTORY_SIZE = 5 * SECTOR
MOST_FILES = 47


def checksum(sector):
	total = 255
	carry = 0
	for byte in reversed(sector[:255]):
		total += byte + carry
		carry = total >> 8
		total &= 0xFF
	return total


def number(value, size):
	return value.to_bytes(size, "little")


def directory_entry(name, load, execute, length, start):
	characters = bytearray(name.encode("ascii").ljust(10, b"\r"))
	characters[0] |= 0x80	# May be read
	characters[1] |= 0x80	# May be written
	return bytes(characters) + number(load, 4) + number(execute, 4) + number(length, 4) + number(start, 3) + b"\0"


def make_image(files):
	"""files is a list of (name, load, exec, data)."""
	image = bytearray(SECTORS * SECTOR)
	if len(files) > MOST_FILES:
		raise SystemExit("Too many files")
	next_sector = ROOT + DIRECTORY_SIZE // SECTOR
	directory = bytearray(DIRECTORY_SIZE)
	directory[1:5] = b"Hugo"
	at = 5
	for name, load, execute, data in sorted(files, key=lambda file: file[0].upper()):
		if not 1 <= len(name) <= 10:
			raise SystemExit(f"{name}: a name has 1 to 10 characters")
		size = (len(data) + SECTOR - 1) // SECTOR
		if next_sector + size > SECTORS:
			raise SystemExit(f"{name}: no room on the disc")
		image[next_sector * SECTOR:next_sector * SECTOR + len(data)] = data
		directory[at:at + 26] = directory_entry(name, load, execute, len(data), next_sector)
		at += 26
		next_sector += size
	directory[0x4CC:0x4D6] = b"$".ljust(10, b"\r")
	directory[0x4D6:0x4D9] = number(ROOT, 3)
	directory[0x4D9:0x4EC] = b"$".ljust(19, b"\r")
	directory[0x4FB:0x4FF] = b"Hugo"
	image[ROOT * SECTOR:ROOT * SECTOR + DIRECTORY_SIZE] = directory
	# The free space map: one free area, after the files
	starts = bytearray(SECTOR)
	lengths = bytearray(SECTOR)
	if next_sector < SECTORS:
		starts[0:3] = number(next_sector, 3)
		lengths[0:3] = number(SECTORS - next_sector, 3)
		lengths[0xFE] = 3
	starts[0xFC:0xFF] = number(SECTORS, 3)
	starts[0xFF] = checksum(starts)
	lengths[0xFF] = checksum(lengths)
	image[0:SECTOR] = starts
	image[SECTOR:2 * SECTOR] = lengths
	return image


def interleave(image):
	"""ADFS numbers all of side 0 and then side 1, but an .adl file has the sides' tracks in turn."""
	track = SECTORS_PER_TRACK * SECTOR
	result = bytearray()
	for n in range(TRACKS):
		result += image[n * track:(n + 1) * track]
		result += image[(TRACKS + n) * track:(TRACKS + n + 1) * track]
	return result


def main(arguments):
	if not arguments:
		raise SystemExit(__doc__)
	files = []
	for argument in arguments[1:]:
		parts = argument.split(",")
		name = parts[1] if len(parts) > 1 else os.path.basename(parts[0])
		load = int(parts[2], 16) if len(parts) > 2 else 0
		execute = int(parts[3], 16) if len(parts) > 3 else load
		with open(parts[0], "rb") as file:
			files.append((name, load, execute, file.read()))
	with open(arguments[0], "wb") as file:
		file.write(interleave(make_image(files)))


if __name__ == "__main__":
	main(sys.argv[1:])
