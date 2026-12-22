#!/usr/bin/env python3
"""make_help.py - makes the file BHELP, the text of BASIC's HELP command

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    make_help.py COMMANDS.C BHELP

The text comes from Matrix Brandy's own source, where detailed_help() has it as strings. Each entry in
the file begins with a line of "*" and its keywords, with a space after each. Lines end with a carriage
return, so that *TYPE shows the file properly on a BBC.
"""

import re
import sys

LONGEST = 250				# Of a line. detailed_help() has room for 255
TEST = r'!strncmp\(cmd,\s*"[^"]+",\s*\d+\s*\)'
ENTRY = re.compile(rf'if\s*\(({TEST}(?:\s*\|\|\s*{TEST})*)\)\s*\{{(.*?)\n  \}}', re.S)
ESCAPES = {"r": "\r", "n": "\n", '"': '"', "\\": "\\", "\n": ""}


def text_of(literal):
	"""What printf() shows for a string in C."""
	text = re.sub(r"\\(.)", lambda match: ESCAPES[match[1]], literal, flags=re.S)
	if re.search(r"%(?!%)", text.replace("%%", "")):
		raise SystemExit(f"This would need something to put in it: {text}")
	return text.replace("%%", "%")


def entries(source):
	"""Each entry's keywords and text."""
	start = source.rindex("static void detailed_help(char *cmd) {")		# The first is ours, which reads the file
	body = source[start:source.index("\n}\n", start)]
	body = re.sub(r"#ifdef DEBUG\n.*?#endif\n", "", body, flags=re.S)
	found = [
		(re.findall(r'"([^"]+)"', match[1]), "".join(map(text_of, re.findall(r'"((?:[^"\\]|\\.)*)"', match[2], re.S))))
		for match in ENTRY.finditer(body)
	]
	# Every entry must have been recognised
	if len(found) < 100 or sum(len(keywords) for keywords, _ in found) != body.count("strncmp("):
		raise SystemExit("detailed_help() is not as this expects")
	return found


def main(source, output):
	with open(source, encoding="latin-1", newline="") as file:
		found = entries(file.read())
	lines = []
	for keywords, text in found:
		lines.append("* " + "".join(keyword + " " for keyword in keywords))
		lines.extend(text.replace("\r", "").split("\n"))
		if any(line.startswith("*") for line in text.split("\n")):
			raise SystemExit(f"A line of {keywords[0]} begins with '*'")
	if max(map(len, lines)) > LONGEST:
		raise SystemExit("A line is too long")
	with open(output, "w", encoding="ascii", newline="") as file:
		file.write("".join(line + "\r" for line in lines))


if __name__ == "__main__":
	if len(sys.argv) != 3:
		sys.exit(__doc__)
	main(*sys.argv[1:])
