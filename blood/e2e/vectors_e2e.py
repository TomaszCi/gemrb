#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Scenarios T59, T93, T114, T123, T175, T203, T331, T427, T548, T623 and T624 of openspec/specs: the committed vectors come from the C++ code.

    vectors_e2e.py path/to/blood_vectors [--update | --once]

--update writes the vectors to gemrb/tests/resources/foundations, and the files that C++ saves
to gemrb/tests/resources/formats/expected, instead of comparing them. --once leaves out the second run under load (T624), for the work on a stage:
the gate runs without it.
"""

import os
import subprocess
import sys
import tempfile
import unittest
from itertools import zip_longest

from core_tests import engine_folder

HERE = os.path.dirname(os.path.abspath(__file__))
VECTORS = os.path.join(HERE, "../../gemrb/tests/resources/foundations")
# the program writes them next to the folder of the vectors
SAVED = "../formats/expected"
PROGRAM = os.path.abspath(sys.argv[1])
BUILD = os.path.dirname(os.path.dirname(PROGRAM))
WORLD = ["known_differences_world.txt", "world.txt", "world_ticks.txt"]
# seconds, for each process: the world takes about 180, and the second run has a loaded machine
LIMIT = 480


def generate(directory):
	"""Runs the two parts of the program at the same time, each with an engine folder of its own."""
	with tempfile.TemporaryDirectory() as engines:
		processes = []
		try:
			for part in ("world", "others"):
				engine = os.path.join(engines, part)
				os.mkdir(engine)
				processes.append(subprocess.Popen([PROGRAM, os.path.abspath(directory), part], cwd=engine_folder(engine, BUILD),
					env=dict(os.environ, TMPDIR=engine), stdout=subprocess.DEVNULL))
			for process in processes:
				if process.wait(LIMIT) != 0:
					raise subprocess.CalledProcessError(process.returncode, process.args)
		finally:
			for process in processes:
				process.kill()
				process.wait()


def read(directory):
	files = {}
	for name in os.listdir(directory):
		with open(os.path.join(directory, name), "rb") as f:
			files[name] = f.read()
	return files


class VectorsTest(unittest.TestCase):
	@classmethod
	def setUpClass(cls):
		cls.fresh, cls.saved = cls.run_program()
		if "--once" in sys.argv:
			cls.again, cls.saved_again = cls.fresh, cls.saved
			return
		load = [subprocess.Popen([sys.executable, "-c", "while True: pass"]) for _ in range(4)]
		try:
			cls.again, cls.saved_again = cls.run_program()
		finally:
			for process in load:
				process.kill()
				process.wait()

	@staticmethod
	def run_program():
		with tempfile.TemporaryDirectory() as directory:
			vectors = os.path.join(directory, "foundations")
			os.mkdir(vectors)
			generate(vectors)
			return read(vectors), read(os.path.join(vectors, SAVED))

	def compare(self, fresh, committed):
		self.assertTrue(fresh)
		self.assertEqual(sorted(fresh), sorted(committed))
		# names each file that differs, not only the first one
		for name, content in fresh.items():
			with self.subTest(name):
				lines = zip_longest(content.split(b"\n"), committed[name].split(b"\n"))
				for number, (new, old) in enumerate(lines, 1):
					if new != old:
						self.fail(f"line {number}: {str(new)[:200]} is not {str(old)[:200]}")

	def test_T59_vectors_are_current(self):
		self.compare(self.fresh, read(VECTORS))

	def test_T623_world_is_current(self):
		self.compare({name: self.fresh[name] for name in WORLD}, {name: read(VECTORS)[name] for name in WORLD})

	def test_T624_same_under_load(self):
		self.compare(self.again, self.fresh)
		self.compare(self.saved_again, self.saved)

	def test_T624_no_shared_cache(self):
		# Engines that share it crash only in some runs, so the vectors would seldom show it.
		with tempfile.TemporaryDirectory() as directory:
			for part in ("world", "others"):
				engine = os.path.join(directory, part)
				os.mkdir(engine)
				with open(os.path.join(engine_folder(engine, BUILD), "../../tester.cfg")) as f:
					self.assertEqual([line.strip() for line in f if line.startswith("CachePath")], [f"CachePath = {engine}/cache"])

	def test_T548_movies(self):
		movies = self.fresh["movies.txt"]
		self.assertEqual(movies, read(VECTORS)["movies.txt"])
		# Keep the raw C++ exceptions distinct from the four display markers.
		self.assertIn(b"D814 unsigned silence 0 0 0\n", movies)
		self.assertIn(b"Bink skipped 1 copies 3 feeds 4\n", movies)
		def section(name):
			return movies.decode("ascii").split(f"[{name}]\n")[1].split("\n[")[0].splitlines()
		for name in ("index", "rgb", "bars", "green", "delta1", "delta2", "wrap8", "wrap16"):
			rows = section(name)
			self.assertEqual([row.split()[0] for row in rows[1:5]], ["1", "2", "3", "4"])
			self.assertIn("D816 " + rows[4].split(" | ")[0][2:], rows[5:])
			self.assertIn("D817 feeds before first wait 2", rows[5:])
		# D812: C++ decodes the whole blocks, 960 samples, whatever size a packet states.
		for name in ("count", "spare"):
			self.assertEqual([row.split(" | ")[1].split()[2] for row in section(name)[1:5]], ["960"] * 4)
		# D819: solo starts with the picture of bars, but C++ loses it.
		self.assertNotEqual(section("solo")[1].split(" | ")[0], section("bars")[1].split(" | ")[0])
		self.assertEqual(movies, self.again["movies.txt"])

	def test_T203_saved_files_are_current(self):
		self.compare(self.saved, read(os.path.join(VECTORS, SAVED)))


if __name__ == "__main__":
	if "--update" in sys.argv:
		generate(VECTORS)
	else:
		unittest.main(argv=sys.argv[:1], verbosity=2)
