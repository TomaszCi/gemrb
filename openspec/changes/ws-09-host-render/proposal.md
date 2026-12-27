# WS-09 window host, renderer and input of the Blood migration

## Why

The movies (WS-08), the GUI (WS-10) and the main loop (WS-16) need a window, something to draw on, and input. Blood needs the same
pixels and the same events as C++, and a way to test both without a display.

## What Changes

- Fill `gemrb.host`: a `Surface` with all blits and shapes of `Video`, in software and without a dependency on the window.
- Events with the semantics of `EventMgr`: repeats, double clicks, modifiers, hot keys, monitors, touch and controllers.
- The key map, the pointer and the scrolling of gamepads, and the soft keyboard of the DPad.
- Fog of war, lights, scaling down of sprites, brightness and contrast, and the limit of the frame rate.
- A service `Host` for the window with a layer `Sdl`, bound directly to SDL2.
- Test vectors of the C++ code, and the 2 GoogleTests of `EventMgr`.
- Document the known differences D130 to D141, and what replaces the C++ classes, in `blood/AGENTS.md`.
- Correct `migration/blood/ws-09-host-render.md` and `01-strategy.md`, which expect the window from the package `ui`.

## Known differences from C++

Blood has the correct behaviour. The C++ code keeps the defect. All were found by reading the C++ code. T427 confirms them by a run;
one that the run disproves is removed from this list.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D130 | the numbers of controller buttons are used as bit masks, so button A is never held, and Y counts as B and X together | each button has its own bit |
| D131 | the count of repeats of a key or button wraps to 0 after 255 | it stays at 255 |
| D132 | with a connected gamepad whose stick is at rest, the pointer is moved to its own place in each frame | no event |
| D133 | a light of 1 by 1 is drawn with a radius of 65535, which writes outside of its memory and crashes | it has one pixel |
| D134 | the distances in lights with a radius above 255 are cut to 8 bits, which gives rings | the light fades to its edge |
| D135 | keys without a character are cut to 16 bits and count as another key: Caps Lock as 9, 0 of the keypad as b | they keep their own number and have no character |
| D136 | the origin of a sprite that is scaled down is divided as an unsigned number, so a negative one becomes huge | it is divided as it is |
| D137 | the shader dithers wherever the stencil is above 0, so a sprite is never hidden completely | a stencil of 255 hides it, as `Sprite2D.h` describes and SDL 1.2 did. The stencil also works with the blend modes that ignore the alpha (`MOD`, `SRC`, `DST`, `ONE_MINUS_DST`), by mixing the result with the background |
| D138 | if the dead zone grows above the value of a stick that is held, the pointer moves in the opposite direction | the direction is that of the stick |
| D139 | lights with equal sides take the distance of the wrong octant, so they have a dark band and a dark middle | the light fades from its middle to its edge |
| D140 | a byte above 127 in a `keymap.ini` that is not UTF-8 is bound as a key | it is ignored |
| D141 | a screenshot is opaque, and a size of 0 means the whole screen | `Surface.sprite` keeps the alpha, and a size of 0 gives an empty sprite |

## Out of scope

- Any change of the C++ engine, and exports for the C++ engine.
- SDL 1.2, OpenGL shaders and the software blitters for RLE sprites. The strategy drops SDL 1.2, and `gemrb.image` has no RLE sprites.
- Running the function of a key (`GUIScript`, WS-15), asking to quit, and blocking input in cutscenes (WS-16).
- Loading `fogowar.bam` and the mode of the fog that draws with it: C++ uses it only if asked for, or with SDL before 2.0.18.
- YUV frames of movies (WS-08), windows and cursors (WS-10), and which fog and stencils a map draws (WS-11).
- The soft full screen for KMSDRM, and the window icon.

## Decisions

The user asked to take the recommended option in doubt and gave the ACK for requirements in advance. These were decided that way:

- **Window: SDL2 instead of `ui`.** This deviates from `01-strategy.md`, and the user approved it on 2026-12-27. The use of `ui` stays open and needs more tests. `ui` 0.0.23 cannot be the host on Linux:
  - Blood compiles C code of fetched packages with `-fno-gnu-inline-asm`, and `ui` uses inline assembly where the headers of the desktop
    are installed. The link fails, and there is no setting for it.
  - Its code for X11 and Wayland drops the right and the middle button, all releases of keys, the horizontal wheel and touch. It has no gamepads.
  - `v.canvas` draws at most 256 strokes and 128 triangles and no images, and `gpu` has no driver, only a simulation.

  SDL2 is already needed by the C++ engine, and has all of it. `Host` is a small service, so a layer for `ui` can replace `Sdl` later.
- **Drawing in software:** one `Surface` in memory, shown as one texture. The result does not depend on a GPU and equals C++ for each flag.
  There are no textures per sprite, so the cache by palette version that the plan has is not needed.
- **Reference:** the software renderer of SDL2 through the C++ driver, with a tolerance of 2 per channel. It does not support the custom blend modes
  (`SRC`, `DST`, `ONE_MINUS_DST`) and stencils. The reference for them is `Pixels.h` and `BlitRGBA.glsl`.
- **Numbers:** requirements start at R130, scenarios at T400 and differences at D130, so that branches of other workstreams have room.
- **Bridge:** none, as for WS-03, WS-05 and WS-07.
- **Found by the test coder:** a stencil of 255 hides the sprite with dithering too (D137), and the pointer never moves against the stick (D138).
  Key map values of spaces bind nothing in C++ either, as a run showed, so that is no difference.
- **Review 1:** the recommended option was taken for each question about the spec. `Window.open` gets parameters for vertical synchronisation (off by
  default, the caller turns it on without a limit of frames, as C++), the quality of scaling (`best` by default, as C++) and gamepads (on by default).
  Lights with equal sides (D139) and stencils in all blend modes (D137) are corrected, D140 and D141 are listed. `Surface.draw_surface` always
  blends, so WS-10 has to clear the target where C++ copies.
  Fog is made only for the cells of the view that are on the map or next to it, so a view far away costs nothing. Mixing by a stencil may differ
  by 2 through rounding, but not at 0 and 255. A finger ends the text input even if touch is turned off, as the window does not know that setting.
- **C++ defects:** fixed only in Blood, as before.
- **Review:** at most 2 rounds, as the user asked.
