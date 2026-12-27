# WS-09 host, renderer and input, review 1

Checked at 19284e5d2 by reading the C++ code and by experiments in scratch copies. "Measured" means run; "read" means found by reading only.

## Findings

### 1. `impl`, high: the pointer of the system stays visible over the game
`blood/host/sdl.blood:90`, `Window.open`.
- C++ hides it (`SDLVideo.cpp:29`, `SDL_ShowCursor(SDL_DISABLE)`), because the game draws its own. Blood never does, and `Host` and `Sdl` have no function for it, so WS-10 could not do it either.
- Measured: `SDL_ShowCursor(-1)` gives 1 (shown) in an open `Host.Sdl`. The scope leaves "cursors" to WS-10, but that is the drawing.
- Fix: hide it in `Window.open`, and ask SDL for its state in T425.

### 2. `spec`, medium: the upper half of square lights has a dark band
`blood/host/effects.blood:16`, `light`.
- The loop expects points in pairs with the distance of the first one for all four. `ellipse` gives a circle for equal sides, and the circle lists its octants in another order. So the wrong distance is used, and later points overwrite the middle.
- Measured: at 200 by 200 with intensity 255 the middle pixel has alpha 3 and its neighbours 253, and the rows just above it have 3 or 0. At 12 by 12 the middle has 43. 12 by 10 is right (255).
- C++ has the same defect: the vectors for 200 by 200 equal it. It is not in the list, and T418 checks the fading only at 1200 by 900.
- Recommended: a new known difference. Blood takes the distance from each pixel, the vectors leave out equal sides, and T418 checks the fading for a square light too.

### 3. `impl`, medium: a key right after a click in a text field is lost
`blood/host/sdl.blood:219`, `Host.Sdl.poll`, and `:354`, `read_event`.
- C++ dispatches each event before it reads the next, so a click ends the text input first. Blood reads the whole queue first, and drops keys with a character while text input is still active.
- Measured: text input on, then a click and the key `m` in one `poll`: only the click arrives. C++ (read) also gives the key. The same holds for whatever a listener changes, such as starting text input by a hot key.
- Fix: let the layer end text input when it reads a press, a finger down or a redraw request, as `Events.dispatch` asks for it, or give one event per call. Add this case to T423.

### 4. `spec`, medium: no vertical synchronisation
`blood/host/sdl.blood:104`, `create_renderer(window, -1, 0)`.
- Read: C++ asks for it if `CapFPS` is 0 (`Interface.cpp:463`), which is the default (`InterfaceConfig.h:85`). Blood never does, and neither the change nor `AGENTS.md` says so. The picture can tear.
- Recommended: a parameter of `Window.open` that sets `SDL_RENDERER_PRESENTVSYNC`.

### 5. `spec`, medium: the scaled picture is coarser than in C++
`blood/host/sdl.blood:90`.
- Read: C++ sets `SDL_HINT_RENDER_SCALE_QUALITY` from `ScaleQuality`, which is `best` by default. Blood sets nothing, so SDL takes the nearest pixel in every window of another size. T422 even expects that.
- Recommended: a parameter for the quality with `best` as its default, and T422 with the nearest pixel asked for.

### 6. `test`, medium: no test sees how the fog is drawn
`blood/host/fog.blood:190`, `draw_fog`, and `:210`, `drawn_fan`.
- Four mutants survive: every fan is the first one of the cache, fans are empty, their corners are swapped, and they are moved by a pixel. T416 compares only the list of shapes, T417 only the middle of cells, and T428 compares the window with the surface itself.
- Fix: draw a fog with several kinds of fans, and compare it with the same shapes drawn by `rect` and `triangles`, which T414 and T415 compare with C++.

### 7. `test`, medium: large parts of the SDL layer have no test
`blood/host/sdl_tests.blood`. These mutants survive, although T423 and T425 promise most of it:
- Mouse: `Move` never sent; moves and the wheel of `SDL_TOUCH_MOUSEID` not dropped; the gamepad does not follow the mouse; `capture_mouse` does nothing; the pointer is not put back after full screen.
- Wheel: `y > 1` does not switch to pixels; negative values do.
- Fingers: `TouchMove` never sent the right fingers (`move_fingers` left out); a finger that is down is not remembered.
- Controllers: never opened; `configure_gamepad` does nothing; the sign of a stick is lost; the soft keyboard is not used, or not reset.
- Resources: the window is not closed; textures and the text of the clipboard are not freed; the texture stays after a lost device.
- Text area wrong, or not updated with the size of the window; `refresh_rate` always none.
- The code itself was right in my probes. A controller made with `SDL_JoystickAttachVirtual` gave its button, both keys of the right stick and their release when it was removed.
- Fix: use such a controller, a mouse move, the wheel at 0,2 and -2,0, and a loop that opens 100 windows with a limit for memory. Finger moves need a real device under the `dummy` driver, so say in T423 that they are untested, or test `move_fingers` apart.

