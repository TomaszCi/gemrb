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
2. **C ABI bridge**: package `gemrb.cabi` that re-exports `@export` functions of
   the ported modules; CMake rule that runs
   `blood build gemrb.cabi --emit staticlib --emit-header ${BIN}/gemrb_blood.h`
   and links the result into `gemrb_core`. CMake option `USE_BLOOD` (default
   OFF until WS-01 flips the first module).
3. **Test harness**: helper package `gemrb.testkit` with
   - `fixture_path(rel)` → path under `gemrb/tests/resources`,
   - `with_demo_game` placeholder (filled by WS-11/16),
   - hash helpers for pixel/PCM/bytes comparisons.
4. **C++ trace hooks** for the differential oracle (see
   [02-test-parity.md](02-test-parity.md#differential-oracle)): CMake option
   `GEMRB_TRACE`, trace writer in `core/`, input recorder/replayer.
5. **CI**: new job `blood` in `.github/workflows/builder.yml`:
   install toolchain (pinned), Clang 19+, Vulkan loader + `wgpu-native` v29,
   Wayland/XCB/xkbcommon/FreeType/HarfBuzz/Fontconfig dev packages;
   run `blood check`, `blood lint`, `blood test`; keep `make test`.
6. `blood/AGENTS.md` / contributor notes: naming (`blood guide naming`), test
   layout (`*_tests.blood`), how to add an `@export` to the bridge.

## Acceptance

- `blood test` runs an empty smoke test in CI.
- C++ build with `USE_BLOOD=ON` links a trivial exported Blood function and
  `make test` passes.
- C++ build with `GEMRB_TRACE=ON` produces a trace for a 60 s demo session.

## Notes

- `.Blood` package sources fetch from GitHub at the compiler tag; CI needs
  network or a pre-filled `BLOOD_PKG_CACHE`. Commit `package.lock`.

## Worker task

The spec given to the Orca worker that runs this step is
[tasks/ws-00-bootstrap.md](tasks/ws-00-bootstrap.md).
