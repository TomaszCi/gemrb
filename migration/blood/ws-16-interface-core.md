# WS-16 Interface, main loop, game controls

**Depends on:** WS-07, WS-09, WS-10, WS-11, WS-13 (and WS-12 through it), WS-14 · **Unblocks:** 15a, 17

## Scope

| Source | Lines |
|---|---|
| `Interface.*` (central state, init, main loop, flags, caches) | 4.3k |
| `InterfaceConfig.*`, `GemRB.cpp`, `GemRB.cfg.sample.in` | ~0.6k |
| `GUI/GameControl.*`, `GameControlDefs.h` | 3k |
| `GUI/MapControl.*`, `GUI/WorldMapControl.*` | ~1k |
| `DisplayMessage.*`, `GameData.*` (rest), `Calendar` wiring, `KeyMap` binding | ~2k |

`ScriptEngine.*` and every call of a GUI script are in [WS-15a](ws-15-gui-scripts.md).

## Design notes

- `Interface` is split, not ported: config → `gemrb.app.Config`
  (`config` package or own INI parser from WS-04), state → `Engine`, init →
  `provide { ... }` wiring at `main`, loop → own loop with
  `Host.poll`, a fixed AI tick (`GameLoop`), a draw pass, `Host.present` and `frame_wait`
  (WS-09 uses SDL2 instead of `ui`, [approved](01-strategy.md#deviation-sdl2-instead-of-ui)).
- **The layers are tied here**, in one place. The functions of WS-12, WS-13 and WS-15 need `Effects`, `Scripts` and `GuiRules` in a circle, and
  Blood refuses layers that need each other. So the layers of the engine (`Effects.Engine`, `Scripts.Engine`) have no state, and each of their functions
  provides the others for the plain function that it calls ([report of the spike](python-spike/REPORT.md#4-what-follows)). Services with state,
  such as `Resources`, come from `main` through `needs`.
- **What is not in `World`**, the windows, the variables of `SetVar` and the loaded tables of scripts, is behind a service whose layer has it in a
  `Mutex`, as a layer cannot hold `mut Gui`. Each function locks only for itself and never calls a script. During an update code gets `mut World` and
  services, but no `mut Engine` or `mut Gui`.
- `HandleFlags` (deferred actions: load game, quit, change window) → `Cmds`.
- `GameControl`: area viewport input (selection, formation, targeting cursors)
  and drawing; uses the `Surface` of WS-09.
- **No GUI scripts here.** The loop has the places where scripts are called, between updates and during an
  update (see [WS-15](ws-15-gui-scripts.md#calls-from-the-engine-to-scripts)), behind a service whose layer
  `Off` does nothing, like `GuiRules.Off` of WS-11. WS-15a writes the layer for Python. So this workstream
  ends without WS-15a: it starts a game by loading it directly, as `with_demo_game` does, and takes recorded
  input. The start through `Start.py` and the windows of the scripts are WS-15a.
- Keep command-line flags and `GemRB.cfg` keys compatible.

## Tests

`Test_Game` (1) and live fixtures re-pointed at the Blood engine; the executable loads the demo game
without a window and runs ticks; differential trace of a recorded demo session, with clicks in the area
and without windows of the scripts; config parse tests from `GemRB.cfg.sample.in` and `demo/tester.cfg`.
The benchmarks below.

## Performance and memory

Nothing measures the whole engine yet: the benchmarks so far are movies, the path finder and one frame of an area.
WS-09 draws each frame in software. The numbers are **targets, not measurements**. The user
accepted them on 2026-12-30. They hold on the development machine, with a release build and `blood bench`:

| Benchmark | Target | When |
|---|---|---|
| one frame of an area at 1920×1080: tiles, 50 actors, fog, as `gemrb.host` draws them | median at most 16 ms | done before WS-12: [9.1 ms](#one-frame-of-an-area) |
| one tick of the game in an area with 30 actors, with scripts and effects | median at most 5 ms | when the loop runs |
| the demo game for 20000 ticks with a window | memory at the end at most a tenth above that after 2000 ticks, and at most 1 GB | when the loop runs |
| loading the demo game until the first frame | at most 3 s | when the loop runs |

If the frame misses its target by far once all of it is drawn, stop and ask the user: the ways out
(drawing only what changed, textures of SDL2 for sprites) change `gemrb.host`.

### One frame of an area

Measured on 2026-12-31 with Blood 0.0.23 in a release build (`-O3`) on the development machine (i5-8365U). No other build or test ran, but the
editor and the agent did. Each run has 301 frames for each part. The table covers three runs. Two other runs, each just after
a build, gave 9.3 and 9.4 ms for the whole frame. The parts are drawn alone, so they add up to less than the frame:

| Part | Median | 10 % to 90 % | Slowest frame |
|---|---|---|---|
| **whole frame** | **9.1 ms** | 8.8 to 9.7 ms | 11.2 ms |
| tiles | 2.3 to 2.4 ms | 2.2 to 2.8 ms | 3.7 ms |
| stencil of the walls | 2.5 to 2.6 ms | 2.4 to 2.7 ms | 5.2 ms |
| actors, with their animations and the draw list | 0.70 to 0.73 ms | 0.63 to 1.04 ms | 2.0 ms |
| fog | 2.5 ms | 2.3 to 2.8 ms | 5.0 ms |

```sh
python3 blood/e2e/frame_bench.py          # alone on the machine; --json gives each sample
```

The script runs `blood bench` in a copy of the workspace in `build/frame-bench`, with the files of the demo in the source, as a benchmark
cannot read files. The code is in `blood/frame-bench`.

**The scene** is `ar0110` of the demo, drawn with `update_drawing`, `begin_picture`, `draw_list` and `draw_actor` of `gemrb.world` and `Surface` of `gemrb.host`: tiles on
the whole screen, 50 people who are all shown with their circles, six of them the party, and fog with parts that are unexplored, explored and visible.
The area has no walls, so it has the six of `ar0100`. The stencil is drawn anew in each frame, which C++ does only when the view moves.

**Left out**, so that a frame of the game takes longer:

- `Host.present`. Measured once with the software renderer of SDL and its `dummy` driver: a median of 4.5 ms, so about 14 ms together. A renderer on the
  graphics card was not measured.
- windows, texts, the pointer, rain and snow, animations of the area, piles, projectiles, sparks, and tiles with water or doors.
- the global tint at night, grey and sepia pictures, and a stencil of its own for someone between two walls.
- The people of the demo are one picture each. In the original games weapon, shield and helmet are more pictures, and there are more walls.

## Inherited obligations

Earlier workstreams left these to this one. The planner of this workstream reads the sources again, as the lists
grow until WS-11 is merged, and gives each item a requirement or a reason why it is dropped:

- `git grep -n 'shortcut:.*WS-16' -- blood` lists the places in the code that wait for this workstream. At the end
  of the workstream it gives nothing.
- From WS-11 ("Interfaces to later workstreams" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md)): take the list `World.events` each tick
  (messages, sounds, songs, windows, pauses, fades, the viewport, movies), set `World.control`, and draw the draw
  list of an area (`World.draw_list`) with the parts of its objects (`draw_actor`, `draw_projectile`, `draw_compound`, `draw_particles`,
  `draw_head_texts`), with stencils, the global tint and the weather.
- The loop: one `World.tick(now)` for each pass, also in a pause. Then for the current area `update_drawing` of the actors, one
  `begin_picture`, the draw list with its parts, and one `advance_weather` ("World" in [blood/AGENTS.md](../../blood/AGENTS.md)).
- The rain and snow are in `game.weather`, which `advance_weather` moves. `draw_particles` takes only the sparks of an area, so the parts of the weather
  need a function here.
- The start of a game calls `change_map` with `forced`, see [WS-14](ws-14-savegame.md#inherited-obligations).
- The C++ engine keeps its defects (decided by the user on 2026-12-31). The live comparison has to undo D910, D921, D922, D842 and D845 or stop at the first of them, see [Known differences](02-test-parity.md#known-differences).
- A projectile jumps ahead after a pause, a dialog or a fade (finding 1 under "Left over from stage 12" there). The loop is where a player sees it.
- From WS-07 ([ws-07-audio.md](ws-07-audio.md), "Audio" in [blood/AGENTS.md](../../blood/AGENTS.md)): start the tasks of music and ambients, choose
  the device, give the listener, the hours and what is visible, call `update_occlusion` for each frame, and write
  a layer of `Resources` that a task can use, as `run_ambients` cannot run with `gemrb.res.Live`.
- From WS-08 and WS-09: play a movie when the world asks for it, with subtitles, and present the surfaces.
- From the code: the length of a tick from "Maximum Frame Rate" (`world/timer.blood`), the option
  `SaveAsOriginal` (`world/party.blood`), texts in the middle of the screen for games with `ONSCREEN_TEXT`
  (`world/journal.blood`, `world/inventory.blood`), texts over heads (`world/stance.blood`, `world/stats.blood`),
  the listener and whether a sound still plays (`world/modal.blood`), and two caches to measure
  (`world/stats.blood`). Also the ground icons of piles (`world/draw_list.blood`) and the height of the message window for the
  lower limit of the view (`world/timer.blood`).
- `Bitmap.*` and the functions of `Core.cpp` are named in no workstream file, and need nothing: the fog of WS-09
  and WS-11 replaced the first, and the second are in `gemrb.world`.
