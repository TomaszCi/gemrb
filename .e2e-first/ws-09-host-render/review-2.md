# WS-09 host, renderer and input, review 2

Checked at b64825bd9 by reading the diff since eaca4650d and by experiments in scratch copies. "Measured" means run; "read" means found by reading only.
No further round follows, so each finding says whether it must be fixed before the merge.

Result: all 12 findings of round 1 are fixed or decided and documented. 7 new findings, all low. Nothing in the code blocks the merge.
Only finding 1, a line of documentation, should be corrected before it.

## Findings

### 1. `impl`, low: the times in `AGENTS.md` are too good. Fix before the merge
`blood/AGENTS.md:415`. It says 3 ms for `ADD`, `MUL` and `MOD`, and 4 for `SRC`, `DST` and `ONE_MINUS_DST`; the coder reported 2.8 for `ADD`.
- Measured in 4 runs with `blood test --release`: `ADD` 4.9 to 5.6 ms, `MOD` 4.8 to 5.0, `SRC` 6.1 to 6.8. `BLENDED` takes 2.3 to 3.4, so "about 2" is nearly right.
- Fix: write about 5 and 6, or say how the other numbers were measured.

### 2. `test`, low: the pixels behind the last 8 have no test for most blend modes. Can be accepted
`blood/host/surface_tests.blood:85` and `:164`.
- This is new: T408 draws rows of 8, which are now all done at once, and the rows of 1 to 17 are drawn only with `BLENDED`. So two mutants that round 1 caught now survive: `ADD` without the alpha, and `MUL` without it. The same change in the single pixels of `SRC` survives too.
- `SRC`, `DST` and `ONE_MINUS_DST` for 8 pixels may also lose the alpha of the result unnoticed.
- The code is right: 104 random pixels, 40 times for each of the 7 modes, are equal in groups of 8 and one by one, with alpha (measured).
- Fix: let the test of rows of any length go through all modes. It is a small change and worth doing soon.

### 3. `test`, low: the mixing by a stencil is tested only at x = 0 and inside the stencil. Can be accepted
`blood/host/surface.blood:139` and `:205`.
- Surviving mutants: the background is read from the start of the row and not from below the sprite; a row outside of the stencil is blended twice; the alpha is not mixed. The last one shows only on surfaces that are not opaque.
- The code is right (read). Fix: use `MOD` as well in "sprites larger than the stencil".

### 4. `test`, low: the errors of textures have no test. Can be accepted
`blood/host/sdl.blood:296`, `HostState.show`.
- All 5 mutants survive: never logged, logged for each frame, logged only once ever, and the results of the update or the copy ignored.
- The code is right: with a missing renderer, two failures, two pictures and two failures again give 1 1 1 1 2 2 messages in total (measured, with the private method opened).

### 5. `impl`, low: the quality of scaling belongs to SDL and not to the window. Can be accepted
`blood/host/sdl.blood:120`, `Window.open`.
- Measured: a window opened with `best`, then one with `nearest`; the first one shows the nearest pixel, because its texture is made at the first `present`. A new size of the surface has the same effect later.
- The engine has one window. The comment "the textures of `present` take it from here" hides this. Fix if there is ever a second window: set the hint before `create_texture`.

### 6. `impl`, low: a very wide view of the map still traps
`blood/host/fog.blood:70`, `fog_shapes`. Can be accepted.
- Measured: a view at x = 1000 with a width of `i32.MAX` overflows. `is_far` looks at the place, not at the size. No screen has that size.

### 7. `impl`, low: smaller points. Can be accepted
- Only what the window itself knows ends the text input inside `poll`. If a listener starts it by a hot key, the keys behind it in the same `poll` still arrive as keys (read). `AGENTS.md` says that all events are read at once, which is enough.
- `Window.open` has a new advice of `blood lint` (`bool_param_flag`), where the package had none. `vsync` and `gamepads` are easy to swap.
- Drawing with a dithered stencil takes 13.7 to 14.4 ms for a full screen, and took 11.9 to 13.0 before. Sprites behind walls are small.
- `tasks.md`: 2.7 and 3.1 are still open. Tick them when they are done.

