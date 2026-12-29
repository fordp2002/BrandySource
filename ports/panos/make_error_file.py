#!/usr/bin/env python3
"""make_error_file.py - gets Panos's file of error messages, !PError, out of its source

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
Licence: GPL-3.0

    make_error_file.py ERROR_FILE_H OUTPUT

Panos reads it from the disc when it starts, and cannot go on without it. Its source has the file as a C string.
"""

import ast
import re
import sys


def main(source, output):
	with open(source, encoding="ascii") as file:
		lines = re.findall(r'"(?:[^"\\]|\\.)*"', file.read())
	if not lines:
		raise SystemExit(f"{source}: there is no text in it")
	with open(output, "wb") as file:
		file.write(ast.literal_eval("b" + " b".join(lines)))


if __name__ == "__main__":
	main(*sys.argv[1:])
