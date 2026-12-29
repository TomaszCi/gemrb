# WS-16 Interface, main loop, game controls

**Depends on:** WS-10, WS-11, WS-13 (and 07, 09) · **Unblocks:** 15a (gate), 17

## Scope

| Source | Lines |
|---|---|
| `Interface.*` (central state, init, main loop, flags, caches) | 4.3k |
| `InterfaceConfig.*`, `GemRB.cpp`, `GemRB.cfg.sample.in` | ~0.6k |
| `GUI/GameControl.*`, `GameControlDefs.h` | 3k |
| `GUI/MapControl.*`, `GUI/WorldMapControl.*` | ~1k |
| `DisplayMessage.*`, `GameData.*` (rest), `Calendar` wiring, `KeyMap` binding | ~2k |

## Design notes

- `Interface` is split, not ported: config → `gemrb.app.Config`
  (`config` package or own INI parser from WS-04), state → `Engine`, init →
  `provide { ... }` wiring at `main`, loop → own loop with
  `Host.poll`, a fixed AI tick (`GameLoop`), a draw pass, `Host.present` and `frame_wait`
  (WS-09 uses SDL2 instead of `ui`, [approved](01-strategy.md#deviation-sdl2-instead-of-ui)).
- `HandleFlags` (deferred actions: load game, quit, change window) → `Cmds`.
- `GameControl`: area viewport input (selection, formation, targeting cursors)
  and drawing; uses the `Surface` of WS-09.
- The loop calls the Python GUI scripts through `gemrb.python` between updates. Some calls have to happen during
  an update, see [WS-15](ws-15-gui-scripts.md#calls-from-the-engine-to-scripts). Build it together with 15a.
- Keep command-line flags and `GemRB.cfg` keys compatible.

## Tests

`Test_Game` (1) and live fixtures re-pointed at the Blood engine; demo smoke run
headless; differential trace on demo session; config parse tests from
`GemRB.cfg.sample.in` and `demo/tester.cfg`.
