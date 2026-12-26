#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Scenarios T48 and T49 of openspec/specs/blood-constants, for blood/ie/generate.py."""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ACID = r"(?m)^(#define DAMAGE_ACID +)1$"


def check(*args):
	run = subprocess.run([sys.executable, os.path.join(ROOT, "blood/ie/generate.py"), "--check", *args],
		stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
	return run.returncode, run.stdout.decode()


def check_changed(replacement):
	"""Checks a copy of the headers with another line for DAMAGE_ACID."""
	with tempfile.TemporaryDirectory() as root:
		for part in ("gemrb/includes", "gemrb/core"):
			shutil.copytree(os.path.join(ROOT, part), os.path.join(root, part), ignore=shutil.ignore_patterns("*.cpp"))
		path = os.path.join(root, "gemrb/includes/damages.h")
		with open(path) as f:
			text, count = re.subn(ACID, replacement, f.read())
		assert count == 1, "DAMAGE_ACID is not where the test expects it"
		with open(path, "w") as f:
			f.write(text)
		return check("--root", root)


class GenerateTest(unittest.TestCase):
	def test_T48_constants_are_current(self):
		code, output = check()
		self.assertEqual(code, 0, output)

	def test_T49_changed_value_is_noticed(self):
		code, output = check_changed(r"\g<1>3")
		self.assertEqual(code, 1, output)
		self.assertIn("DAMAGE_ACID", output)

	def test_T49_missing_constant_is_noticed(self):
		code, output = check_changed("")
		self.assertEqual(code, 1, output)
		self.assertIn("DAMAGE_ACID", output)


if __name__ == "__main__":
	unittest.main(verbosity=2)
