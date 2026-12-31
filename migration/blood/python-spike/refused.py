#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Code that the compiler has to refuse. The soundness of the spike rests on these refusals.

Run it after run.sh, which makes the copy. Each piece is checked alone as a test file in a second copy, and has to be refused
with the given text. The piece with None is the same kind of code without the fault, so that a refusal has the right cause."""

import pathlib
import shutil
import subprocess
import sys

BUILD = pathlib.Path(__file__).resolve().parents[3] / "build"
COPY = BUILD / "python-spike-refused"
FILE = COPY / "migration/blood/python-spike/refused_tests.blood"

ENGINE = "Effects, GuiRules, Python, Windows"
PIECES = {
    "allowed: a task without Python": (None, """
        test "refusal" { provide { Python, std.tasks.PoolTasks } { scope { let t = fork { 1u64 }
            let _ = std.tasks.Task.join(move t) }
            assert Python.strangers() == 0 } }"""),
    "a task that calls Python": ("worker_violation", """
        fn piece() needs { Python, std.tasks.Tasks } { scope { let t = fork { Python.kept() }
            let _ = std.tasks.Task.join(move t) } }
        test "refusal" { provide { Python, std.tasks.PoolTasks } { piece() } }"""),
    "a view of an actor that is used after a script ran": ("live_view", """
        fn piece(mut world: World) -> str needs { %s } {
            let .Some(actor) = world.actors.get_view(1) else { return "" }
            let _ = (try run_function(mut world, "a", "b", [])).is_ok()
            actor.name.clone()
        }
        test "refusal" { assert true }""" % ENGINE),
    "a script that runs while an actor is changed": ("alias", """
        fn piece(mut world: World) needs { %s } {
            let _ = world.actors.modify(1) { mut a => a.stats[0] = if (try run_function(mut world, "a", "b", [])).is_ok() { 1 } else { 0 } }
        }
        test "refusal" { assert true }""" % ENGINE),
    "a script that gets a world for reading only": ("cannot_mutate_immutable_borrow", """
        fn piece(world: World) needs { %s } {
            let _ = Python.call({ _ctx, function => answer(mut world, function) }, std.ffi.Ctx.null(), 1, 0)
        }
        test "refusal" { assert true }""" % ENGINE),
    "a @c_fn with the world": ("does not cross to C", """
        @c_fn("spike_piece") fn piece(mut world: World) -> i64 { world.add("x") }
        test "refusal" { assert true }"""),
    "a @c_fn with a pointer to the world": ("does not cross to C", """
        @c_fn("spike_piece") fn piece(world: std.ffi.MutPtr<World>) -> i32 { if world.is_null() { 1 } else { 0 } }
        test "refusal" { assert true }"""),
    "a @c_fn with an ordinary service": ("may only need `extern service`", """
        @c_fn("spike_piece") fn piece(control: i64) -> i64 needs { Windows } { Windows.action(control) }
        test "refusal" { assert true }"""),
    "a layer that holds the world as mut": ("layer_captures_borrow", """
        service Held { fn add() }
        layer Held.Live(mut world: World): Held { fn add() { let _ = world.add("x") } }
        test "refusal" { let world = World.new()
            provide { Held.Live(mut world) } { Held.add() } }"""),
    "allowed: a table of functions that need nothing": (None, """
        fn piece(id: i64) -> i64 { id + 1 }
        test "refusal" { let table: Vec<fn(i64) -> i64> = [piece]
            let f = table[0]
            assert f(1) == 2 }"""),
    "a table of functions that need services": ("second_class_closure", """
        fn piece(id: i64) -> i64 needs { Windows } { Windows.action(id) }
        test "refusal" { let table: Vec<fn(i64) -> i64> = [piece]
            let f = table[0]
            provide { Windows.Live } { assert f(1) == 0 } }"""),
    "a layer over Python in a block that is passed on": ("inside a closure", """
        test "refusal" { let world = World.new()
            provide { Python, Windows.Live } { let _ = world.actors.modify(1) { mut a =>
                provide { Effects.Engine } { let other = World.new()
                    Effects.refresh(mut other, a.stats[0]) } } } }"""),
    "layers that need each other in a circle": ("provider_cycle", """
        layer Effects.Circle: Effects needs { Scripts } { fn refresh(mut world: World, id: i64) { Scripts.run(mut world, id) } }
        layer Scripts.Circle: Scripts needs { Effects } { fn run(mut world: World, id: i64) { Effects.refresh(mut world, id) } }
        test "refusal" { let world = World.new()
            provide { Effects.Circle, Scripts.Circle } { Scripts.run(mut world, 1) } }"""),
}

shutil.copytree(BUILD / "python-spike", COPY, dirs_exist_ok=True)
failed = 0
for name, (want, code) in PIECES.items():
    FILE.write_text("namespace gemrb.pythonspike\n" + code + "\n")
    run = subprocess.run(["blood", "check", str(FILE.relative_to(COPY))], cwd=COPY, capture_output=True, text=True)
    out = run.stdout + run.stderr
    good = run.returncode == 0 if want is None else run.returncode != 0 and want in out
    failed += not good
    print("ok  " if good else "FAIL", name)
    if not good or "-v" in sys.argv:
        print(out)
FILE.write_text("namespace gemrb.pythonspike\n")
sys.exit(failed != 0)
