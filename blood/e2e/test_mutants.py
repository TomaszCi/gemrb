#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Tests mutants.py with a program in place of `blood`, so nothing is compiled."""

import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))

# the first test sees `one`, all tests together also see `two`
BLOOD = """#!/bin/sh
echo "$@" >> "$CALLS"
code=$(cat a.blood)
failed=0
case $code in *broken*) echo "no such name"; exit 1 ;; esac
case $code in *"one = 1"*) ;; *) failed=1 ;; esac
case "$*" in *-k*) ;; *) case $code in *"two = 2"*) ;; *) failed=1 ;; esac ;; esac
echo "listed=0 picked=1 executed=1 passed=$((1 - failed)) failed=$failed skipped=0 refused=0"
exit $failed
"""


class MutantsTest(unittest.TestCase):
	def setUp(self):
		folder = tempfile.TemporaryDirectory()
		self.addCleanup(folder.cleanup)
		self.base = folder.name
		self.root = os.path.join(self.base, "root")
		os.makedirs(self.root)
		self.write("root/a.blood", "one = 1\ntwo = 2\nthree = 3\n")
		self.write("root/a_tests.blood", 'test "T1 one"\n')
		self.write("blood", BLOOD)
		os.chmod(os.path.join(self.base, "blood"), 0o755)
		subprocess.run(["git", "init", "-q", self.root], check=True)

	def write(self, name, text):
		with open(os.path.join(self.base, name), "w") as file:
			file.write(text)

	def run_list(self, *changes):
		self.write("calls", "")
		self.write("list", repr([{"name": f"m{i}", "what": "x", "file": "a.blood", "old": old, "new": new, "first": "T1",
			"tests": ["a_tests.blood"]} for i, (old, new) in enumerate(changes)]))
		done = subprocess.run([sys.executable, os.path.join(HERE, "mutants.py"), os.path.join(self.base, "list")], cwd=self.root,
			env=dict(os.environ, PATH=self.base + os.pathsep + os.environ["PATH"], CALLS=os.path.join(self.base, "calls")),
			stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
		with open(os.path.join(self.base, "calls")) as calls:
			return done.returncode, done.stdout, calls.read().splitlines()

	def test_results(self):
		status, out, calls = self.run_list(("one = 1", "one = 0"), ("two = 2", "two = 0"), ("three = 3", "three = 0"), ("three = 3", "broken"))
		self.assertEqual([line.split("\t")[1] for line in out.splitlines() if "\t" in line], ["caught", "caught", "SURVIVED", "not run"])
		self.assertIn("2 caught, 1 SURVIVED, 1 not run", out)
		self.assertEqual(status, 1)
		# all tests without a change, then 1, 2, 2 and 1 runs
		self.assertEqual(["-k" in call for call in calls], [False, True, True, False, True, False, True])
		self.assertTrue(all("-x" in call for call in calls[1:]))
		with open(os.path.join(self.root, "a.blood")) as code:
			self.assertEqual(code.read(), "one = 1\ntwo = 2\nthree = 3\n")

	def test_all_caught(self):
		self.assertEqual(self.run_list(("one = 1", "one = 0"))[0], 0)

	def test_refused_lists(self):
		for changes in ([], [("one = 1", "one = 0")] * 41, [("four", "five")], [(" = ", " + ")]):
			status, _, calls = self.run_list(*changes)
			self.assertEqual((status, calls), (2, []))

	def test_failing_tests(self):
		self.write("root/a.blood", "one = 7\ntwo = 2\nthree = 3\n")
		status, out, calls = self.run_list(("three = 3", "three = 0"))
		self.assertEqual((status, len(calls)), (2, 1), out)


if __name__ == "__main__":
	unittest.main()
