#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Scenarios T59, T93, T114, T123, T175, T203, T331 and T427 of openspec/specs: the committed vectors come from the C++ code.

    vectors_e2e.py path/to/blood_vectors [--update]

--update writes the vectors to gemrb/tests/resources/foundations, and the files that C++ saves
to gemrb/tests/resources/formats/expected, instead of comparing them.
"""

import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
VECTORS = os.path.join(HERE, "../../gemrb/tests/resources/foundations")
# the program writes them next to the folder of the vectors
SAVED = "../formats/expected"
PROGRAM = os.path.abspath(sys.argv[1])


def generate(directory):
	# like the C++ tests, it looks for ../../tester.cfg
	subprocess.run([PROGRAM, os.path.abspath(directory)], cwd=os.path.join(os.path.dirname(PROGRAM), "core"),
		check=True, timeout=120, stdout=subprocess.DEVNULL)


def read(directory):
	files = {}
	for name in os.listdir(directory):
		with open(os.path.join(directory, name), "rb") as f:
			files[name] = f.read()
	return files


class VectorsTest(unittest.TestCase):
	@classmethod
	def setUpClass(cls):
		with tempfile.TemporaryDirectory() as directory:
			vectors = os.path.join(directory, "foundations")
			os.mkdir(vectors)
			generate(vectors)
			cls.fresh = read(vectors)
			cls.saved = read(os.path.join(vectors, SAVED))

	def compare(self, fresh, committed):
		self.assertTrue(fresh)
		self.assertEqual(sorted(fresh), sorted(committed))
		for name, content in fresh.items():
			self.assertEqual(content, committed[name], name)

	def test_T59_vectors_are_current(self):
		self.compare(self.fresh, read(VECTORS))

	def test_T203_saved_files_are_current(self):
		self.compare(self.saved, read(os.path.join(VECTORS, SAVED)))

	def test_T59_refuses_to_build_with_blood(self):
		build = subprocess.run([os.environ.get("CXX", "c++"), "-fsyntax-only", "-DUSE_BLOOD", os.path.join(HERE, "Vectors.cpp")],
			stderr=subprocess.PIPE)
		self.assertNotEqual(build.returncode, 0)
		self.assertIn(b"build without USE_BLOOD", build.stderr)


if __name__ == "__main__":
	if "--update" in sys.argv:
		generate(VECTORS)
	else:
		unittest.main(argv=sys.argv[:1], verbosity=2)
