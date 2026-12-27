## Code changes

- `blood/host/`: the package `gemrb.host`. It depends on `gemrb.formats`, `gemrb.geom`, `gemrb.image`, `gemrb.log`, `gemrb.res` and `gemrb.strings`, and links
  `SDL2`. One file per area, each with its `_tests.blood`: `events`, `keymap`, `gamepad` (sticks and soft keyboard), `surface` (blits), `shapes`, `fog`, `effects`
  (lights, scaling, brightness, frame rate), `host` (the service) and `sdl`.
- `blood/geom/polygon.blood`: the rows of a filled polygon become public if they are not yet.
- `blood/e2e/HostVectors.h`: the vectors of this workstream. `Vectors.cpp` only includes it and calls it.
- `gemrb/tests/resources/foundations/host.txt` and `known_differences_host.txt`: the vectors. `gemrb/tests/resources/host/`: the key map fixture.
- `blood/AGENTS.md`: a section "Host" with D130 to D134 and the replacements. `migration/blood/ws-09-host-render.md` and `01-strategy.md`: the deviations.

No file of the C++ engine changes.

## Interface

The tests use these names. All are in `gemrb.host`.

| Blood | C++ |
|---|---|
| `Event { kind: EventKind, mods, time }`, with the data of each kind in `EventKind`; `EventType` for masks | `Event`, `EventType`, `EventTypeMask` |
| `Events.dispatch(event, now) { id, event => bool }`, `add_hot_key(key, mods) -> Option<u64>`, `add_monitor(mask)`, `remove`, and the state as methods | `EventMgr` |
| `KeyMap.load(ini, table)`, `lookup(name)`, `resolve(key, group)` | `KeyMap` |
| `Gamepad.set_axis`, `step(now, screen) -> Vec<Event>`; `SoftKeyboard.press(button)` | `GamepadControl`, `ProcessAxisMotion`, `DPadSoftKeyboard` |
| `Surface.new(size)`, `clip`, `clear`, `draw(sprite, at, Blit)`, `draw_part`, `draw_surface`, `sprite(region)`; `Blit { flags, tint, stencil }` | `VideoBuffer`, `BlitSprite`, `BlitGameSprite`, `BlitVideoBuffer`, `GetScreenshot` |
| `Surface.rect`, `point`, `points`, `line`, `lines`, `polygon`, `circle`, `ellipse`, `triangles` | `DrawRect` and the others, `DrawRawGeometry` |
| `fog_shapes(Fog) -> Vec<FogShape>`, `Surface.draw_fog` | `FogRenderer`, `FogMapData` |
| `light(size, intensity)`, `scale_down(sprite, ratio)`, `Surface.adjust(brightness, contrast)`, `frame_wait` | `CreateLight`, `SpriteScaleDown`, `SetGamma`, `SwapBuffers` |
| service `Host` with `present`, `poll`, `set_fullscreen`, `capture_mouse`, `start_text` and others; layer `Host.Sdl(Window)` | `Video`, `SDL20VideoDriver` |

## Decisions

- `Events.dispatch` calls one block with the number of each listener, which returns if a hot key takes the event. Listeners are numbers, because the
  caller owns the windows. The order is that of C++: hot keys until one takes the event, then monitors. It returns the requests to the window
  (capture the mouse, stop the text input), so events need no `Host`.
- Pixels are RGBA in this order in memory, as `Sprite.to_rgba` gives them.
- The buffers of C++ are surfaces that the caller draws on the last one in its order. `present` takes that one.
- SDL events are read from their bytes, at the places that `SDL_events.h` gives. The layout is part of the ABI of SDL2.

## Risks

- Drawing in software costs more with larger screens. The time of a full frame at 1920 by 1080 is measured and written into the report of the review. If
  it is too slow, rows are drawn with SIMD first.
- SDL2 can be `sdl2-compat` on new systems. Only the public API is used.

## How to run

Build the C++ side once per round, and only the program for the vectors:

```sh
cmake --build build/blood-check/cpp --target blood_vectors
```

These do not depend on each other, so they can run at the same time:

```sh
blood check
blood lint
blood test --guard
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
xvfb-run -a ctest --test-dir build/blood-check/cpp --output-on-failure -j4   # once, at the end
```
