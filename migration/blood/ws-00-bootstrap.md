# WS-00 Bootstrap

**Depends on:** – · **Unblocks:** all · **Owner count:** 1–2

## Scope

Set up everything the other workstreams need before they port code.

## Deliverables

1. `blood/workspace.blood` at the repository root:
   ```blood
   Workspace {
       members: ["blood/*"]
       toolchain: "0.0.23"
   }
   ```
   One package per workstream area, named `gemrb.<area>` (`gemrb.strings`,
   `gemrb.streams`, `gemrb.res`, `gemrb.formats`, `gemrb.image`, `gemrb.audio`,
   `gemrb.movie`, `gemrb.host`, `gemrb.gui`, `gemrb.world`, `gemrb.fx`,
   `gemrb.script`, `gemrb.save`, `gemrb.guiscripts.<game>`, `gemrb.engine`,
   `gemrb.app`). Each sets `caps` to the minimum it needs.
2. **Test harness**: helper package `gemrb.testkit` with
   - `fixture_path(rel)` → path under `gemrb/tests/resources`,
   - `with_demo_game` placeholder (filled by WS-11/16),
   - hash helpers for pixel/PCM/bytes comparisons.
3. **C++ trace hooks** for the differential oracle (see
   [02-test-parity.md](02-test-parity.md#differential-oracle)): CMake option
   `GEMRB_TRACE`, trace writer in `core/`, input recorder/replayer.
4. **Local checks**: `blood check`, `blood lint`, `blood test` and `make test` run
   in `blood-dev-box`, whose image has the pinned toolchain and all dependencies.
   No CI job.
5. `blood/AGENTS.md` / contributor notes: naming (`blood guide naming`), test
   layout (`*_tests.blood`).

## Acceptance

- `blood test` runs an empty smoke test locally.
- `make test` passes, and the C++ build does not need the Blood toolchain.
- C++ build with `GEMRB_TRACE=ON` produces a trace for a 60 s demo session.

## Notes

- `.Blood` package sources fetch from GitHub at the compiler tag; the build needs
  network or a pre-filled `BLOOD_PKG_CACHE`. Commit `package.lock`.

## Decisions and deviations

Recorded when this workstream was done. The full spec is in `openspec/specs/`.

- `workspace.blood` is at the repository root, not in `blood/`: `members: ["blood/*"]` resolves
  only from there.
- All packages start with `caps: []`. The packages for GUI scripts are in `blood/guiscripts-<game>/`.
- `gemrb/includes/globals.h` got a hook in `GetMilliseconds()`, outside `gemrb/core`. Without a
  fixed-step clock, two replays of the same input diverge. It is compiled only with
  `GEMRB_TRACE=ON`, and the user allowed it.
- No `package.lock` yet: no package has a dependency outside the workspace.
- `blood test --asan` does not run in `blood-dev-box`: Clang's `compiler-rt` is missing from the
  image. `blood test --guard` runs instead.
- Input is recorded for mouse, keyboard and text, not for touch and controllers.
- The bridge that this workstream added (`USE_BLOOD`, `gemrb.cabi`) was deleted later. Do not add it again, see
  [01-strategy.md](01-strategy.md#no-bridge-between-c-and-blood).
- How to use the trace and the replay is described in
  [blood/AGENTS.md](../../blood/AGENTS.md).

## Worker task

The spec given to the Orca worker that runs this step is
[tasks/ws-00-bootstrap.md](tasks/ws-00-bootstrap.md).
