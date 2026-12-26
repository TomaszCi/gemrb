#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Scenario T58 of openspec/specs/blood-c-bridge: the C++ tests pass in both builds.

Needs a display (xvfb-run) and two complete builds with USE_TESTS=ON, the first one without
USE_BLOOD and GEMRB_TRACE, the second one with USE_BLOOD=ON:
    builds_e2e.py build/default build/blood
"""

import re
import subprocess
import sys
import unittest

DEFAULT, BLOOD = sys.argv[1:3]
TESTS = {"Test_gemrb_core", "Test_2DAImporter", "Test_BMPImporter", "Test_IDSImporter", "Test_INIImporter",
	"Test_PVRZImporter", "Test_SDLAudio"}


def run(*command, cwd=None):
	result = subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
	return result.returncode, result.stdout.decode(errors="replace")


class BuildsTest(unittest.TestCase):
	def ctest(self, build):
		code, output = run("ctest", "--output-on-failure", cwd=build)
		self.assertEqual(code, 0, output[-4000:])
		return set(re.findall(r"Test +#\d+: (\S+) .*Passed", output))

	def test_T58_default_build(self):
		self.assertEqual(self.ctest(DEFAULT), TESTS)
		code, symbols = run("nm", f"{DEFAULT}/gemrb/core/libgemrb_core.so")
		self.assertEqual(code, 0, symbols)
		self.assertNotIn("gemrb_blood_", symbols)

	def test_T58_blood_build(self):
		self.assertLessEqual(TESTS | {"Test_blood_bridge"}, self.ctest(BLOOD))


if __name__ == "__main__":
	unittest.main(argv=sys.argv[:1], verbosity=2)
