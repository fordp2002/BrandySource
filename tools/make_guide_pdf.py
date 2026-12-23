#!/usr/bin/env python3
"""make_guide_pdf.py - makes a PDF of the user guide, or of another of our documents

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
Licence: GPL-3.0

    make_guide_pdf.py DOCUMENT.md OUTPUT.pdf

It needs markdown-it-py, and Chrome or Chromium: the first of the usual names that is installed, or what the
environment's CHROME says. Links to other files of ours become links to them on GitHub.
"""

import html
import os
import posixpath
import re
import shutil
import subprocess
import sys
import tempfile
import textwrap

from markdown_it import MarkdownIt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GITHUB = "https://github.com/fordp2002/BrandySource/blob/main/"
BROWSERS = ("google-chrome", "chromium", "chromium-browser")

STYLE = """
@page { size: A4; margin: 20mm 20mm 22mm;
	@bottom-left { content: "TITLE"; font: 8.5pt "Liberation Sans", Arial, sans-serif; color: #666 }
	@bottom-right { content: counter(page); font: 8.5pt "Liberation Sans", Arial, sans-serif; color: #666 } }
body { font: 10.5pt/1.45 "Liberation Sans", Arial, sans-serif; color: #111; margin: 0 }
h1, h2, h3 { line-height: 1.2; break-after: avoid }
h1 { font-size: 25pt; margin: 0 0 4mm }
h2 { font-size: 17pt; margin: 11mm 0 4mm; padding-bottom: 1.5mm; border-bottom: 1.5pt solid #b3261e }
h3 { font-size: 12.5pt; margin: 7mm 0 2mm }
p, ul, ol { margin: 0 0 3mm; orphans: 3; widows: 3 }
li { margin-bottom: 1.2mm }
a { color: #0b57a4; text-decoration: none }
code, pre { font-family: "DejaVu Sans Mono", monospace }
code { font-size: 8.8pt; background: #f1f1f1; padding: 0 0.8mm; border-radius: 0.8mm; overflow-wrap: break-word }
p code, li code { white-space: nowrap }
pre { background: #f5f5f5; border-left: 2pt solid #bbb; padding: 2.5mm 3mm; margin: 0 0 4mm; tab-size: 4;
	white-space: pre-wrap; break-inside: avoid }
pre code, li pre code { white-space: pre-wrap; font-size: 8.3pt; line-height: 1.4; background: none; padding: 0 }
table { border-collapse: collapse; width: 100%; margin: 0 0 4mm; font-size: 9.5pt }
th, td { border: 0.5pt solid #bbb; padding: 1.5mm 2mm; text-align: left; vertical-align: top }
th { background: #eee }
thead { display: table-header-group }
tr { break-inside: avoid }
.leads { break-after: avoid }
"""


def github_link(target, directory):
	"""A link as the PDF needs it."""
	if target.startswith("#") or re.match(r"[a-z]+:", target):
		return target
	return GITHUB + posixpath.normpath(posixpath.join(directory, target))


def make_page(text, directory):
	"""The document as a web page. Its headings have the names that GitHub gives them, for links to them."""
	markdown = MarkdownIt("commonmark").enable("table")
	tokens = markdown.parse(text)
	title = ""
	names = {}
	for token, content in zip(tokens, tokens[1:] + tokens[-1:]):
		if token.type == "heading_open":
			title = title or content.content
			plain = "".join(child.content for child in content.children)
			name = re.sub(r"[^\w\- ]", "", plain.lower()).replace(" ", "-")
			names[name] = names.get(name, -1) + 1
			token.attrSet("id", f"{name}-{names[name]}" if names[name] else name)
		if token.type == "code_block":	# Those in lists have a few spaces left of their tabs
			token.content = textwrap.dedent(token.content.expandtabs(4))
	for token, content in zip(tokens, tokens[1:]):
		if token.type == "paragraph_open" and content.content.rstrip("*").endswith(":"):
			token.attrSet("class", "leads")		# Kept on the same page as what it introduces
	identifiers = {token.attrGet("id") for token in tokens if token.type == "heading_open"}
	for token in tokens:
		for child in token.children or []:
			if child.type == "link_open":
				target = child.attrGet("href")
				if target.startswith("#") and target[1:] not in identifiers:
					raise SystemExit(f"{target}: no such heading")
				child.attrSet("href", github_link(target, directory))
	body = markdown.renderer.render(tokens, markdown.options, {})
	return (f'<!DOCTYPE html><html lang="en-GB"><meta charset="utf-8"><title>{html.escape(title)}</title>'
		f"<style>{STYLE.replace('TITLE', title)}</style><body>{body}</body></html>")


def main(document, output):
	browser = os.environ.get("CHROME") or next(filter(None, map(shutil.which, BROWSERS)), None)
	if browser is None:
		raise SystemExit("Install Chrome or Chromium, or say where it is with CHROME=")
	with open(document, encoding="utf-8") as file:
		page = make_page(file.read(), os.path.relpath(os.path.dirname(os.path.abspath(document)), ROOT))
	with tempfile.TemporaryDirectory() as work:
		path = os.path.join(work, "page.html")
		with open(path, "w", encoding="utf-8") as file:
			file.write(page)
		made = os.path.join(work, "page.pdf")
		subprocess.run([browser, "--headless", "--disable-gpu", f"--user-data-dir={work}/profile", "--no-pdf-header-footer",
			"--generate-pdf-document-outline", f"--print-to-pdf={made}", "file://" + path], check=True, timeout=100,
			stderr=subprocess.DEVNULL)
		shutil.copyfile(made, output)


if __name__ == "__main__":
	if len(sys.argv) != 3:
		raise SystemExit(__doc__)
	main(*sys.argv[1:])
