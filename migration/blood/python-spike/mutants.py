#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Shows that the tests can fail: breaks one thing at a time in a copy, and the named test has to fail. Run it after run.sh."""

import functools
import os
import pathlib
import shutil
import subprocess
import sys

BUILD = pathlib.Path(__file__).resolve().parents[3] / "build"
SPIKE = "migration/blood/python-spike"
SHARDS = 3

# file, text, its replacement, a part of the name of the test, and the options of `blood test`
MUTANTS = [
    ("api.blood", '("Echo", false)', '("Ecko", false)', "values cross", ""),
    ("python.c", "	Py_CLEAR(host.callables);\n	const int32_t result = Py_FinalizeEx();",
     "	PyErr_SetString(PyExc_ValueError, \"x\");\n	const int32_t result = -1;", "values cross", ""),
    ("python.c", "*position = at;", "*position = at + 1;", "values cross", ""),
    ("python.c", "return PyTuple_Check(o) ? PyTuple_GET_SIZE(o)", "return PyTuple_Check(o) ? PyTuple_GET_SIZE(o) / 2", "values cross", ""),
    ("api.blood", "    let tuple = Object.of(Value.Tuple(arguments.clone())).into_raw()\n    outcome(Python.call_name(\n        { _ctx, function => answer(mut world, function) }",
     "    let tuple = Object.of(Value.Tuple(arguments.clone())).into_raw()\n    let other = world.clone()\n    outcome(Python.call_name(\n        { _ctx, function => answer(mut other, function) }",
     "nested call changes", ""),
    ("api.blood", "            world.set_stat(id, int_argument(1)?, int_argument(2)?)?\n            Effects.refresh(mut world, id)",
     "            world.set_stat(id, int_argument(1)?, int_argument(2)?)?\n            provide { Effects.Engine } { Effects.refresh(mut world, id) }", "nested call changes", ""),
    ("python.c", "	host.callback = callback;\n	host.ctx = ctx;\n	host.frame = outer;", "	host.frame = outer;", "nested call changes", ""),
    ("python.c", "	host.callback = NULL;\n	host.ctx = NULL;\n", "", "script outside of a call", ""),
    ("world.blood", "        Scripts.run(mut world, id)\n", "", "need each other", ""),
    ("python.c", "	if (lines && empty) text", "	if (0) text", "errors in both", ""),
    ("python.c", "kind == 1 ? PyExc_TypeError", "kind == 0 ? PyExc_TypeError", "errors in both", ""),
    ("python.c", "PyDict_DelItem(host.callables, key) == 0", "PyDict_GetItem(host.callables, key) != NULL", "do not grow", ""),
    ("python.c", "	Py_DECREF(args);\n	script_returned(outer);\n	Py_XDECREF(moduleName);", "	script_returned(outer);\n	Py_XDECREF(moduleName);", "do not grow", ""),
    ("python.c", "	Py_XDECREF(lines);\n", "", "do not grow", ""),
    ("python.blood", "    let value = value_of(result) ?? .Other\n    Python.drop(result)", "    let value = value_of(result) ?? .Other", "do not grow", "--guard"),
    ("python.c", "	Py_INCREF(found); // the script can release its own number", "", "close its own control", "--asan"),
    ("python.c", "host.running && pthread_equal(host.owner, pthread_self())", "host.running", "thread that a script starts", ""),
    ("threads_tests.blood", "let _ = rounds.fetch_add(1, .Relaxed)", "let _ = rounds.fetch_add(Python.kept().to_u64() + 2, .Relaxed)", "stay on its thread", "shareable"),
    ("threads_tests.blood", "let first = fork { gemrb.audio.run_ambients(ambients) }", "let first = fork { nap(1) }", "tasks of the audio", ""),
    ("threads_tests.blood", "let second = fork { gemrb.audio.run_music(music) }", "let second = fork { nap(1) }", "tasks of the audio", ""),
    ("threads_tests.blood", "                    GuiRules.apply_feats(mut world, id, 0)\n                    rounds", "                    rounds", "tasks of the audio", ""),
    ("api.blood", "            let control = int_argument(0)?\n            let callable = Python.keep(Python.argument(1))",
     "            let callable = Python.keep(Python.argument(1))\n            let control = int_argument(0)?", "do not grow", ""),
    ("python.c", "host.depth >= MAX_DEPTH", "0", "endless recursion", ""),
    ("world.blood", "    if id < 0 || id > world.last_id.to_i64() { fail .NoActor { id } }\n", "", "errors in both", ""),
    ("window_tests.blood", "event[20] = 97", "event[20] = 98", "event of the window", ""),
    ("api.blood", "Windows.set_text(int_argument(0)?, text_argument(1)?)", "let _ = text_argument(1)?", "event of the window", ""),
    ("python.c", "	host.callback = outer.callback;\n	host.ctx = outer.ctx;", "", "script outside of a call", ""),
]


def output(test, option, copy):
    env = {"ASAN_OPTIONS": "detect_leaks=0:quarantine_size_mb=1:thread_local_quarantine_size_kb=64", **os.environ}
    done = subprocess.run(["blood", "test", *option.split(), "--timeout", "100", "gemrb.pythonspike", "-k", test], cwd=copy, capture_output=True, text=True, env=env)
    return done.stdout + done.stderr


@functools.cache
def passes(test, option, copy):
    return "passed=1 failed=0" in output(test, option, copy)


def run(mutant, copy):
    name, old, new, test, option = mutant
    if not passes(test, "" if option == "shareable" else option, copy):
        return False, "the test fails without a fault"
    path = copy / SPIKE / name
    source = path.read_text()
    assert source.count(old) == 1, (name, old, source.count(old))
    changed = {path: source}
    path.write_text(source.replace(old, new))
    if option == "shareable":
        host = copy / SPIKE / "python.blood"
        changed[host] = host.read_text()
        host.write_text(changed[host].replace("pub extern service", "pub shareable extern service"))
        option = ""
    out = output(test, option, copy)
    for file, text in changed.items():
        file.write_text(text)
    # a mutant that does not compile shows nothing
    return "failed=1" in out and "refused=0" in out, out


if len(sys.argv) > 1:
    shard = int(sys.argv[1])
    copy = BUILD / f"python-spike-mutants-{shard}"
    shutil.copytree(BUILD / "python-spike", copy, dirs_exist_ok=True)
    bad = 0
    for mutant in MUTANTS[shard::SHARDS]:
        good, out = run(mutant, copy)
        bad += not good
        print("caught  " if good else "SURVIVED", mutant[3], "|", mutant[0], "|", mutant[1].strip().splitlines()[0][:90], flush=True)
        if not good:
            print(out[-1500:], flush=True)
    sys.exit(bad != 0)
# they share the 8 cores
shards = [subprocess.Popen([sys.executable, __file__, str(i)], env={**os.environ, "BLOOD_JOBS": "2"}) for i in range(SHARDS)]
sys.exit(any([s.wait() != 0 for s in shards]))