### 8. `test`, medium: gaps in the tests of surfaces and triangles
Surviving mutants in `surface.blood`, `shapes.blood` and `events.blood`:
- RGBA sprites are never mirrored. T409 uses only indexed ones.
- `draw_surface` partly outside on the left, with and without scaling, starts at the wrong column. `nearest` rounds down.
- `sprite` of a part beyond the left edge puts the pixels at the wrong place.
- `draw_masked`: a row above the stencil, `MOD` where the sprite is hidden, a call without `BLENDED`, and dithering of a sprite that does not begin at x = 0.
- 8 pixel blending: the alpha of the target, and its rounding. All targets are opaque, and `Rows.check` allows 2 and ignores alpha. A comparison with `gemrb.image.blend` for random pixels and widths from 1 to 17 would catch both.
- Triangles with counter-clockwise corners are not drawn.
- `Redraw` does not end the text input.

### 9. `spec`, low: a stencil between 1 and 254 does nothing in four blend modes
`blood/host/surface.blood:149`, `draw_masked`.
- Measured with grey 200 on 100: `MOD`, `SRC`, `DST` and `ONE_MINUS_DST` draw the whole sprite at 128 and 254, and nothing at 255. T411 says that 128 is half transparent, but tests only `BLENDED`.
- Read: the shader changes only the alpha too, which these modes ignore, so there even 255 hides nothing. That difference is not listed either.
- Recommended: mix the result with the background by the stencil for these modes, and widen D137.

### 10. `impl`, low: the other blend modes are about 20 times slower
`blood/host/surface.blood:297`, `blend_pixels`.
- Measured with `--release`, a sprite of 1920 by 1080, ms per draw: copy 1.4 to 1.7, `BLENDED` 2.5, `ADD` 49 to 55, `SRC` 52 to 55, `DST` 47 to 51, `MUL` 39 to 40, `MOD` 35 to 36. Tinted or grey RGBA takes 10, a dithered stencil 12, `adjust` 2.8, `present` 4.2.
- A frame of a full sprite, 5222 fog shapes and `present` takes 12.9 ms, near the claim of 9 to 12. But one full screen `ADD` alone misses 30 frames per second.
- `AGENTS.md` says only "slower". Fix: write the numbers there, or do `ADD` and `MUL` for 8 pixels too.

### 11. `spec`, low: differences that nobody listed
- `GamepadSupport=0` has no switch, as the coder says. Recommended: a parameter of `Window.open`, without which `SDL_CONTROLLERS` is not started.
- `keymap.blood:27`: a key above 127 in a Latin-1 `keymap.ini` is ignored (measured with `Map=\xe9`). C++ (read) binds that byte. Recommended: list it.
- `surface.blood:239`: `draw_surface` always blends. `Window.cpp:208` copies with `BlitFlags::NONE`. Recommended: leave it, and note for WS-10 to clear the target first.
- `surface.blood:264`: `sprite` keeps the alpha, and a size of 0 gives an empty sprite. In C++ a screenshot is opaque, and 0 means the whole screen. Recommended: list it.

### 12. `impl`, low: traps at extreme places
- `fog.blood:62`: `area.x + area.w` overflows if the view is near the limit of `i32` (measured). T413 promises this only for blits. Fix: clamp, or state the limit.
- `Surface.ellipse` of 3000000 by 2000000 traps in `geom.blood:306` (measured), as the coder says. The product is an `int` in C++ too. A comment is enough.

## The claims of the coder

- 442 tests: 430 passed in my copy with `--guard`; the other 12 are outside `gemrb.host` and failed because files were missing in that copy. After I added them, those three packages passed (228). `blood check` is green.
- `present` gives no errors of SDL: true (read), as `SDL_RenderPresent` has no result. Those of the texture calls before it are ignored, though, and could be logged.
- `SDL_MULTIGESTURE`: plausible (read). The finger event comes first and uses up the movement.

## Mutations

66 tried, 27 caught, 39 not. All of the 39 are in findings 6, 7 and 8.

## Checked without a finding

- Offsets, types and numbers of all SDL events, the sizes of buffers for C, and NUL ends (read).
- 200 windows opened and closed, and 400 surfaces of changing size: memory stays at 9.7 and 13.7 MiB.
- Text of 32 bytes without NUL and with invalid UTF-8, an invalid clipboard, fingers at NaN and infinity, the wheel at the lowest `i32`: no trap.
- Lines, rectangles and circles at the limits of `i32`, empty lists of points, lights from 1 by 1 to 24 by 24 and very long ones, `scale_down` by the largest `u32`, `adjust` at the limits: no trap.
- `vectors_e2e.py` with the existing build: 3 of 3. `host_e2e.py` under xvfb: green. `openspec validate --strict`: valid. `blood lint` reports nothing in `gemrb.host`.
- T400 to T429 all have a test. SDL2 is marked as a deviation that the user must approve in `README.md`, `01-strategy.md` and the files of WS-08, WS-09, WS-10 and WS-16. It is not marked so in `proposal.md`, which only calls it a deviation.

## Not checked

- C++ was not rebuilt, and CTest and `blood/check.sh full` were not run. C++ behaviour marked "read" was not run.
- No real display, graphics driver, touch screen or controller. The OpenGL shader was only read, also for the parity of dithering.
- Several windows at once, and a real loss of the device.

## Outside of the diff

- None that I confirmed, apart from the C++ defect in finding 2.
