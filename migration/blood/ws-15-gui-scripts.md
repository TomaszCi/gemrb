# WS-15 GUI scripts (Python → Blood)

**Depends on:** WS-10, WS-11, WS-13, WS-14 · **Unblocks:** 17

## Scope

| Source | Lines |
|---|---|
| plugin `GUIScript` (CPython embedding, ~281 `GemRB.*` functions, conversions) | 14.4k |
| `ScriptEngine.*` | small |
| `GUIScripts/*.py` shared (GUICommon, GUIClasses, LevelUp, Spellbook, inventory, records, options, ...) | large share of 42k |
| `GUIScripts/{bg1,bg2,iwd,iwd2,pst,demo}/*.py` per game | rest of 42k |

## Design

- No Python in the target. The `GemRB` module API becomes a Blood package
  `gemrb.guiapi`: typed functions over `mut Engine` / `mut Gui` (window and
  control creation from CHU, actor queries, inventory, game commands). Keep the
  Python names (`GetPlayerStat`, `LoadWindow`, ...) in snake case so the port is
  mechanical.
- Script entry points the engine calls by name (`OnLoad`, `EnterGame`,
  `OpenInventoryWindow`, ...) become an `enum ScriptEvent` dispatched to the
  game's module. Per-game override = per-game `match` arm falling back to
  shared code.
- Python dynamic patterns to replace: `GemRB.SetVar` string-keyed globals stay
  as a `Map<str, i64>`; callbacks set via `SetEvent(func)` become `Msg` values;
  `GUIClasses` metaclass wrappers become plain structs.

## Oracle

Before porting, record a trace of every `GemRB.*` call (args, result) during
demo sessions and, where available, BG2/IWD/PST sessions in the C++ engine.
The Blood port must produce the same call sequence for the same inputs.

## Order and split

1. `gemrb.guiapi` (needs 10, 11, 13, 14).
2. `demo` scripts end to end (smallest, testable headless).
3. Shared scripts by area: start/load/save, options, inventory, records/char
   sheet, spellbooks, journal/map, stores/containers, level-up, char-gen.
4. Per game: bg2 → bg1 → iwd → iwd2 → pst (pst and iwd2 diverge most).

Each area and each game can go to a different person after step 1.
