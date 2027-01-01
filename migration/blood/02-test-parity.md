# Tests as the correctness guide

## Inventory of existing tests

GoogleTest, built with `-DUSE_TESTS=ON`, run by `make test` (headless: under `xvfb`).
Counts are `TEST`/`TEST_F`/`TEST_P` macros.

| Test file | Cases | Fixture data | Covers | Gates WS |
|---|---|---|---|---|
| `core/Strings/Test_String.cpp` | 21 | – | `String` helpers, case, trim, split | 01 |
| `core/Strings/Test_CString.cpp` | 3 | – | `FixedSizeString` / `ResRef` | 01 |
| `core/Strings/Test_StringView.cpp` | 3 | – | `StringView` | 01 |
| `core/Strings/Test_UTF8Comparison.cpp` | 2 | – | case-insensitive UTF-8 compare | 01 |
| `core/Test_MurmurHash.cpp` | 1 | – | hash values | 01 |
| `core/Test_Orient.cpp` | 1 | – | orientation math | 01 |
| `core/Test_BucketPriorityQueue.cpp` | 8 | – | path-finder queue | 01 (data structure), 11 |
| `core/Streams/Test_DataStream.cpp` | 11 | `resources/streams/*` | endian reads, encrypted streams, writes | 02 |
| `core/System/Test_VFS.cpp` | 19 | `resources/VFS/encoding` | paths, case-insensitive lookup, encodings | 02 |
| `2DAImporter/Test_2DAImporter.cpp` | 12 | `resources/2DAImporter/*` | 2DA parse, encrypted | 04 |
| `IDSImporter/Test_IDSImporter.cpp` | 8 | `resources/IDSImporter/*` | IDS parse, encrypted | 04 |
| `INIImporter/Test_INIImporter.cpp` | 9 | `resources/INIImporter/sample.ini` | INI parse | 04 |
| `BMPImporter/Test_BMPImporter.cpp` | 1 (param.) | `resources/BMPImporter/*` | BMP v3/v5/8-bit | 05 |
| `PVRZImporter/Test_PVRZImporter.cpp` | 5 | generated | DXT1/DXT5 decode | 05 |
| `core/Test_Palette.cpp` | 5 | – | palette versioning, copy | 05 |
| `SDLAudio/Test_RingBuffer.cpp` | 4 | – | audio ring buffer | 07 |
| `core/Test_EventMgr.cpp` | 2 | – | key/mouse event mapping | 09 |
| `core/Test_GlobalTimer.cpp` | 8 | live demo game | game time, fades, shakes | 11 |
| `core/Test_CharAnimations.cpp` | 3 | live demo game | animation resref resolution | 11 |
| `core/Test_PathFinder.cpp` | 92 | synthetic maps (`SearchMapBuilder.h`) | A*, sizes, bumping | 11 |
| `core/Test_Movement.cpp` | 24 | `TestGameMap.h`, live | movement, bump, traversability | 11 |
| `core/Test_Map.cpp` | 4 | live demo game | map queries | 11 |
| `core/Test_Game.cpp` | 1 | live demo game | game load | 11, 16 |
| `core/Test_SaveGame.cpp` | 1 (param.) | `resources/saves/0 - bg1`, `saveTesting.ini`, `saveDiffer.sh` (+ `iediff`) | load → save → diff | 14 |

Other checks:
- `demo/` game started headless (`run-or-dump.sh`), and the AppImage run
  with `-q gemrb/tests/minimal`. These are the end-to-end smoke tests.
- `GUIScripts/demo/Tests.py` (`RunTests`): in-game TextArea tests run by the demo.

Fixtures used by the live tests: `LiveGameFixture.h` loads `demo/tester.cfg`
(GameType `demo`, `AudioDriver = none`, `UseAsLibrary = 1`).

## How each test is ported

1. Copy the test cases one-to-one into `<module>_tests.blood`, keeping the
   GoogleTest name in the Blood test name: `test "DataStream.ReadLE"`.
2. Read the same fixture files from `gemrb/tests/resources` (one copy, shared by
   both suites). Use `provide { std.sys.MemFs }` only for tests that write files.
3. `TEST_P` parameter lists become a `for` loop over a `const` table inside one
   test, or `(seed: u64)` when the parameters are random.
4. Live-game fixtures become a test helper `with_demo_game(fn)` that boots the
   Blood engine on `demo/` once per test file, with no window
   (`SDL_VIDEODRIVER=dummy`) and a null audio layer.
