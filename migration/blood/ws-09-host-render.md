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

- **Deviation, approved by the user:** the host is SDL2 through FFI, not `ui`, whose use stays open. The reasons are in
  [01-strategy.md](01-strategy.md#deviation-sdl2-instead-of-ui).
- The game is drawn in software on a `Surface` in memory with its logical resolution, and shown as one
  texture, which SDL scales to the window. There are no textures per sprite, so no cache for them.
- Blit flags (tint, grey, sepia, shadow, half-trans, blend modes, mirror) are applied to rows of pixels.
  The reference is the software renderer of SDL2, and `Pixels.h` and `BlitRGBA.glsl` for what it cannot do.
- Input: SDL events → `gemrb.host.Events` with the semantics of `EventMgr` (key repeat, modifiers,
  double-click, drag, touch, gamepad).
- Video buffers (layers) → surfaces that the caller draws on each other in its order.
- What replaces each C++ class, and the known differences D130 to D138, are in `blood/AGENTS.md`.

## Tests

`Test_EventMgr` (2). Add: vectors of the C++ SDL output for each blit flag, compared with a tolerance, and
the window with the `dummy` driver of SDL and under Xvfb; key map tests from `demo/keymap.ini`.

## Split

09a host + input · 09b blits and shapes · 09c fog, light, screen effects.
