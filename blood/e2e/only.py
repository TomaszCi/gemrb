#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Runs single sections of the world vectors, four at once, and shows where their files are.

    only.py path/to/blood_vectors <output directory> <part of a section name>...

For work on the vectors. The files hold only these sections, so never copy them over the committed ones.
"""

import os
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

from core_tests import engine_folder

# seconds, for each name
LIMIT = 120


def run(program, base, name):
	out = os.path.join(base, name.strip().replace(" ", "_"))
	shutil.rmtree(out, ignore_errors=True)
	os.makedirs(os.path.join(out, "foundations"))
	start = time.time()
	with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as engine, open(os.path.join(out, "log"), "w") as log:
		process = subprocess.Popen([program, os.path.join(out, "foundations"), "world"],
			cwd=engine_folder(engine, os.path.dirname(os.path.dirname(program))),
			env=dict(os.environ, TMPDIR=engine, WORLD_SECTIONS=name), stdout=log, stderr=log, start_new_session=True)
		try:
			status = process.wait(LIMIT)
		except subprocess.TimeoutExpired:
			status = f"none after {LIMIT} s"
		# the sections are processes of their own
		try:
			os.killpg(process.pid, signal.SIGKILL)
		except ProcessLookupError:
			pass
		process.wait()
	written = sum(os.path.getsize(os.path.join(out, "foundations", f)) for f in os.listdir(os.path.join(out, "foundations")))
	return name, status, written, time.time() - start, out


def main():
	program, base, names = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), sys.argv[3:]
	failed = False
	with ThreadPoolExecutor(4) as pool:
		for name, status, written, seconds, out in pool.map(lambda name: run(program, base, name), names):
			failed |= status != 0 or not written
			print(f"{name!r}: exit status {status}, {written} bytes, {seconds:.0f} s, {out}")
			if status != 0:
				with open(os.path.join(out, "log"), errors="replace") as log:
					print(log.read()[-2000:])
	return failed


if __name__ == "__main__":
	sys.exit(main())
