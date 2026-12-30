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
- `package.lock` came later, with the first dependencies outside the workspace (`image`, `verify`).
- `blood test --asan` does not run in `blood-dev-box`: Clang's `compiler-rt` is missing from the
  image. `blood test --guard` runs instead.
- Input is recorded for mouse, keyboard and text, not for touch and controllers.
- The bridge that this workstream added (`USE_BLOOD`, `gemrb.cabi`) was deleted later. Do not add it again, see
  [01-strategy.md](01-strategy.md#no-bridge-between-c-and-blood).
- How to use the trace and the replay is described in
  [blood/AGENTS.md](../../blood/AGENTS.md).

## Development box follow-up

Open tasks for `blood-dev-box`, from the audit of the plan and from the logs of WS-11 (2026-12-30). They change
scripts, the image and `blood/check.sh`, so each is a change of its own, and none is done. All work runs in one
container, see [Order of work](README.md#order-of-work-on-one-machine).

- [ ] **Limits of the container:** `--cpuset-cpus=0-6 --memory=10g --memory-swap=10g`, so that the host keeps one
  thread and 4 GB. The values are a proposal. After the first full gate with them, read `memory.events` of the
  container: if `max` or `oom` counted, raise the memory or lower `BLOOD_JOBS`.
- [ ] **`BLOOD_JOBS` in every shell:** without it `blood test` uses half of the cores, and only `check.sh` sets it.
  Set it where the image sets `PATH`, and confirm in a shell of an agent, not only in a login shell, that it is
  there. Two `blood test` runs at the same time are no way to use more cores: the second gets one worker.
- [ ] **One call for several files:** `blood test a.blood b.blood c.blood` instead of a loop with one call per
  file, as each call starts and compiles again. Say so under "Checks" in `blood/AGENTS.md`.
- [ ] **A copy for the guarded run of a slice:** the run of all of a package with `--guard` takes minutes and
  locks the checkout. Run it in a snapshot copy, as `check.sh` does for its parts, while the next test coder
  writes in the checkout. It stays the only test run at that time.
- [ ] **Split `blood/e2e/Vectors.cpp`:** it includes the vectors of all workstreams, so each change of one header
  compiles all of them again. One object per header.
- [ ] **Clean `~/.cache/blood`:** it grew to 11 GB within 5 hours of a stage. Find out what may be deleted while
  nothing runs, and do it at the start of each stage.
- [ ] **Offline copy:** the image comes from `debian:trixie`, the installer of Blood from the head of its
  repository, and the packages `image` and `verify` from a tag on GitHub. Blood is pre-alpha, so none of this
  has to stay there. Keep outside of the machine: the image (`docker save`), the folder of the toolchain
  (`~/.blood/toolchains/v0.0.23`), and the package cache, with their checksums in the repository. Fix the base
  image by digest, and the installer and `openspec` by version.
- [ ] **Compiler of the reference build:** fix its version in the image, see
  [Reference build](02-test-parity.md#reference-build).
- [ ] **More than one game:** the recipe `blood-dev-box-game` mounts one folder at `/game`. Let it mount BG1 and
  BG2, see [Game data on the machine](README.md#game-data-on-the-machine).
- [ ] **Work that is not pushed:** a stage runs for hours in the container before its branch is pushed. Push
  a branch for work in progress at the end of each slice, so that the only copy is not in the container.
  The prompts of the stages forbid a push today, so the user has to allow it.

## Worker task

The spec given to the Orca worker that runs this step is
[tasks/ws-00-bootstrap.md](tasks/ws-00-bootstrap.md).
