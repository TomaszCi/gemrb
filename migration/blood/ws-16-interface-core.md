# WS-16 Interface, main loop, game controls

**Depends on:** WS-10, WS-11, WS-13 (and 07, 09) · **Unblocks:** 17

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
  `provide { ... }` wiring at `main`, loop → `ui.app.Runner` `next()` with a
  fixed AI tick (`GameLoop`) and a draw pass.
- `HandleFlags` (deferred actions: load game, quit, change window) → `Cmds`.
- `GameControl`: area viewport input (selection, formation, targeting cursors)
  and drawing; uses WS-09 canvas.
- Keep command-line flags and `GemRB.cfg` keys compatible.

## Tests

`Test_Game` (1) and live fixtures re-pointed at the Blood engine; demo smoke run
headless; differential trace on demo session; config parse tests from
`GemRB.cfg.sample.in` and `demo/tester.cfg`.
