# WS-00 bootstrap of the Blood migration

## Why

Every later workstream of the Blood migration needs a Blood workspace, a way to
link Blood code into the C++ engine, shared test helpers, and a C++ trace that
serves as the oracle for differential tests. None of this exists yet.

## What Changes

- Add a Blood workspace at the repository root, with one package per workstream area.
- Add the `gemrb.cabi` package and the CMake option `USE_BLOOD` (default OFF). It
  builds a static library and a C header, and links them into `gemrb_core`.
- Add the `gemrb.testkit` package: fixture paths, hash helpers, and a placeholder
  for the demo game.
- Add the CMake option `GEMRB_TRACE` (default OFF): a trace per AI tick, an input
  recorder and replayer, a fixed random seed and a fixed-step clock.
- Add contributor notes in `blood/AGENTS.md`.

## Out of scope

- Porting any GemRB module (WS-01 and later).
- CI. All checks run locally in `blood-dev-box`.
- Recording touch and controller events. Only mouse, keyboard and text are recorded.
- A tool that compares traces. `cmp` or `diff` shows the first difference, and each
  line starts with its tick number.

## Decisions

- **Plan ACK:** the user acknowledged the plan ("ack the plan") before this change
  was written. The change was not shown for a second ACK.
- **Clock hook (asked, user allowed it):** `GetMilliseconds()` is defined in
  `gemrb/includes/globals.h`, outside the edit list of the task. The user allowed a
  hook there, compiled only with `GEMRB_TRACE=ON`.
- **Location of `workspace.blood`:** the repository root, not `blood/`. The
  deliverable names the root, and `members: ["blood/*"]` resolves only from there.
- **Package `caps`:** every area package starts with `caps: []`, because it has no
  code yet. Each workstream adds what its code needs.
- **Runtime switches are environment variables,** so the engine configuration code
  stays unchanged.
- **E2E tests live in `blood/e2e/`,** because `gemrb/tests/` is outside the edit list.
