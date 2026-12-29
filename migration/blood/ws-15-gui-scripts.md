# WS-15 GUI scripts (Python first, then Blood)

**Depends on:** WS-10, WS-11, WS-13, WS-14, WS-16 (see [Order](#order)) · **Unblocks:** 17

The user decided on 2026-12-29 to do this in two parts:

- **15a:** the Blood engine runs the existing Python scripts, unchanged.
- **15b:** the scripts are ported to Blood, and Python is removed. It starts only when the user
  accepts the [gate](#gate-between-15a-and-15b).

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
  plugin `GUIScript`. Callbacks from C use `@c_fn`, because `blood/check.sh` refuses `@export`.

### Design

- Two packages, so that 15b keeps the first and deletes the second:
  - `gemrb.guiapi`: the `GemRB` functions as typed Blood functions over `mut Engine` / `mut Gui`. They keep the Python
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

The engine calls scripts by name (`RunFunction`), and the scripts call back into the engine. Blood allows one
mutable owner of `Engine`, so this is the main risk of 15a. There are three kinds of calls in C++:

| Kind | Examples | In Blood |
|---|---|---|
| from the main loop | `Interface::HandleEvents`, `OnLoad`, `EnterGame`, control events | called between updates |
| during an update, and the script changes the game | `LUCommon.ApplyFeats`, `Game.CheckKarachUpgrade` (PST), `Maze.CustomizeArea` (PST), load screens | called at once; a delay would change the behavior |
| the engine needs the result | `LUCommon.CanLevelUp`, `Console.Exec`, `ToggleInventoryWindow`, `ToggleMapWindow` | called at once |

So a nested call has to work: engine → Python → `GemRB` function → the same engine state. The spike has to show how,
without undefined behavior, before the rest of 15a is designed.

### Steps

1. **Spike**, after WS-10: CPython runs in a Blood program, the start window of `demo` opens from the unchanged
   `Start.py`, a click reaches Python, and a nested call reads and changes engine state.
   If it fails, stop and ask the user. The alternative is to start with 15b.
2. **Oracle:** the trace of the C++ engine does not record `GemRB.*` calls yet. Add them (function, arguments, result)
   to `GEMRB_TRACE`, and record sessions of `demo` and, where the game files are available, of the other games.
3. **API for `demo`:** the functions that `demo` and the shared scripts it imports call, until `demo` is playable.
4. **API for the other games**, in the order bg1, bg2, iwd, iwd2, pst. The gate needs only bg1. A function that is not ported yet raises
   a Python error with its name, so that gaps are visible.

### Gate between 15a and 15b

Proposed criteria. The user can change them, and **the user decides** whether the result is good enough. Until then no
script is ported.

- `demo`, automated: start, new game, walk, open inventory and map, save, load and quit, without a Python error.
- `demo`: `RunTests` of `GUIScripts/demo/Tests.py` passes, and the `GemRB.*` call trace equals the one of the C++ engine.
- BG1, by hand on a machine with the game files: create a character, enter the first area, talk, fight, level up,
  trade, rest, save and load.
- `git diff` shows no change in `gemrb/GUIScripts` since the start of 15a.
- Known faults are listed, and none of them loses data or blocks progress in the game.

The other games do not block the gate. Each one has to run with Python before its own scripts are ported.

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
3. Per game: bg1 → bg2 → iwd → iwd2 → pst (pst and iwd2 diverge most).
4. When the last game has switched: delete `gemrb.python` and its CPython dependency. WS-17 deletes `gemrb/GUIScripts`
   with the C++ tree, which needs it until then.

After step 1, each area and each game can go to a different person.

## Order

- Step 1 of 15a needs only WS-10. Do it early, as it can change the design.
- Steps 3 and 4 of 15a need WS-11, 13 and 14. They run together with WS-16, whose main loop calls the scripts.
- The gate needs WS-16.
- 15b follows the gate, and WS-17 follows 15b.
