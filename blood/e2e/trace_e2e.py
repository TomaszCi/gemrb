#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""End-to-end tests of GEMRB_TRACE: scenarios T9 to T15 of openspec/specs/engine-trace.

Plays the demo game. Needs a display (xvfb-run) and an engine built with GEMRB_TRACE=ON:
    trace_e2e.py path/to/gemrb path/to/plugins
"""

import os
import re
import subprocess
import sys
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ENGINE, PLUGINS = map(os.path.abspath, sys.argv[1:3])

FRAMES = 400
QUIT = f"{FRAMES} quit\n"
PLAYER = "PROTAGON"


def click(frame, x, y):
	return (f"{frame} mousemove {x} {y} 0 0 0 0 0\n"
		f"{frame + 2} mousedown {x} {y} 0 0 1 1 0\n"
		f"{frame + 4} mouseup {x} {y} 0 0 0 1 0\n")


IDLE = "seed 7\n" + QUIT
# "z" is not bound to anything in the demo
OTHERS = ("170 mousescroll 500 250 -3 5 0 0 0\n180 keydown 122 90 1\n181 keyup 122 90 1\n"
	"190 text 0 97 233 8364\n")
CLICKS = "seed 7\n" + click(60, 400, 300) + click(160, 500, 250) + OTHERS + QUIT

# the demo does not ask, it quits at the start of the next frame
CLOSE = "seed 7\n100 close\n"


class Session:
	"""One run of the engine, in its own directory."""

	def __init__(self, replay, record=False):
		self.dir = tempfile.TemporaryDirectory()
		path = lambda name: os.path.join(self.dir.name, name)
		with open(path("demo.cfg"), "w") as cfg:
			cfg.write("GameType=demo\nAudioDriver=none\nWidth=800\nHeight=600\nSkipIntroVideos=1\n"
				"PathfinderThreadsCount=0\n"
				f"GamePath={ROOT}/demo\nGemRBPath={ROOT}/gemrb\nPluginsPath={PLUGINS}\n"
				f"CachePath={path('cache')}\nSavePath={path('save')}\n")
		env = dict(os.environ, GEMRB_TRACE_FILE=path("trace"), GEMRB_REPLAY_FILE=path("input"))
		if replay is not None:
			with open(path("input"), "w") as f:
				f.write(replay)
		if record:
			env["GEMRB_RECORD_FILE"] = path("record")
		try:
			run = subprocess.run([ENGINE, "-c", path("demo.cfg")], env=env, timeout=60,
				stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
			self.code, self.log = run.returncode, run.stdout.decode(errors="replace")
		except subprocess.TimeoutExpired:
			self.code, self.log = None, "timeout"
		self.trace = self.read(path("trace"))
		self.record = self.read(path("record"))
		self.dir.cleanup()

	@staticmethod
	def read(path):
		if not os.path.exists(path):
			return ""
		with open(path) as f:
			return f.read()

	def positions(self, name):
		return set(re.findall(rf"^\d+ A \S+ \d+ {name} (-?\d+ -?\d+) ", self.trace, re.M))


class TraceTest(unittest.TestCase):
	@classmethod
	def setUpClass(cls):
		runs = {
			"idle": (IDLE,),
			"idle_again": (IDLE,),
			"other_seed": (IDLE.replace("seed 7", "seed 8"),),
			"clicks": (CLICKS, True),
			"close": (CLOSE + QUIT, True),
			"malformed": ("seed 7\n5 mousemove 1 2\n" + QUIT,),
			"missing": (None,),
		}
		with ThreadPoolExecutor(4) as pool:
			cls.runs = dict(zip(runs, pool.map(lambda args: Session(*args), runs.values())))

	def ok(self, name):
		run = self.runs[name]
		self.assertEqual(run.code, 0, run.log[-2000:])
		self.assertTrue(run.trace, "no trace written")
		return run

	def test_T9_demo_session_gives_a_trace(self):
		trace = self.ok("idle").trace
		ticks = re.findall(r"^(\d+) T time=\d+ rng=(\d+):[0-9a-f]{16}$", trace, re.M)
		self.assertGreater(len(ticks), 150)
		self.assertEqual([int(t) for t, _ in ticks], list(range(1, len(ticks) + 1)))
		self.assertTrue(any(int(draws) for _, draws in ticks))
		self.assertRegex(trace, r"(?m)^\d+ G GLOBAL \S+ -?\d+$")
		actors = re.findall(r"^\d+ A \S+ (\d+) \S+ (-?\d+ -?\d+) "
			r"stats=[0-9a-f]{16} fx=\d+:[0-9a-f]{16} q=\S+$", trace, re.M)
		self.assertGreater(len(set(actors)), len({actor for actor, _ in actors}), "no actor moved")

	def test_T10_same_input_same_trace(self):
		self.assertEqual(self.ok("idle").trace, self.ok("idle_again").trace)

	def test_T11_other_seed_other_trace(self):
		self.assertNotEqual(self.ok("idle").trace, self.ok("other_seed").trace)

	def test_T12_replayed_clicks_move_the_player(self):
		self.assertEqual(len(self.ok("idle").positions(PLAYER)), 1)
		self.assertGreater(len(self.ok("clicks").positions(PLAYER)), 5)

	def test_T13_invalid_input_is_refused(self):
		malformed, missing = self.runs["malformed"], self.runs["missing"]
		self.assertNotIn(malformed.code, (0, None))
		self.assertIn("line 2", malformed.log)
		self.assertNotIn(missing.code, (0, None))

	def test_T14_recording_replays_to_same_trace(self):
		session = self.ok("clicks")
		self.assertEqual(session.record, CLICKS)
		replay = Session(session.record)
		self.assertEqual(replay.code, 0, replay.log[-2000:])
		self.assertEqual(replay.trace, session.trace)

	def test_T15_closing_the_window_is_recorded(self):
		session = self.ok("close")
		self.assertEqual(session.record, CLOSE + "101 quit\n")
		self.assertLess(len(session.trace), len(self.ok("idle").trace))
		self.assertEqual(Session(session.record).trace, session.trace)


if __name__ == "__main__":
	unittest.main(argv=sys.argv[:1] + sys.argv[3:], verbosity=2)
