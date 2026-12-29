# CambZ on our co-processors

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.

[CambZ](https://github.com/rob-smallshire/cambz) is Robert Smallshire's Z-machine interpreter: it plays Infocom's
text adventures and others in the same form, versions 1 to 5. It was written for Panos on the 32016 Second Processor.
Here its source is compiled, unchanged, for our co-processors, and `panos.c` stands in for the parts of Panos that it uses.

## Playing

	make CPU=m68k cambz
	make CPU=m68k MODEL=68030 run

The first puts CambZ and its 13 games in the directory `GAMES` of `build/m68k/brandy.dat`. It gets CambZ's source
from GitHub, and Pillow, which makes the pictures. At the co-processor's `*` prompt:

	DIR GAMES
	CAMBZ ADVENT

Press the space bar after the picture. The games are `ADVENT`, `BALANCE`, `CATSEYE`, `CURSES`, `DEJAVU`, `GAME905`,
`MINSTER`, `MOONGLO`, `PHOTOPI`, `SAMEGAM`, `SHADE`, `ZOKOBAN` and `ZSNAKE`.

- `SAVE` asks for a file name, such as `MYGAME`. Do not use a game's own name, or the game is written over.
- Making the disc again keeps your saved games, and any stories you have added.
- To add a story of your own:
  `python3 tools/make_adfs.py build/m68k/brandy.dat zork1.z3,GAMES.ZORK1`, with the BBC not running.
- Panos keeps a file `NAME-TYPE` as `NAME` in the directory `_TYPE`, and so does this. A story's picture is `_pic.NAME`.

Any of the CPUs will do in place of `m68k`. On all but the 32016 and Pico 2 it can also run [under Panos itself](../panos/README.md), without `panos.c`.

## What has been tried

CambZ's five transcripts, and the CZECH and Praxix tests of a Z-machine, give the output that CambZ expects on
an emulated 68030, with and without a 68882, and on a 68000, ARM2, 32016, Pico 2, PiTubeDirect's Native ARM and amd64. On the 68030, `ADVENT`,
`CURSES` and `ZSNAKE` have also been played a little, with their pictures, and with games saved and `ADVENT`'s restored.
Nothing has been tested outside Beebium.

CambZ's own changes have the MIT licence, but no licence is stated for the InfoTaskForce interpreter that it is based on, so neither its
source nor a compiled copy is kept here.