## The findings of round 1

| # | State | How it was confirmed |
|---|---|---|
| 1 pointer of the system | fixed | T422 asks SDL; the mutant without it is caught |
| 2 lights with equal sides | fixed, D139 | test and 3 mutants caught; the vectors show the C++ defect |
| 3 key after a click | fixed | test for press, finger and redraw; 4 mutants caught |
| 4 vertical synchronisation | parameter, off by default, documented | read; the software renderer cannot show it, and the mutant survives |
| 5 quality of scaling | parameter, `best` by default | test; see finding 5 |
| 6 fog as drawn | fixed | the 4 mutants are caught |
| 7 SDL layer | fixed but for what cannot be seen | see Mutations |
| 8 surfaces and triangles | fixed | all of its mutants are caught |
| 9 stencils in four modes | fixed, D137 | test, and 4 of 5 mutants of the mixing itself caught |
| 10 slow blend modes | fixed | `ADD` is about 10 times faster (measured) |
| 11 unlisted differences | parameter `gamepads`, D140, D141, note for WS-10 | read; tests for each but the note |
| 12 traps | fog far away fixed, ellipse has a comment | test; see finding 6 |

## Mutations

113 tried, 87 caught, 26 not.

- The 66 of round 1: 58 caught, 8 not.
  - Of the 39 that survived then, 33 are caught and 6 are not. The coder counts 34 and 5; I also count a finger that is down and is not remembered, which has the same cause as the finger moves.
  - The 6 are the texture after a lost device, two for fingers, two for the text area, and `capture_mouse`.
  - With the `dummy` driver, `SDL_CaptureMouse` gives -1 ("not supported") and there are no touch devices (measured). SDL has no question for the text area (read). So those five cannot be seen there. The texture could be tested if `read_event` were not private to its file.
  - The other 2 were caught in round 1 (finding 2).
- 47 new ones: 29 caught, 18 not. 3 are in finding 2 and 3 in finding 3, 5 in finding 4. The others:
  - `vsync` ignored; the defaults of `vsync` and `quality`, because the tests always pass their own.
  - Two for the systems of SDL: more are stopped than were started, or controllers count as started although they failed. Neither shows with one window.
  - Two for the limit of 1024 pixels: 1000 and a million. It is only about speed.

## Times

1920 by 1080, `--release`, both commits in turns, 4 runs each, in ms:

| | 19284e5d2 | b64825bd9 |
|---|---|---|
| full frame (sprite, 5222 fog shapes, `present`) | 14.1, 12.8, 12.9, 13.0 | 12.6, 13.1, 12.9, 13.2 |
| `ADD`, RGBA | 59.0, 53.1, 54.1, 53.5 | 5.1, 5.2, 5.4, 5.6 |

The frame is not slower. The higher numbers of the coder come from load or chance. The claim of 11 to 15 ms holds, 2.8 ms for `ADD` does not.

## Checked without a finding

- Dividing by 255 for 8 pixels: right for all numbers up to 255 * 510, after the limit to 255 (measured for each).
- Fog at and around the limit of 1024 pixels is black where it should be, with at most 101 shapes (measured).
- Which systems of SDL are started and stopped, also if opening fails (read, and T423 for the good case).
- `blood check`, and `blood test --guard`: 465 of 465. `vectors_e2e.py` with the existing build: 3 of 3. `host_e2e.py` under xvfb: green. `openspec validate --strict`: valid.
- Documents: SDL2 is approved and `ui` stays open in all plan files and in `proposal.md`. No old "still to approve" and no "D130 to D138" is left. The branch `blood/ui-evaluation` exists.

## Not checked

- C++ was not rebuilt; CTest and `blood/check.sh full` were not run.
- No real display, graphics driver, touch screen or controller, so also no real vertical synchronisation.
- The table about `ui` in `01-strategy.md` was not verified.
