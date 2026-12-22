#!/usr/bin/env python3
"""run.py - starts a Master 128 with the CoPro ROM, and Beebium's window to use it

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    run.py DISC [--machine MACHINE] [--host b [--no-gxr]] [--floppy FLOPPY] [--no-window] [--port PORT]

DISC is the hard disc, a .dat file, and MACHINE the saved Master that make_master.py makes. Type
*BRANDY to start Brandy. A floppy disc is ADFS's drive 4. A Model B has
the Graphics Extension ROM, turned on, unless --no-gxr is given.
Without a window it runs until Control-C, and any Beebium client may connect to the port.
"""

import argparse
import subprocess
import sys
import time

from beeb import connect, server_command, turn_on_gxr


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("disc")
	parser.add_argument("--machine")
	parser.add_argument("--floppy")
	parser.add_argument("--host", choices=["master", "b"], default="master")
	parser.add_argument("--no-gxr", action="store_true")
	parser.add_argument("--no-window", action="store_true")
	parser.add_argument("--port", type=int, default=48875)
	options = parser.parse_args()
	machine = options.machine if options.host == "master" else None
	gxr = options.host == "b" and not options.no_gxr
	command = server_command(options.port, options.disc, machine, options.floppy, host=options.host, gxr=gxr)
	server = subprocess.Popen(command, stdin=subprocess.DEVNULL)
	try:
		if gxr:
			turn_on_gxr(connect(options.port, server))
		if options.no_window:
			return server.wait()
		time.sleep(1)
		if server.poll() is not None:
			return server.returncode
		return subprocess.call(["beebium", "--new-instance", "--connect", f"localhost:{options.port}"])
	except KeyboardInterrupt:
		return 0
	finally:
		server.terminate()
		server.wait()


if __name__ == "__main__":
	sys.exit(main())
