#!/usr/bin/env python3
"""make_adfs.py - makes an ADFS disc image from files: a 640 KB floppy or a 10 MB hard disc

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    make_adfs.py IMAGE FILE[,NAME[,LOAD[,EXEC]]] ...

An IMAGE ending in .adl is a floppy disc. One ending in .dat is a hard disc, and has its geometry in
a file beside it ending in .dsc. If the hard disc exists already, the other files on it are kept.
LOAD and EXEC are in hexadecimal. The name is the file's own unless given. A NAME with full stops, such as
GAMES.ADVENT, puts it in a directory, which is made if need be.
"""

import os
import sys

SECTOR = 256
SECTORS_PER_TRACK = 16
TRACKS = 80
FLOPPY_SECTORS = 2 * TRACKS * SECTORS_PER_TRACK
CYLINDERS = 306				# Of a hard disc
HEADS = 4
HARD_SECTORS = CYLINDERS * HEADS * 33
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


class Item:
	"""A file or a directory. The name has the attributes in it, as in an ADFS directory."""

	def __init__(self, name, load=0, execute=0, data=b"", items=None, title=None):
		self.name = name
		self.load = load
		self.execute = execute
		self.data = data
		self.items = items		# What is in it, if it is a directory
		self.title = title

	def key(self):
		return bytes(byte & 0x7F for byte in self.name).split(b"\r")[0].split(b"\0")[0].upper()


def new_name(text, directory=False):
	if not 1 <= len(text) <= 10:
		raise SystemExit(f"{text}: a name has 1 to 10 characters")
	characters = bytearray(text.encode("ascii").ljust(10, b"\r"))
	characters[0] |= 0x80	# May be read
	if directory:
		characters[2] |= 0x80	# May not be deleted
		characters[3] |= 0x80
	else:
		characters[1] |= 0x80	# May be written
	return bytes(characters)


def read_directory(image, sector):
	"""Returns a directory's title and what is in it, with all that is below it."""
	directory = image[sector * SECTOR:sector * SECTOR + DIRECTORY_SIZE]
	if directory[1:5] != b"Hugo" or directory[0x4FB:0x4FF] != b"Hugo":
		raise SystemExit("The old disc has a broken directory, so its files cannot be kept: move it away first")
	items = []
	for at in range(5, 5 + 26 * MOST_FILES, 26):
		entry = directory[at:at + 26]
		if entry[0] == 0:
			break
		load, execute, length = (int.from_bytes(entry[n:n + 4], "little") for n in (10, 14, 18))
		start = int.from_bytes(entry[22:25], "little")
		if entry[3] & 0x80:
			title, inside = read_directory(image, start)
			items.append(Item(entry[:10], load, execute, items=inside, title=title))
		else:
			items.append(Item(entry[:10], load, execute, image[start * SECTOR:start * SECTOR + length]))
	return directory[0x4D9:0x4EC], items


class Image:
	def __init__(self, sectors):
		self.sectors = sectors
		self.bytes = bytearray(sectors * SECTOR)
		self.next_sector = ROOT

	def add(self, data, name):
		start = self.next_sector
		self.next_sector += (len(data) + SECTOR - 1) // SECTOR
		if self.next_sector > self.sectors:
			raise SystemExit(f"{name}: no room on the disc")
		self.bytes[start * SECTOR:start * SECTOR + len(data)] = data
		return start

	def add_directory(self, name, title, items, parent):
		if len(items) > MOST_FILES:
			raise SystemExit("Too many files in a directory")
		directory = bytearray(DIRECTORY_SIZE)
		start = self.add(directory, name)
		directory[1:5] = b"Hugo"
		at = 5
		for item in sorted(items, key=Item.key):
			if item.items is None:
				length = len(item.data)
				sector = self.add(item.data, item.name)
			else:
				length = DIRECTORY_SIZE
				sector = self.add_directory(item.name, item.title, item.items, start)
			directory[at:at + 26] = (item.name + number(item.load, 4) + number(item.execute, 4)
				+ number(length, 4) + number(sector, 3) + b"\0")
			at += 26
		directory[0x4CC:0x4D6] = bytes(byte & 0x7F for byte in name)
		directory[0x4D6:0x4D9] = number(parent if parent else start, 3)
		directory[0x4D9:0x4EC] = title
		directory[0x4FB:0x4FF] = b"Hugo"
		self.bytes[start * SECTOR:start * SECTOR + DIRECTORY_SIZE] = directory
		return start

	def add_map(self, boot_option):
		"""The free space map: one free area, after the files."""
		starts = bytearray(SECTOR)
		lengths = bytearray(SECTOR)
		if self.next_sector < self.sectors:
			starts[0:3] = number(self.next_sector, 3)
			lengths[0:3] = number(self.sectors - self.next_sector, 3)
			lengths[0xFE] = 3
		starts[0xFC:0xFF] = number(self.sectors, 3)
		starts[0xFF] = checksum(starts)
		lengths[0xFD] = boot_option
		lengths[0xFF] = checksum(lengths)
		self.bytes[0:SECTOR] = starts
		self.bytes[SECTOR:2 * SECTOR] = lengths


