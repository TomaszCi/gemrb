#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Scenario T54 of openspec/specs/blood-c-bridge: the demo plays the same with Blood.

Needs a display (xvfb-run), nm, and two builds with GEMRB_TRACE=ON, the second one with USE_BLOOD=ON:
    bridge_e2e.py cpp/gemrb cpp/plugins blood/gemrb blood/plugins
"""

import glob
import os
import re
import subprocess
import sys
import unittest
from concurrent.futures import ThreadPoolExecutor

import trace_e2e
from trace_e2e import CLICKS, Session

ENGINES = [tuple(map(os.path.abspath, sys.argv[i:i + 2])) for i in (1, 3)]
INPUTS = {seed: CLICKS.replace("seed 7", f"seed {seed}") for seed in (7, 8)}
# the files that call Blood, and what only their C++ branch needs
PORTED = {"RNG.cpp.o": "mersenne_twister", "MurmurHash.cpp.o": None, "Strings/StringConversion.cpp.o": r"\biconv"}


def symbols(path):
	return subprocess.run(["nm", "-C", path], check=True, stdout=subprocess.PIPE).stdout.decode()


class BridgeTest(unittest.TestCase):
	@classmethod
	def setUpClass(cls):
		cls.runs = []
		for engine, plugins in ENGINES:
			trace_e2e.ENGINE, trace_e2e.PLUGINS = engine, plugins
			with ThreadPoolExecutor(2) as pool:
				cls.runs.append(dict(zip(INPUTS, pool.map(Session, INPUTS.values()))))

	def test_T54_traces_are_identical(self):
		cpp, blood = self.runs
		for seed in INPUTS:
			for run in (cpp[seed], blood[seed]):
				self.assertEqual(run.code, 0, run.log[-2000:])
				self.assertTrue(any(int(n) for n in re.findall(r"(?m)^\d+ T time=\d+ rng=(\d+):", run.trace)), "no random draws")
			self.assertTrue(cpp[seed].trace == blood[seed].trace, f"the traces of seed {seed} differ")
		self.assertNotEqual(cpp[7].trace, cpp[8].trace)

	# Equal traces say nothing if both engines run the C++ code, so look at the object files.
	def objects(self, build):
		directory = os.path.join(os.path.dirname(ENGINES[build][0]), "core/CMakeFiles/gemrb_core.dir")
		return {name: symbols(os.path.join(directory, name)) for name in PORTED}

	def test_T54_blood_engine_calls_blood(self):
		for name, text in self.objects(1).items():
			with self.subTest(name):
				self.assertRegex(text, r"(?m)^ +U gemrb_blood_")
				if PORTED[name]:
					self.assertNotRegex(text, PORTED[name])

	def test_T54_blood_engine_has_no_other_generator(self):
		root = os.path.dirname(ENGINES[1][0])
		paths = [path for part in ("core", "plugins") for path in glob.glob(f"{root}/{part}/**/*.o", recursive=True)]
		self.assertGreater(len(paths), 100)
		with ThreadPoolExecutor() as pool:
			users = [path for path, text in zip(paths, pool.map(symbols, paths)) if "mersenne_twister" in text]
		self.assertEqual([os.path.relpath(path, root) for path in users], [])

	def test_T54_default_engine_does_not_call_blood(self):
		for name, text in self.objects(0).items():
			with self.subTest(name):
				self.assertNotIn("gemrb_blood_", text)
				if PORTED[name]:
					self.assertRegex(text, PORTED[name])


if __name__ == "__main__":
	unittest.main(argv=sys.argv[:1], verbosity=2)