5. Never weaken an assertion. Where Blood may give
   another result than C++ is settled in [Known differences](#known-differences), and nowhere else.

## Gaps and new tests

Areas without unit tests, which carry the most risk, get new tests **before**
the port, written against the C++ code, then ported with it:

| Area | New test |
|---|---|
| Image formats (BAM, MOS, TIS, PLT, PNG) | decode fixtures → pixel hash |
| Game formats (CRE, ITM, SPL, EFF, STO, DLG, PRO, ARE, WED, WMP, GAM) | read → write → byte compare; field dumps |
| TLK, KEY/BIF, SAV | read samples from `demo/`, `tests/minimal` |
| Audio decoders (ACM, OGG, WAV) | decode → PCM hash |
| BIK/MVE | decode N frames → frame hashes |
| Effects (opcodes) | one test per opcode family: apply to a stub actor, compare stats |
| GameScript | parse every BCS in `demo/`; triggers/actions on scripted scenes |
| GUI (CHU) | load each CHU window, check control rects and ids |
| GUIScript API | record every `GemRB.*` call and result during a demo session |

## Differential oracle

For modules too large to cover with hand-written tests (Actor, EffectQueue,
GameScript, Interface), use the C++ engine as the oracle:

1. **Trace hooks** (WS-00): add a compile-time option to the C++ engine that
   writes a trace per AI tick: actor positions, stats hash, action queues,
   globals, effect list hash, RNG calls.
2. **Recorded inputs**: a scripted input file (mouse/key events + seed) for the
   demo game and for BG1 and BG2, whose files are on the machine.
3. Run both engines with the same seed and inputs; the traces must be equal.
   First divergence = bug report with tick number. A defect that
   makes them differ is fixed in both engines: see [Known differences](#known-differences).
4. Use `verify.compare` for pure functions (parsers, stat formulas) with random
   input: the Blood implementation must agree with vectors from the C++ code.

RNG must be bit-identical between engines: WS-01 ports `RNG` first and the trace
records its draws.

## Known differences

**A defect of the C++ code is fixed in Blood and noted. It is never copied**, also not behind a switch or
for a trace. The user decided this on 2026-12-30. It holds for each result that is plainly wrong: against
the rules of the game, the comment in the code or the data. In doubt whether something is a defect or
meant that way, port it as it is, note it under "Open points" of the workstream file, and ask the user.

The note is a number (`D<n>`) in the list of `blood/AGENTS.md`, with what C++ does and what Blood does, a
line that a run of the C++ code wrote, if C++ can run it without undefined behavior, and a test of the
correct result. It is also a draft of a report for upstream (see [Upstream](01-strategy.md#upstream)).

A fixed rule that a fight or a script reaches changes the state and the order of the random draws, so from its
first use on a trace of a whole game differs from C++ in every line. The C++ engine does not get the same fix: the
user decided on 2026-12-31 that defects are fixed only in Blood. The test undoes the difference between two steps of
the trace, as T628 does for D910, and names its D number. A trace that runs on without this step is compared only up
to the first such difference.

Code that only the enhanced editions reach is not ported since 2027-01-01. It is no known difference and gets no D number:
vectors and traces use the settings of the original games, see [03-phases.md](03-phases.md#the-enhanced-editions-are-not-ported).

Tasks, after stage 12 of WS-11 is merged (they change files outside of this folder):

1. Mark in the list which differences a game can reach
   (`git grep -ohE '\bD[0-9]+\b' -- blood/AGENTS.md openspec | sort -u` gives the numbers).
2. Search for defects that were copied, and fix them, tests first: `git grep -n 'defect of C++' -- blood`, the
   decisions in the proposals that keep an odd behavior of C++, and the short rest in
   [WS-11](ws-11-world.md#open-points).
3. Before the first trace with effects (WS-12), list the reachable ones with the step that undoes each in a test.

## Reference build

The vectors and traces are only as stable as the build of the C++ code that writes them. Today:

- `cmake/Helpers.cmake` adds `-ffast-math` to every build, so results with floating point depend
  on how the compiler arranges the code.
- A build without link-time optimization gives other hashes for long walks in `world_ticks.txt`
  than the committed ones (seen in stage 8 of WS-11, the cause is open). So `blood/check.sh`
  builds with it.
- The image is built from `debian:trixie` without fixed versions, so a new image can bring another
  compiler.

Tasks, none of them done:

1. Fix the image: the digest of the base image, and the versions of the compiler and of the libraries
   that the C++ build links. Keep an offline copy
   ([WS-00](ws-00-bootstrap.md#development-box-follow-up)).
2. Try a reference build without `-ffast-math`, by an option of the build folder and without a
   change of the C++ tree, with and without link-time optimization. It is **not proven** that this
   removes the difference of the walks. If both builds then agree, this is the reference build. If
   not, find the cause before more vectors with floating point are added.
3. Regenerate all vectors once with the reference build, **only with the user's approval**, as
   committed lines can change, and compare Blood again.
4. Write the compiler, its version and the flags into the first line of each vector file, and let
   `vectors_e2e.py` fail with a clear message if the build at hand has others.

The generator of random numbers has the same limit: `RNG.h` draws through
`std::uniform_int_distribution` and `std::bernoulli_distribution`, whose results belong to the
C++ library. The vectors hold for the library of the image.

## Budgets

Speed and memory are tested against targets. The numbers are **targets, not measurements**, and the
first run of each benchmark may show that a target has to change. That is a decision of the user.

| What | Target or test | Where |
|---|---|---|
| a search of the path finder across `ar0100` | the benchmark of T572 (`bench_world_T572`), compared with C++. No target was set | WS-11, measured: 0.34 ms, C++ 0.17 ms |
| memory of the world over 20000 ticks with orders by chance | T629: at the end at most a tenth above that after 2000 ticks | WS-11, measured: 22 MB after both, in 36 s (82 s with `--guard`) |
| a movie of 640×480 | see [WS-08](ws-08-movies.md) | WS-08, measured |
| one frame of an area at 1920×1080: tiles, 50 actors, fog | median at most 16 ms, `python3 blood/e2e/frame_bench.py` | before WS-12, measured: 9.1 ms, without `Host.present` and windows, see [WS-16](ws-16-interface-core.md#one-frame-of-an-area) |
| one tick of the game, memory of the process | see [WS-16](ws-16-interface-core.md#performance-and-memory) | WS-16 |
| a call from Python and back | see [WS-15](ws-15-gui-scripts.md#spike) | spike |

Benchmarks run with `blood bench`, alone on the machine, and not as a part of `blood/check.sh`.

## Local gates

No CI is involved. Run the gates locally in `blood-dev-box` and report the results
to the user with the pushed branch (see
[Branch workflow](README.md#branch-workflow)).

`blood/check.sh full` is the gate. The table says what it runs today. See "Checks" in
[blood/AGENTS.md](../../blood/AGENTS.md) for the shorter runs to use while working. One gate runs at a
time, see [Order of work](README.md#order-of-work-on-one-machine).

| Gate | In `check.sh` | When |
|---|---|---|
| no bridge to C++ (`git grep`), `blood check`, `blood lint`, `blood/ie/generate.py --check` | both modes | before every feature branch push |
| `blood test --guard` without the tag `slow`, then the `slow` tests without the guard | both modes | before every feature branch push |
| `slow` tests with `--guard` | `full` | before every feature branch push |
| ticks of the demo areas with direct orders against the lines of C++ in `world_ticks.txt` (T627, T628), as a part of `blood test`. Without effects and scripts, and T628 undoes D910 | both modes | before every feature branch push |
| C++ build with `GEMRB_TRACE=ON`, and `blood_vectors` | `full` | before every feature branch push, until WS-17 deletes C++ |
| committed vectors equal those of the C++ build (`vectors_e2e.py`) | `full` | the same |
| C++ GoogleTest and the trace tests of the C++ engine (`ctest` under `xvfb-run`) | `full` | the same |
| window of the Blood host (`host_e2e.py` under `xvfb-run`) | `full` | the same |
| tests of the tools (`test_generate.py`, `test_mutants.py`) | `full` | the same |

Gates that do not exist yet. The workstream named adds each one to `check.sh full`, and it is active
from the merge of that workstream on:

| Gate | Added by | Needs |
|---|---|---|
| ticks of the demo areas with effects, then with scripts, both engines | WS-12, WS-13 | – |
| tests with the tag `game`: files and ticks of BG1 and BG2, both engines | WS-12 and each later one | game files, see [README.md](README.md#game-data-on-the-machine). Run before the user is notified |
| save-game round trip with `iediff` (`Test_SaveGame`) | WS-14 | the files of BG1. Without them C++ skips the test today |
| the Blood executable starts the demo game without a window and runs ticks | WS-16 | – |
| differential trace of a recorded demo session, C++ and Blood executables | WS-16 | – |
| the same with the GUI scripts, and the `GemRB.*` call trace | WS-15a | – |
| benchmarks against the [budgets](#budgets) | WS-16 | run alone, before the user is notified |

`blood test --asan` is not a gate: `--guard` replaced it when the image had no `compiler-rt`. The
user confirmed this on 2026-12-30.
