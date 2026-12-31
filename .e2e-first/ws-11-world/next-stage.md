# What WS-12 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 13 is the last stage of WS-11, so this file is for
the next workstreams, first for WS-12. The scope of WS-12 is in [ws-12-effects.md](../../migration/blood/ws-12-effects.md).

Times of stage 13: see the end of log.md

## Before WS-12 starts

- The [spike of WS-15](../../migration/blood/ws-15-gui-scripts.md#spike) and the benchmark of one frame of an area
  ([WS-16](../../migration/blood/ws-16-interface-core.md#performance-and-memory)). Both can change how WS-12 works.
- The user decided on 2026-12-31 that defects are fixed only in Blood, not in the C++ engine. The traces with effects undo D910 in the test, as T628 does.
- Tests for D994, D989 and D991 (findings 5 and 6 of `review-stage12-2.md`), as D994 changes the random draws. This is a part of
  "Left over from stage 12" in [ws-11-world.md](../../migration/blood/ws-11-world.md#open-points).
- From WS-12 on, two agents may write at the same time, with a second checkout: "Roles" in `stage.md`.
- The next free numbers are R329, T726 and D1004. Search before use.

## What WS-12 finds in the world

- "World" in [blood/AGENTS.md](../../blood/AGENTS.md) says how the world is used, and lists the service `Effects`.
- `update_timer` calls `refresh_effects` for each actor of the current area, from the last to the first. That is `RefreshEffects` of C++ and exists.
  WS-12 has only what is inside of `Effects.apply_all`: the stats are reset before it, and what follows from them comes after it.
- The tick of an area calls `Effects.clean_up` for each actor before his scripts, also if he is held, and later for the bodies. Those for whom
  the time stands still keep their effects.
- T564 (`services_tests.blood`) has the order of these calls over 100 ticks. T627 and T628 (`tick_tests.blood`) are the ticks without effects.
- The demo has no `effects.ids`, so C++ applies some cures there without an opcode. `trace_events` in `tick_tests.blood` adds them, and WS-12 replaces that.
- `ImmuneToProjectile` never says yes in C++, as `RefreshEffects` empties the list (`Actor.cpp:2677`).
- Points 12 and 13 of "Unsure" in "Stage 13" of `design.md`, both about `IE_TOHIT`:
  - 12, plain: the penalty of diseases in the third edition (`FXOpcodes.cpp:3214`) and of level drain (`6229`) is lost, as `RefreshTotal`
    (`CombatInfo.cpp:207`) overwrites it before each attack. It gets a D number and is fixed.
  - 13, unsure: level drain takes away from `IE_TOHIT`, which helps the drained one where a lower value is better.
- A plainly wrong result is corrected, gets a D number, a run of C++ as a known difference and a test. T625 fails until the number has a row in
  `blood/AGENTS.md` and a section or a test. What is unsure is ported and listed for the user.

## What other work needs

- WS-13: walking to a dead target of a spell takes the answer "needs no distance" (D996). A cast at a region or a door does nothing at its
  end (`Scriptable.cpp:1298`). `EndDialog` when the current area changes (`GameControl.cpp:2770`).
- WS-14: dropping areas (`DelMap`), with `exit_spawns` and `remove_area`. `World.areas` only grows until then.
- WS-14 and WS-16: whoever starts or loads a game calls `change_map` with `forced` and makes it `pub`, or no time passes.
- WS-15: the event of `SetTimedEvent`, and the layer of `GuiRules`.
- WS-16: the palette of a `CellPart` does not count for pictures of 32 bits. A pause is the bit `DF_FREEZE_SCRIPTS`, and `World.tick` then calls
  `freeze_timer`. A projectile still jumps ahead after it (finding 1 below). The loop calls `tick`, `begin_picture`, the parts and `advance_weather`.
  No function gives the parts of the rain and snow in `game.weather` yet.
- Open findings of `review-stage12-2.md`, also in [ws-11-world.md](../../migration/blood/ws-11-world.md#open-points): a projectile jumps ahead after a
  pause, a dialog or a fade (1), a nested animation ends the outer one (2), flames of speed 0 crawl (3), and the missing tests above (5, 6).
- Open points for the user: 1 to 11 in `review-stage12-1-defects.md`, 12 to 14 in `review-stage12-2.md`, and those of stage 13 in `ws-11-world.md`.
