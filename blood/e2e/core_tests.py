#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Runs the C++ tests of the core in 4 parts at the same time.

    xvfb-run -a core_tests.py path/to/build

Fails if a part fails, or if the parts together did not run all tests.
"""

import os
import re
import subprocess
import sys
import tempfile

PARTS = 4
# A round that adds or removes C++ tests changes the number.
TESTS = 248
# seconds, for each part
LIMIT = 120


def engine_folder(directory, build):
	"""Makes the folders for one engine in directory and returns the one to run it in.

	The engine looks for ../../tester.cfg, and empties its CachePath when it starts and ends,
	so engines that run at the same time must not share one.
	"""
	directory = os.path.abspath(directory)
	with open(os.path.join(build, "tester.cfg")) as f:
		config = f.read()
	with open(os.path.join(directory, "tester.cfg"), "w") as f:
		f.write(f"{config}\nCachePath = {directory}/cache\nSavePath = {directory}/save\n")
	folder = os.path.join(directory, "x", "core")
	os.makedirs(folder)
	os.symlink(os.path.abspath(os.path.join(build, "gemrb", "core", "tests")), os.path.join(folder, "tests"))
	return folder


def run_part(build, directory, part):
	os.mkdir(directory)
	folder = engine_folder(directory, build)
	log = open(os.path.join(directory, "log"), "w+", errors="replace")
	env = dict(os.environ, GTEST_TOTAL_SHARDS=str(PARTS), GTEST_SHARD_INDEX=str(part))
	return subprocess.Popen([os.path.join(build, "gemrb", "Test_gemrb_core")], cwd=folder, env=env,
		stdout=log, stderr=subprocess.STDOUT), log


def main():
	build = os.path.abspath(sys.argv[1])
	count = passed = skipped = 0
	failed = False
	with tempfile.TemporaryDirectory() as directory:
		runs = [run_part(build, os.path.join(directory, str(part)), part) for part in range(PARTS)]
		for part, (process, log) in enumerate(runs):
			try:
				status = process.wait(LIMIT)
			except subprocess.TimeoutExpired:
				process.kill()
				process.wait()
				status = f"none after {LIMIT} s"
			log.seek(0)
			text = log.read()
			log.close()
			if status != 0:
				failed = True
				print(f"{text}\npart {part}: exit status {status}", file=sys.stderr)
			ran = re.search(r"^\[=+\] (\d+) tests? from .* ran\.", text, re.M)
			count += int(ran[1]) if ran else 0
			passed += sum(map(int, re.findall(r"^\[  PASSED  \] (\d+) test", text, re.M)))
			skipped += sum(map(int, re.findall(r"^\[  SKIPPED \] (\d+) test", text, re.M)))
	print(f"{count} tests, {passed} passed, {skipped} skipped")
	if count != TESTS:
		failed = True
		print(f"{TESTS} tests were expected", file=sys.stderr)
	return failed


if __name__ == "__main__":
	sys.exit(main())
