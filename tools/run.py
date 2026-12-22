#!/usr/bin/env python3
"""run.py - starts a BBC Micro with the CoPro ROM, and Beebium's window to use it

Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
Licence: GPL-3.0

    run.py DISC [--no-window] [--port PORT]

Type *ADFS, then *BRANDY. Brandy takes half a minute to load at the speed of a real floppy disc.
Without a window it runs until Control-C, and any Beebium client may connect to the port.
"""

import argparse
import subprocess
import sys
import time

from beeb import server_command


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("disc")
	parser.add_argument("--no-window", action="store_true")
	parser.add_argument("--port", type=int, default=48875)
	options = parser.parse_args()
	server = subprocess.Popen(server_command(options.port, options.disc), stdin=subprocess.DEVNULL)
	try:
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
