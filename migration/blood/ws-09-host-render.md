# WS-09 Window host, renderer, input

**Depends on:** WS-01, WS-05 · **Unblocks:** 08, 10, 16

## Scope

| Source | Lines |
|---|---|
| `core/Video/Video.*` (abstract video, VideoBuffer, blit flags) | 1.5k |
| plugins `SDLVideo` (SDL1.2/2, GL shaders, gamepad, DPad soft keyboard) | 5.1k |
| `GUI/EventMgr.*`, `KeyMap.*` | ~1k |
| `FogRenderer.*`, `Light.*` (draw side) | ~0.5k |

## Design notes

- Host: `ui.app.Runner` (one window) with `ui.WindowHost` at the root. The
  game frame is a full-window `v.canvas` (or a `gpu` surface if canvas cannot
  hold the fill rate). Keep the game's logical resolution and scale to the window.
- Sprites → textures once, cached by sprite id + palette version.
- Blit flags (tint, grey, sepia, shadow, half-trans, blend modes, mirror) become
  shader parameters. The GL shaders in `SDLVideo/Shaders` are the reference;
  `shader` package can run WGSL on CPU for tests.
- Input: `ui` events → GemRB `Event` (keep `EventMgr` semantics: key repeat,
  modifiers, double-click, drag, touch, gamepad). Gamepad support: check `ui`;
  else FFI.
- Video buffers (layers) → ordered draw lists per frame.

## Tests

`Test_EventMgr` (2). Add: render golden frames headless
(`ui.Window.headless`) for each blit flag and compare to C++ SDL output with a
tolerance; key map tests from `demo/keymap.ini`.

## Split

09a host + input · 09b sprite/texture cache + blitter shaders · 09c fog, light,
screen effects.
