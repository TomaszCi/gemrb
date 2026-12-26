## Context

See `proposal.md` and `migration/blood/02-test-parity.md` (differential oracle).

## Code changes

- `workspace.blood`: members `blood/*`, toolchain pin.
- `blood/<area>/`: a manifest and one source file per area. `cabi` and `testkit` hold code.
- `cmake/Blood.cmake`: custom command for `blood build gemrb.cabi --emit staticlib`.
- `CMakeLists.txt`: options `USE_BLOOD` and `GEMRB_TRACE`.
- `gemrb/core/CMakeLists.txt`: links the library, adds `Trace.cpp`.
- `gemrb/core/Trace.{h,cpp}`: trace writer, input recorder and replayer, clock.
- Hooks in `gemrb/core`, all inside `#ifdef GEMRB_TRACE`: `Interface.cpp` (start, frame,
  tick, window close, end), `GUI/EventMgr.cpp` (events), `RNG.{h,cpp}` (seed, draws),
  `Scriptable/Scriptable.h` (read access to the action queue).
- `gemrb/includes/globals.h`: `GetMilliseconds()` returns the trace clock when it is active.
- `blood/e2e/`: `Test_Bridge.cpp` and `trace_e2e.py`, registered with CTest only when
  their option is ON.

## Decisions

- Input events are indexed by main loop frame, because menus take input before any AI
  tick exists. Trace blocks are indexed by AI tick.
- The clock step is 33 ms per frame, so an AI tick runs every second frame. A replay runs as
  fast as it can. Without a replay, frames are paced to real time, because someone is playing.
- Only draws of the main thread are traced. Path finder workers have their own random
  engine and are not ordered, so replays need `PathfinderThreadsCount=0`.
- Hashes are FNV-1a 64-bit, which `std.hash` in Blood also provides.
- `gemrb_core` keeps `gemrb_blood_abi_version` through a linker `--undefined` flag. No
  engine code calls Blood before WS-01.

## Risks

- Draws through `std::shuffle` or other engines are not traced. The code has none today.

## How to run

```sh
blood check && blood lint && blood test
cmake -B build-blood -G Ninja -DUSE_TESTS=ON -DUSE_BLOOD=ON -DGEMRB_TRACE=ON
cmake --build build-blood && cd build-blood && xvfb-run -a ctest --output-on-failure
```
