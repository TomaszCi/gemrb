# Evaluation of Blood's native `ui`

## Why

The first migration plan used Blood's package `ui` for the window, the input and the engine's own windows. WS-09 uses SDL2 instead, because
`ui` 0.0.23 did not build on Linux, and the user keeps the use of `ui` open. So far one build was run; everything else that is known comes
from reading the source. This change tests `ui` on the real machine, so that the decision rests on results.

## What Changes

- Run the tests R200 to R207 against `ui`, in an order in which an early failure saves the later work.
- Commit the results as `migration/blood/ui-evaluation.md`: each capability with its result, how it was tested, and the version of Blood.
- Answer two questions separately, since the answers can differ:
  - **A. Host:** can `ui` replace SDL2 behind the service `Host` of WS-09?
  - **B. Engine-own windows:** can `ui.kit` make the console, the options, the error dialogs and the game picker of WS-10?
- Nothing in the engine changes. The probes are kept in `migration/blood/ui-probes/`, outside of the Blood workspace, so that a probe that does not
  build cannot break `blood/check.sh`.

## What is known

| Capability | State for 0.0.23 on Linux | Basis |
|---|---|---|
| Build | fails: Blood compiles C code of fetched packages with `-fno-gnu-inline-asm`, and `ui` names its libraries with inline assembly | run |
| Official smoke test `ui.smoke.main` of the README | not tried | - |
| Mouse | left button, moves, vertical wheel. The README says that right and middle clicks are not delivered | read |
| Keys | presses and repeats, no releases; Ctrl arrives as `cmd` | read |
| Touch, gamepad | no code | read |
| Images | `upload_image`, `replace_image`, `v.image`; `upload_external` does nothing on Linux | read |
| `v.canvas` | no images, at most 256 strokes and 128 triangles; `v.tris` for more triangles | read |
| Text input | no input method under Wayland | read |
| Everything else in this plan | unknown | - |

## Pass criteria

| Question | Yes, if |
|---|---|
| A. Host | R200 to R204 pass without a patch of `ui` or of the toolchain, except that gamepads may come from another library |
| B. Engine-own windows | R200, R201, R205, R206 and R207 pass; right clicks and releases of keys are not needed there |

A question whose criteria fail is answered with "no, for this version". SDL2 then stays, and the failed scenarios are run again with a new
version of Blood.

## Out of scope

- Replacing SDL2, or any code of WS-10. If an answer is yes, that is a change of its own.
- macOS and Windows, for which there is no machine. The result says "not tested" for them.
- Touch screens, for the same reason, beyond the fact whether `ui` has an event for them.
- Accessibility, which GemRB does not have today.

## Decisions

- **Order:** the build comes first, since nothing else can run without it. If no allowed way builds, the evaluation ends there with "no".
- **Allowed ways to build:** the steps of the README, a newer Blood, or a fix from the Blood project. Removing the flag `-fno-gnu-inline-asm`,
  for example with a wrapper for the compiler, defeats a protection of the toolchain. It is done only if the user agrees to it, only for the probe, and
  never counts as a pass.
- **Outside contact:** a report to the Blood project is written as a draft. The user decides whether it is sent.
- **Tools:** the tests use Xvfb and the software Vulkan driver, which are installed. Tests under Wayland need a compositor such as `weston`; it is installed only
  if the user agrees, otherwise those scenarios are marked "not tested".
- **Numbers:** requirements start at R200 and scenarios at T500, so that the branches of the workstreams have room.
- **When:** after WS-09 is merged, since T504 and T514 compare with its host, and before WS-10, which needs the answer to question B.
