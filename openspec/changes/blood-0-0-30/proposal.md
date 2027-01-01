# Upgrade Blood from 0.0.23 to 0.0.30

## Why

`ui` 0.0.23 did not build on Linux, so the question whether `ui.kit` can make the engine-own windows of WS-10 (console, options, error
dialogs, game picker) could not be tested. Since 0.0.24 it builds. The upgrade has to come before WS-10, and is cheapest between two stages of WS-12.

## What the new versions give the GUI

Linux, compared with the table in `01-strategy.md`. "Run" was tried on 2027-01-01 with 0.0.30 in a container of the image `blood-dev-box`.

| Capability | 0.0.30 | Basis |
|---|---|---|
| Build a program with `ui` | works, without a patch or a wrapper (release notes of 0.0.24, #6534) | run |
| Window, `ui.kit.switch` with its text, left click | work under Xvfb with the software driver | run |
| Right and middle button | delivered | README of `ui` |
| Releases of keys | still dropped, X11 and Wayland | read |
| `upload_external` | still does nothing | read |
| `v.canvas` | still at most 256 strokes and 128 triangles | read |
| `gpu` | still only the simulated layer | read |
| Input method under Wayland, horizontal wheel | still missing | README of `ui` |
| New: smooth wheel (0.0.28), multi-line `View.editor`, `range_slider`, Wayland fractional scaling (0.0.29), 1024 image slots (0.0.27) | useful for console and options | release notes |
| New: `text.font` (0.0.27), a TrueType parser in Blood | gives outlines and metrics | README of `text.font` |

What follows:

- **Question B of `ui-evaluation` (engine-own windows):** open again, and likely yes.
- **Question A (`ui` instead of SDL2):** still no, as releases of keys are missing. SDL2 stays the host of the game.
- **TTF fonts:** FreeType stays, as decided on 2026-12-30. `text.font` does not draw pixels, and text is compared with C++ pixel by pixel.

## What Changes

- The pin goes to 0.0.30 in `workspace.blood`, `package.lock` and the image.
- `blood/world`: one missing dependency in `package.blood`, and three `.clone()` in tests. A trial in a copy of `552a97814` needed nothing else:
  `blood rewrite` changed only the pin, `blood check` and `blood lint` pass, and so do all 1651 tests with `--guard`, the 9 slow ones, and the 13 of
  the Python spike. That commit is older than stage 1 of WS-12, whose code has not been tried with 0.0.30. `blood/fx` also uses `gemrb.log` without
  naming it in its `package.blood`, so it needs the same dependency.
- Documents that name the version as current. Measurements made with 0.0.23 keep that number.
- `ui-evaluation` is updated for 0.0.30 and run next.

## Out of scope

- Any use of `ui` in the engine. That is decided after `ui-evaluation`.
- New features of Blood in existing code, and the new advice of `blood lint`, which does not fail it.

## Risks

- **Speed:** not compared. The trial ran in a limited container on a busy machine. Task 3.2 measures both versions.
- **Branches that are open during the upgrade** get new refusals of the compiler after a merge: `undeclared_dep` and `view_escapes`. So merge
  the upgrade between two stages.
- **Blood releases almost daily.** Stay on 0.0.30 until there is a reason to move.

Going back is a revert of the commit and the old image; 0.0.23 stays installed next to 0.0.30.
