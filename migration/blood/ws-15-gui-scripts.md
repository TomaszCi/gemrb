# WS-15 GUI scripts (Python first, then Blood)

**Depends on:** the spike on WS-00, WS-07 and WS-09; 15a on WS-10, WS-11, WS-13, WS-14, WS-16 (see [Order](#order)) · **Unblocks:** 17

The user decided on 2026-12-29 to do this in two parts:

- **15a:** the Blood engine runs the existing Python scripts, unchanged.
- **15b:** the scripts are ported to Blood, and Python is removed. It starts only when the user
  accepts the [gate](#gate-between-15a-and-15b).

Since 2027-01-01 both parts follow the [phases](03-phases.md): 15a and the gate for demo, BG1 and BG2 are phase 1, and
15b for the shared scripts and these three games is phase 2. This is "migrate the UI" in the user's list. Then `iwd`
(phase 3), `pst` (phase 4) and `iwd2` (phase 5) each run with Python first and are ported after it. BGEE and BG2EE have no
scripts of their own: they use those of `bg2`, and are checked in phase 6. BG1 and BG2 in this file are the original games.

This way the engine is proved with scripts that are known to work, and a fault is either in the engine or
in the port of a script, never in both at once.

## Scope

| Source | Lines | Part |
|---|---|---|
| plugin `GUIScript` (CPython embedding, ~281 `GemRB.*` functions, conversions) | 14.4k | 15a |
| `ScriptEngine.*` | small | 15a |
| `GUIScripts/*.py` shared (GUICommon, GUIClasses, LevelUp, Spellbook, inventory, records, options, ...) | 20.8k | 15b |
| `GUIScripts/{bg1,bg2,iwd,iwd2,pst,demo}/*.py` per game | 21.5k | 15b |

## 15a: Python on the Blood engine

### Rules

- **No changes to `gemrb/GUIScripts`.** Both engines read the same files. If a script fails on the
  Blood engine, fix the engine or the API. If that is not possible, ask the user first.
- No new features, cleanup or speed work in Python or in the Python host beyond what the gate needs: the host is
  deleted at the end of 15b.
- CPython is a third-party C library, so binding it is allowed by the rule
  [No bridge between C++ and Blood](01-strategy.md#no-bridge-between-c-and-blood). Do not link or copy in the C++
  plugin `GUIScript`. Do not use `@export`, which `blood/check.sh` refuses. A C function that calls back into functions that need the state of the
  game gets a closure with `std.ffi.Ctx`, as a `@c_fn` cannot get the state (decided by the user on 2026-12-31, see part 3 of the
  [report](python-spike/REPORT.md#3-the-nested-call)). `@c_fn` stays for callbacks without state. These C functions are private to `gemrb.python`.

### Design

- Two packages, so that 15b keeps the first and deletes the second:
  - `gemrb.guiapi`: the `GemRB` functions as typed Blood functions that take `mut World` and need services, no `mut Engine` or `mut Gui`: the
    windows, the variables of `SetVar` and the loaded tables are behind a service (see [WS-16](ws-16-interface-core.md#design-notes)). They keep the Python
    names in snake case (`get_player_stat`, `load_window`, ...). It knows nothing about Python.
  - `gemrb.python`: starts CPython through FFI and a small C file, provides the modules `GemRB` and `_GemRB`, converts
    arguments and results, and calls `gemrb.guiapi`.
- **Handles:** Python gets integer ids for windows, controls, tables, symbols, sprites and saved games, never
  pointers. An id of a deleted object gives the same Python error as in C++.
- **Callbacks:** the Python host keeps the callables of `SetAction`, `SetTimer` and similar by id, and the engine
  stores the id. `Msg.Control { window, control, event }` of WS-10 is sent to the callable with that id.
- **Errors:** a Python exception is logged with its traceback and does not end the game.
- Script lookup is the same as in C++: the folder of the game first, then the shared folder.

### Calls from the engine to scripts

The engine calls scripts by name (`RunFunction`), and the scripts call back into the engine, while Blood allows one
mutable owner of the state. There are these kinds of calls in C++:

| Kind | Examples | In Blood |
|---|---|---|
| from the main loop | `Interface::HandleEvents`, `OnLoad`, `EnterGame`, control events | called between updates |
| during an update, and the script changes the game | `LUCommon.ApplyFeats`, `Game.CheckKarachUpgrade` (PST) | called at once; a delay would change the behavior. `CheckKarachUpgrade` needs a new function in `GuiRules` |
| during an update, as an event | `Maze.CustomizeArea` (PST), load screens | events of the world (`World.events`), which the main loop takes after the tick. They stay so (decided by the user on 2026-12-31) |
| the engine needs the result | `LUCommon.CanLevelUp`, `Console.Exec`, `ToggleInventoryWindow`, `ToggleMapWindow` | called at once |

So a nested call has to work: engine → Python → `GemRB` function → the same state. The spike showed that it does, with a closure
that borrows `mut World`, and the compiler checks the borrows ([report](python-spike/REPORT.md#3-the-nested-call)). `gemrb.python` has to keep what the compiler does not check:

- C calls the closure only while Blood waits in a call into Python, and not while a Blood function runs.
- At most 100 calls of `GemRB` inside of each other. 15a measures the stack of its deepest call.
- The address of a borrowed Python object is not used after a script ran.

### Spike

**Done on 2026-12-31, all checks passed:** [report](python-spike/REPORT.md). The rest of this section is the task as it was given, except for the
check of the callbacks, which asked for `@c_fn` alone.

The spike runs **before WS-12 starts**, as its result can change how WS-12, WS-13 and WS-16 pass the state
(`mut World` with services). It is a program outside of the engine and a report, in `migration/blood/python-spike/`,
and no part of `gemrb.python` yet. So far the workspace only calls C from Blood (iconv, SDL2, OpenAL, libvorbisfile).
No C code calls Blood, and `@c_fn` is not used anywhere, so this is new ground.

What it has to show, each with a test that runs with `--guard`:

| Check | Needs |
|---|---|
| CPython starts in a Blood program through FFI and a small C file, imports a module that Blood provides, and ends cleanly | WS-00 |
| Python calls a Blood function, through `@c_fn` if it needs no state and through a closure with `std.ffi.Ctx` if it does, with numbers, text, a tuple and a dictionary as arguments and results | WS-00 |
| A nested call: Blood, which holds the state as `mut`, calls Python, and Python calls a Blood function that reads and changes the same state | WS-00 |
| A Python exception in a callback comes back to Blood with its traceback and ends nothing. An error of the Blood function becomes a Python exception | WS-00 |
| Reference counts: a stored callable is kept by id and released when its control goes. After 100000 calls and releases the number of live Python objects and the memory of the process do not grow | WS-00 |
| The GIL and threads: every call into CPython comes from the thread that started it, also when tasks of Blood run. The report says whether a task can change its thread, and what follows for `gemrb.python` | WS-00 |
| Audio tasks: `run_music` and `run_ambients` of WS-07 with the layer `AudioBackend.Null` run while Python code runs, without a call into CPython from them | WS-07 |
| A window: an event that `gemrb.host.Events` gives (SDL2 with the `dummy` driver) reaches a Python callable, and the callable changes what is drawn | WS-09 |
| Speed: the time of one call from Python to Blood and back. Target, not measured: at most 1 µs for a call with two numbers, as scripts make thousands of calls for one window | WS-00 |

The start window of `demo` from the unchanged `Start.py` is not a part of the spike. It needs `LoadWindow`, controls
and fonts, so it is the first step of the API, after WS-10.

If a check fails, stop and ask the user. The alternative is to start with 15b.

### Steps

1. **Spike**, done, see above.
2. **Oracle:** the trace of the C++ engine does not record `GemRB.*` calls yet. Add them (function, arguments, result)
   to `GEMRB_TRACE`, and record sessions of `demo` and, where the game files are available, of the other games.
3. **API for `demo`:** the functions that `demo` and the shared scripts it imports call, until `demo` is playable.
   The first of them open the start window from the unchanged `Start.py`. The loop of WS-16 gets its calls to the
   scripts here: WS-16 itself runs without them.
   What waits for this step in `gemrb.world`: the layer of the service `GuiRules` (`can_level_up`, which gets `mut World` instead of `World` here, and `apply_feats`) and the event that a script
   has timed with `SetTimedEvent` (`Game.cpp:1652` to `1660`, `world/game.blood`).
4. **API for the other games**, in the order bg1, bg2 (phase 1), iwd (phase 3), pst (phase 4), iwd2 (phase 5). The gate needs bg1 and bg2.
   A function that is not ported yet raises a Python error with its name, so that gaps are visible. Of the 280 functions, 24 are named
   only by the scripts of `iwd`, `pst` or `iwd2` and wait for the phase of their game: see
   [03-phases.md](03-phases.md#what-moved-out-of-phase-1).

### Gate between 15a and 15b

Proposed criteria. The user can change them, and **the user decides** whether the result is good enough. Until then no
script is ported. The gate is the exit of [phase 1](03-phases.md), so since 2027-01-01 it asks for BG2 as well.

- `demo`, automated: start, new game, walk, open inventory and map, save, load and quit, without a Python error.
- BG1 and BG2, each automated on the machine with its files: a recorded session of the steps below replays without a Python
  error, and the report lists which of the `GemRB` functions that the scripts of bg1 and the shared ones call
  (`grep -rhoE '\bGemRB\.[A-Za-z_]+' gemrb/GUIScripts/bg1 gemrb/GUIScripts/*.py | sort -u`, and the same with `bg2`) the session reached.
  `demo` alone reaches only a small part of them, and has no spell, store or effect.
- `demo`: `RunTests` of `GUIScripts/demo/Tests.py` passes, and the `GemRB.*` call trace equals the one of the C++ engine.
- BG1 and BG2, by hand on a machine with the game files: create a character, enter the first area, talk, fight, level up,
  trade, rest, save and load.
- `git diff` shows no change in `gemrb/GUIScripts` since the start of 15a.
- Known faults are listed, and none of them loses data or blocks progress in the game.

IWD, PST and IWD2 do not block the gate. Each one has to run with Python before its own scripts are ported, and has
this gate for itself in its phase, with its own recorded session and play by hand. There are no files of them on the
machine, so the user supplies them by the start of the phase, or "runs" cannot be shown: see
[03-phases.md](03-phases.md#what-the-user-has-to-supply).

## 15b: port of the scripts to Blood

- The target has no Python. The scripts call `gemrb.guiapi` directly, so the port is mechanical.
- Script entry points the engine calls by name (`OnLoad`, `EnterGame`,
  `OpenInventoryWindow`, ...) become an `enum ScriptEvent` dispatched to the
  game's module. Per-game override = per-game `match` arm falling back to
  shared code.
- Python dynamic patterns to replace: `GemRB.SetVar` string-keyed globals stay
  as a `Map<str, i64>`; callbacks set via `SetEvent(func)` become `Msg` values;
  `GUIClasses` metaclass wrappers become plain structs.
- **One game runs either on Python or on Blood scripts**, never on a mix: both would own the same windows and
  variables. A game switches when all its scripts are ported and pass. Python stays the default until then.
- **Oracle:** the same inputs must give the same sequence of `GemRB.*` calls as the Python scripts on the Blood engine.

### Steps

1. `demo` scripts end to end (smallest, testable headless).
2. Shared scripts by area: start/load/save, options, inventory, records/char
   sheet, spellbooks, journal/map, stores/containers, level-up, char-gen.
3. Per game: bg1 → bg2. This ends phase 2.
4. iwd (phase 3) → pst (phase 4) → iwd2 (phase 5), each after it ran with Python. Shared scripts that only these games
   use are ported with the first game that needs them.
5. BGEE and BG2EE (phase 6): nothing new to port. Each runs with the Python scripts of `bg2`, then with the Blood ones, and the
   branches for these games are corrected.
6. At the end of phase 6: delete `gemrb.python` and its CPython dependency. WS-17 deletes
   `gemrb/GUIScripts` with the C++ tree, which needs it until then.

After step 1, each area and each game can go to a different person.

## Order

- The spike needs WS-00, and WS-07 and WS-09 for one check each. All three are merged. It is done.
- Steps 2 to 4 of 15a need WS-10, 11, 13, 14 and 16. WS-16 is finished first, with a main loop that calls no script,
  and 15a adds these calls. So neither waits for the other.
- The gate ends 15a for demo, BG1 and BG2, which is phase 1.
- 15b for these games follows the gate. Then 15a and 15b run once more for each of iwd, pst and iwd2.
- BGEE and BG2EE follow with the scripts of `bg2`. WS-17 follows them.
