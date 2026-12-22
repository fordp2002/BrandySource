#!/usr/bin/env python3
"""make_master.py - makes a saved Master 128 for Beebium that starts with its hard disc

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    make_master.py MACHINE

MACHINE ends in .beebium-machine. A Master keeps its settings in battery-backed memory, and Beebium's
is set for floppy discs, so this types the *CONFIGURE commands for a hard disc, once.
"""

import os
import subprocess
import sys

from beeb import BEEBIUM, HOSTS, Beeb, free_port

# BASIC's, or the operating system's when the Master is already set for a hard disc, as it has none here
PROMPTS = (">", "*")


def main(machine):
	if not os.path.exists(machine):
		subprocess.check_call([os.path.join(BEEBIUM, HOSTS["master"]), "create-machine", "--output", machine])
	beeb = Beeb(free_port(), None, machine.removesuffix(".beebium-machine") + ".log", machine=machine, ours=False,
		prompt=PROMPTS)
	try:
		for setting, shown in (("HARD", "Hard"), ("DIR", "Directory")):
			beeb.type("*CONFIGURE " + setting)
			beeb.type("*STATUS " + setting)
			beeb.wait_for(lambda text: text.endswith(tuple(f"*STATUS {setting}\n{shown}\n{prompt}" for prompt in PROMPTS)))
	finally:
		beeb.close()


if __name__ == "__main__":
	main(sys.argv[1])
