#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Tries wrong versions of Blood code, one after the other, and tells which ones the tests catch.

    mutants.py <list>

The list is a Python literal, and nothing in it is executed:

    [
        {
            "name": "c13",
            "what": "magical armor has the full penalty",
            "file": "blood/world/combat.blood",
            "old": "armor - 1, 0)",    # occurs once in the file
            "new": "armor, 0)",
            "first": "T680 armor",     # part of the name of the test that should notice it
            "tests": ["blood/world/combat_tests.blood"],
        },
    ]

It works in a copy, so the checkout can be edited meanwhile. Each version runs the tests named by "first",
and only if they pass all of "tests". Both stop at the first failure. The tests have to pass without a change.
"""

import ast
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time

# versions in one list: each costs 5 to 40 s
MOST = 40
# seconds, for one test and for one run
TEST_LIMIT = 60
RUN_LIMIT = 600

FIELDS = {"name", "what", "file", "old", "new", "first", "tests"}


def problems(root, mutants):
	if len(mutants) > MOST:
		yield f"{len(mutants)} versions, but at most {MOST}: keep those of the rules that matter most"
	for m in mutants:
		if set(m) != FIELDS:
			yield f"{m.get('name')}: the fields have to be {', '.join(sorted(FIELDS))}"
			continue
		missing = [f for f in [m["file"], *m["tests"]] if not os.path.isfile(os.path.join(root, f))]
		if missing or not m["tests"]:
			yield f"{m['name']}: no such file: {', '.join(missing) or 'tests is empty'}"
			continue
		count = read(os.path.join(root, m["file"])).count(m["old"])
		if count != 1 or m["old"] == m["new"]:
			yield f"{m['name']}: the old text occurs {count} times, or equals the new one"
		if not m["first"] or not any(m["first"] in read(os.path.join(root, f)) for f in m["tests"]):
			yield f"{m['name']}: its tests do not contain {m['first']!r}"


def read(path):
	with open(path, encoding="utf-8", newline="") as file:
		return file.read()


def write(path, text):
	with open(path, "w", encoding="utf-8", newline="") as file:
		file.write(text)


def copy(root, to):
	names = subprocess.run(["git", "ls-files", "-z", "-co", "--exclude-standard"], cwd=root, check=True, stdout=subprocess.PIPE).stdout
	for name in filter(None, os.fsdecode(names).split("\0")):
		source, target = os.path.join(root, name), os.path.join(to, name)
		# deleted files are still in the index
		if os.path.isfile(source):
			os.makedirs(os.path.dirname(target), exist_ok=True)
			shutil.copy2(source, target)


def test(tree, *arguments):
	"""Gives "passed", "failed" or "not run", and the output."""
	process = subprocess.Popen(["blood", "test", *arguments, "--timeout", str(TEST_LIMIT)], cwd=tree,
		env={"BLOOD_JOBS": str(os.cpu_count()), **os.environ}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
	try:
		out = process.communicate(timeout=RUN_LIMIT)[0].decode(errors="replace")
	except subprocess.TimeoutExpired:
		return "not run", f"no end after {RUN_LIMIT} s"
	finally:
		try:
			os.killpg(process.pid, signal.SIGKILL)
		except ProcessLookupError:
			pass
		process.wait()
	counts = re.search(r"executed=(\d+) passed=\d+ failed=(\d+) skipped=\d+ refused=(\d+)", out)
	if not counts or counts[1] == "0" or counts[3] != "0":
		return "not run", out
	return "failed" if counts[2] != "0" else "passed", out


def attempt(tree, m):
	path = os.path.join(tree, m["file"])
	good = read(path)
	write(path, good.replace(m["old"], m["new"]))
	try:
		for selection in (["-k", m["first"]], []):
			result, out = test(tree, *m["tests"], *selection, "-x")
			if result != "passed":
				return {"failed": "caught"}.get(result, result), out
		return "SURVIVED", out
	finally:
		write(path, good)


def main():
	mutants = ast.literal_eval(read(sys.argv[1]))
	root = subprocess.run(["git", "rev-parse", "--show-toplevel"], check=True, stdout=subprocess.PIPE, text=True).stdout.strip()
	found = list(problems(root, mutants))
	if found or not mutants:
		print("\n".join(found or ["the list is empty"]), file=sys.stderr)
		return 2
	with tempfile.TemporaryDirectory(prefix="mutants-", ignore_cleanup_errors=True) as tree:
		copy(root, tree)
		result, out = test(tree, *sorted({f for m in mutants for f in m["tests"]}))
		if result != "passed":
			print(f"{out[-3000:]}\nwithout a change the tests have to pass, but: {result}", file=sys.stderr)
			return 2
		results = []
		for m in mutants:
			start = time.time()
			result, out = attempt(tree, m)
			results.append(result)
			print(f"{m['name']}\t{result}\t{time.time() - start:.0f} s\t{m['what']}", flush=True)
			if result == "not run":
				print(out[-1500:], flush=True)
	print(", ".join(f"{results.count(r)} {r}" for r in ("caught", "SURVIVED", "not run")))
	return int(set(results) != {"caught"})


if __name__ == "__main__":
	sys.exit(main())