def place(items, name, load, execute, data):
	"""Adds a file to a directory's items, or to those of a directory below it that the name gives."""
	*directories, leaf = name.split(".")
	for directory in directories:
		new = Item(new_name(directory, directory=True), items=[], title=directory.encode("ascii").ljust(19, b"\r"))
		found = [item for item in items if item.key() == new.key()]
		if not found:
			items.append(new)
			found = [new]
		if found[0].items is None:
			raise SystemExit(f"{name}: {directory} is a file, not a directory")
		items = found[0].items
	items.append(Item(new_name(leaf), load, execute, data))


def merge(items, old_items):
	"""These items, and the old ones that they do not replace. What is in a directory of both is merged too."""
	olds = {item.key(): item for item in old_items}
	for item in items:
		old = olds.pop(item.key(), None)
		if old is not None and (item.items is None) != (old.items is None):
			raise SystemExit(f"{item.key().decode('ascii')}: a file and a directory have the same name")
		if old is not None and item.items is not None:
			item.items = merge(item.items, old.items)
	return items + list(olds.values())


def make_image(items, sectors, old=None):
	"""Makes an image with these items, and with whatever else is on the old image."""
	title = b"$".ljust(19, b"\r")
	boot_option = 0
	if old is not None:
		if len(old) != sectors * SECTOR:
			raise SystemExit("The old disc is of another size, so its files cannot be kept: move it away first")
		title, old_items = read_directory(old, ROOT)
		boot_option = old[SECTOR + 0xFD]
		items = merge(items, old_items)
	image = Image(sectors)
	image.add_directory(b"$".ljust(10, b"\r"), title, items, 0)
	image.add_map(boot_option)
	return image.bytes


def interleave(image):
	"""ADFS numbers all of side 0 and then side 1, but an .adl file has the sides' tracks in turn."""
	track = SECTORS_PER_TRACK * SECTOR
	result = bytearray()
	for n in range(TRACKS):
		result += image[n * track:(n + 1) * track]
		result += image[(TRACKS + n) * track:(TRACKS + n + 1) * track]
	return result


def geometry():
	"""The .dsc file: what a SCSI disc of the time says about itself."""
	block = bytearray(22)
	block[3] = 0x80
	block[10] = 1
	block[12] = 1
	block[13:15] = CYLINDERS.to_bytes(2, "big")
	block[15] = HEADS
	block[17] = 0x80
	block[19] = 0x80
	return block


def main(arguments):
	if not arguments:
		raise SystemExit(__doc__)
	path = arguments[0]
	items = []
	for argument in arguments[1:]:
		parts = argument.split(",")
		name = parts[1] if len(parts) > 1 else os.path.basename(parts[0])
		load = int(parts[2], 16) if len(parts) > 2 else 0
		execute = int(parts[3], 16) if len(parts) > 3 else load
		with open(parts[0], "rb") as file:
			place(items, name, load, execute, file.read())
	stem, extension = os.path.splitext(path)
	if extension == ".dat":
		old = None
		if os.path.exists(path):
			with open(path, "rb") as file:
				old = file.read()
		image = make_image(items, HARD_SECTORS, old)
		with open(stem + ".dsc", "wb") as file:
			file.write(geometry())
	else:
		image = interleave(make_image(items, FLOPPY_SECTORS))
	with open(path + ".new", "wb") as file:
		file.write(image)
	os.replace(path + ".new", path)


if __name__ == "__main__":
	main(sys.argv[1:])
