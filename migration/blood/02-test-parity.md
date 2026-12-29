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
5. Never weaken an assertion. If behavior must change, fix it in C++ first, in a
   separate commit, so both suites agree.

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
   demo game and, where available, local commercial game installs.
3. Run both engines with the same seed and inputs; the traces must be equal.
   First divergence = bug report with tick number.
4. Use `verify.compare` for pure functions (parsers, stat formulas) with random
   input: the Blood implementation must agree with vectors from the C++ code.

RNG must be bit-identical between engines: WS-01 ports `RNG` first and the trace
records its draws.

## Local gates

No CI is involved. Run the gates locally in `blood-dev-box` and report the results
to the user with the pushed branch (see
[Branch workflow](README.md#branch-workflow)).

`blood/check.sh full` runs the first five gates, with `--guard` in place of `--asan` and the trace
tests as the demo smoke run. See "Checks" in [blood/AGENTS.md](../../blood/AGENTS.md) for the
shorter runs to use while working.

| Gate | When |
|---|---|
| `blood check && blood lint` | before every feature branch push |
| `blood test` (native) | before every feature branch push |
| `blood test --asan` | before notifying the user |
| C++ `make test` | before every feature branch push, until WS-17 deletes C++ |
| Demo smoke (C++ and Blood executables) | before every feature branch push |
| Differential trace (demo game) | before every feature branch push, from wave 6 |
| Save-game round trip with `iediff` | before notifying the user, on machines with game installs |
