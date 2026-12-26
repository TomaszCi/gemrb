# Blood workspace of GemRB

Rules for the migration are in [migration/blood/README.md](../migration/blood/README.md).
Blood is pre-alpha: read `blood guide` and `blood guide std` instead of guessing.

Run the checks from the repository root:

```sh
blood check && blood lint && blood test
```

## Layout and names

- One folder per package: `blood/<area>/` holds the package `gemrb.<area>`. The packages of
  the GUI scripts are in `blood/guiscripts-<game>/`.
- Names follow `blood guide naming`. The namespace already says what a name is about, so write
  `strings.trim`, not `strings.trim_string`.
- `caps` starts empty. Add only what the code of the package needs, and use `test_caps` for
  what only its tests need.
- Commit `package.lock` when a package gets its first dependency outside the workspace.

## Tests

- Tests are in `<module>_tests.blood`, next to the module.
- A ported test keeps its GoogleTest name: `test "DataStream.ReadLE"`. A test name must
  not equal the name of a function in the package.
- `gemrb.testkit` has `fixture_path`, which is relative to the repository root, and the hashes
  for bytes, pixels and PCM samples.
- `blood/e2e/` holds the tests that run the C++ side. CTest runs them when `USE_BLOOD` or
  `GEMRB_TRACE` is ON.

## Calling Blood from C++

`cmake -DUSE_BLOOD=ON` builds `gemrb.cabi` into `libgemrb_blood.a` and `gemrb_blood.h` and links
them into `gemrb_core`. To add a function:

1. Write the code in the package of its area, with its tests.
2. Add that package to `deps` in `blood/cabi/package.blood`.
3. Add a wrapper to `blood/cabi/cabi.blood`:
   ```blood
   @export("gemrb_blood_hash")
   pub fn hash(bytes: [u8]) -> u64 {
       strings.hash(bytes)
   }
   ```
   The C name must start with `gemrb_blood_`. An export cannot be generic and cannot have
   `fails`. A slice becomes a pointer and a `size_t` in C.
4. Include `gemrb_blood.h` in C++, inside `#ifdef USE_BLOOD` if the C++ code stays as well.
5. Raise `abi_version` when an existing function changes its signature.

If a call traps, it returns 0. Check `blood_last_trap_code()` right after it, on the same thread.
See `blood guide ffi`.

## Trace and replay

An engine built with `cmake -DGEMRB_TRACE=ON` reads three environment variables:

| Variable | Effect |
|---|---|
| `GEMRB_TRACE_FILE` | writes the game state of every AI tick to this file |
| `GEMRB_RECORD_FILE` | writes the seed and the input to this file |
| `GEMRB_REPLAY_FILE` | replays this file as fast as possible and ignores live input |

If one of them is set, time advances by 33 ms per frame instead of following the system clock.
Set `PathfinderThreadsCount=0` in the configuration. The path finder threads finish in no
fixed order, so traces differ without it.

```sh
GEMRB_REPLAY_FILE=input GEMRB_TRACE_FILE=a.trace xvfb-run -a gemrb/gemrb -c demo.cfg
```

The input file starts with the seed. The number before each event is the main loop frame:

```
# comment
seed 7
200 mousemove <x> <y> <dx> <dy> <buttons held> <button> <modifiers>
202 mousedown 400 300 0 0 1 1 0
204 mouseup 400 300 0 0 0 1 0
210 keydown <key code> <character> <modifiers>
220 text <modifiers> <UTF-16 units...>
300 close
900 quit
```

`mousescroll` and `keyup` have the same fields as `mousemove` and `keydown`. `close` closes the
window: the demo quits, other games pause and ask first. The replay ends
after the last event. Touch and controller input is not recorded, and neither is the moment at
which a key skips a movie, because movies run their own loop.

Every trace line starts with the AI tick, so the first line of `cmp` or `diff` names the tick
where two engines diverge:

```
<tick> T time=<game time> rng=<number of draws>:<hash of the draws>
<tick> G <scope> <variable> <new value, or unset>
<tick> A <area> <id> <script name> <x> <y> stats=<hash> fx=<count>:<hash> q=<actions>
```

- `rng` covers the draws of the main thread since the previous tick.
- `G` lines list only variables that changed. The scope is `GLOBAL`, `KAPUTZ` or an area.
- `q` lists `<action id>:<hash of the parameters>`, with `*` before the current action.
- All hashes are 64 bit FNV-1a over little-endian values, as in `gemrb.testkit`.
