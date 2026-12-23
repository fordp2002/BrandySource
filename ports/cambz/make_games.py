#!/usr/bin/env python3
"""make_games.py - puts CambZ and the games that come with it in the directory GAMES of a hard disc

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
Licence: GPL-3.0

    make_games.py IMAGE PROGRAM CAMBZ OUTPUT

PROGRAM is CambZ compiled for a co-processor, with its name and addresses as make_adfs.py wants them. CAMBZ is
its source, as cloned from GitHub. The pictures are made in the directory OUTPUT, by CambZ's own
tools/cambz_disc/picture.py. What else is on the disc is kept, with any saved games.
"""

import sys
import tomllib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import make_adfs


def main(image, program, cambz, output):
	cambz = Path(cambz)
	output = Path(output)
	sys.path.insert(0, str(cambz / "tools"))
	from cambz_disc import picture
	from PIL import Image

	def make_picture(name, source, *how):
		result = output / name
		result.write_bytes(picture.title_file(picture.screen_image(Image.open(source), *how)[0])[0])
		return result

	output.mkdir(parents=True, exist_ok=True)
	title = make_picture("title", cambz / "docs/images/CambZ Punting Beneath King's College.png", "threshold", "stretch")
	files = [program, f"{title},GAMES._dat.title"]
	for path in sorted(cambz.glob("games/*/game.toml")):
		game = tomllib.loads(path.read_text(encoding="utf-8"))
		name = game["name"].upper()
		files.append(f"{path.parent / game['story']},GAMES.{name}")
		if "art" in game:
			made = make_picture(name, path.parent / game["art"], game.get("dither", "auto"), game.get("fit", "pad"))
			files.append(f"{made},GAMES._pic.{name}")
	make_adfs.main([image] + files)


if __name__ == "__main__":
	if len(sys.argv) != 5:
		raise SystemExit(__doc__)
	main(*sys.argv[1:])
