#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Scenario T428 of openspec/specs/blood-host: a game in a window.

Builds blood/host-demo, looks at its window and presses keys in it. Needs a display (xvfb-run), blood and libX11:
    host_e2e.py
"""

import ctypes
import os
import subprocess
import tempfile
import threading
import time
import unittest
from ctypes import POINTER, Structure, byref, c_char_p, c_int, c_long, c_uint, c_ulong, c_void_p

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TITLE = b"gemrb host demo"
WIDTH, HEIGHT = 640, 480
KEY_PRESS, KEY_RELEASE = 2, 3
Z_PIXMAP = 2
ALL_PLANES = c_ulong(-1).value


class KeyEvent(Structure):
	"""XKeyEvent, as large as an XEvent."""
	_fields_ = [("type", c_int), ("serial", c_ulong), ("send_event", c_int), ("display", c_void_p),
		("window", c_ulong), ("root", c_ulong), ("subwindow", c_ulong), ("time", c_ulong),
		("x", c_int), ("y", c_int), ("x_root", c_int), ("y_root", c_int),
		("state", c_uint), ("keycode", c_uint), ("same_screen", c_int), ("rest", c_long * 24)]


class Image(Structure):
	"""The start of XImage."""
	_fields_ = [("width", c_int), ("height", c_int), ("xoffset", c_int), ("format", c_int), ("data", c_void_p),
		("byte_order", c_int), ("bitmap_unit", c_int), ("bitmap_bit_order", c_int), ("bitmap_pad", c_int),
		("depth", c_int), ("bytes_per_line", c_int), ("bits_per_pixel", c_int)]


class Display:
	def __init__(self):
		x = self.x = ctypes.CDLL("libX11.so.6")
		for name, result, arguments in [
			("XOpenDisplay", c_void_p, [c_char_p]),
			("XCloseDisplay", c_int, [c_void_p]),
			("XDefaultRootWindow", c_ulong, [c_void_p]),
			("XFetchName", c_int, [c_void_p, c_ulong, POINTER(c_char_p)]),
			("XQueryTree", c_int, [c_void_p, c_ulong, POINTER(c_ulong), POINTER(c_ulong), POINTER(POINTER(c_ulong)), POINTER(c_uint)]),
			("XStringToKeysym", c_ulong, [c_char_p]),
			("XKeysymToKeycode", ctypes.c_ubyte, [c_void_p, c_ulong]),
			("XSendEvent", c_int, [c_void_p, c_ulong, c_int, c_long, c_void_p]),
			("XGetImage", POINTER(Image), [c_void_p, c_ulong, c_int, c_int, c_uint, c_uint, c_ulong, c_int]),
			("XSync", c_int, [c_void_p, c_int]),
		]:
			getattr(x, name).restype = result
			getattr(x, name).argtypes = arguments
		self.display = x.XOpenDisplay(None)
		if not self.display:
			raise RuntimeError("no display, use xvfb-run")
		self.root = x.XDefaultRootWindow(self.display)

	def close(self):
		self.x.XCloseDisplay(self.display)

	def find(self, title, window=None):
		window = window or self.root
		name = c_char_p()
		if self.x.XFetchName(self.display, window, byref(name)) and name.value == title:
			return window
		root, parent, children, count = c_ulong(), c_ulong(), POINTER(c_ulong)(), c_uint()
		self.x.XQueryTree(self.display, window, byref(root), byref(parent), byref(children), byref(count))
		for i in range(count.value):
			found = self.find(title, children[i])
			if found:
				return found
		return None

	def key(self, window, name, *kinds):
		code = self.x.XKeysymToKeycode(self.display, self.x.XStringToKeysym(name.encode()))
		for kind in kinds:
			event = KeyEvent(type=kind, display=self.display, window=window, root=self.root, keycode=code, same_screen=1)
			self.x.XSendEvent(self.display, window, 1, 1 if kind == KEY_PRESS else 2, byref(event))
		self.x.XSync(self.display, 0)

	def pixels(self, window):
		"""The red, green and blue bytes that the window shows."""
		image = self.x.XGetImage(self.display, window, 0, 0, WIDTH, HEIGHT, ALL_PLANES, Z_PIXMAP).contents
		assert image.bits_per_pixel == 32 and image.byte_order == 0
		data = ctypes.string_at(image.data, image.bytes_per_line * HEIGHT)
		rows = (data[y * image.bytes_per_line:][:WIDTH * 4] for y in range(HEIGHT))
		return b"".join(bytes(row[i + c] for i in range(0, WIDTH * 4, 4) for c in (2, 1, 0)) for row in rows)


def without_alpha(rgba):
	return bytes(rgba[i + c] for i in range(0, len(rgba), 4) for c in range(3))


class HostTest(unittest.TestCase):
	def setUp(self):
		directory = tempfile.TemporaryDirectory()
		self.addCleanup(directory.cleanup)
		self.surface = os.path.join(directory.name, "surface")
		program = os.path.join(directory.name, "demo")
		subprocess.run(["blood", "build", "gemrb.host.demo.main", "-o", program], cwd=ROOT, check=True, timeout=600)
		self.game = subprocess.Popen([program, self.surface], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
			env=dict(os.environ, SDL_VIDEODRIVER="x11"))
		self.addCleanup(self.game.communicate)
		self.addCleanup(self.game.kill)
		# a program that hangs ends the reads of its output too
		limit = threading.Timer(60, self.game.kill)
		limit.start()
		self.addCleanup(limit.cancel)
		self.display = Display()
		self.addCleanup(self.display.close)

	def test_T428_a_game_in_a_window(self):
		if self.game.stdout.readline() != b"ready\n":
			self.fail(self.game.stderr.read().decode(errors="replace"))
		window = self.display.find(TITLE)
		self.assertTrue(window, "no window")

		with open(self.surface, "rb") as f:
			surface = without_alpha(f.read())
		self.assertEqual(len(surface), WIDTH * HEIGHT * 3)
		at = lambda x, y: tuple(surface[(y * WIDTH + x) * 3:][:3])
		# the sprite, half of it transparent, the map, and explored and unexplored fog
		self.assertEqual(at(110, 110), (255, 20, 0))
		self.assertNotIn(at(110, 150), [(255, 20, 0), (20, 60, 200)])
		self.assertEqual(at(50, 50), (20, 60, 200))
		for value, whole in zip(at(400, 200), (20, 60, 200)):
			self.assertAlmostEqual(value, whole / 2, delta=2)
		self.assertEqual(at(600, 200), (0, 0, 0))
		# the server draws a moment later
		shown = b""
		for _ in range(50):
			shown = self.display.pixels(window)
			if shown == surface:
				break
			time.sleep(0.1)
		self.assertTrue(shown == surface, "the window shows other pixels than the surface")

		# Q alone and Ctrl with another key are no hot keys
		self.display.key(window, "q", KEY_PRESS, KEY_RELEASE)
		# SDL tells the modifiers of now, not those of the event, so the game must have read the first key
		time.sleep(1)
		self.display.key(window, "Control_L", KEY_PRESS)
		self.display.key(window, "a", KEY_PRESS, KEY_RELEASE)
		time.sleep(1)
		self.assertIsNone(self.game.poll(), "it ended without its hot key")
		self.display.key(window, "q", KEY_PRESS)
		output, errors = self.game.communicate(timeout=20)
		self.assertEqual((self.game.returncode, output, errors), (0, b"closed\n", b""))


if __name__ == "__main__":
	unittest.main(verbosity=2)
