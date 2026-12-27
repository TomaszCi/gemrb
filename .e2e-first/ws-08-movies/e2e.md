<!-- SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org> -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# WS-08 acceptance handoff

## Files and mapping

- `gemrb/tests/resources/movies/` contains make.py, manifest.txt and 37 small synthetic .mve files. Two identical generations were verified. The generator also writes `blood/movie/inputs_tests.blood`. Its gzip payloads store a header, four-frame cycle and trailer. Untimed setup repeats each cycle fifteen times, so the public benchmark functions need no filesystem service.
- `blood/e2e/MovieVectors.h`, `blood/e2e/Vectors.cpp`, `gemrb/CMakeLists.txt` and `gemrb/tests/resources/foundations/movies.txt` provide the oracle. GetBitContext.cpp needs its own translation unit because its header has no include guard.
- `blood/movie/package.blood` declares dependencies. Clock is in caps because the helper wiring the two recording layers failed with service_wiring when Clock was only in test_caps.
- `openspec/changes/ws-08-movies/design.md` records the interface and clean-build command. The first three entries of tasks.md cover this phase.

Every Blood test starts with its scenario number and title.

| File | Scenarios |
|---|---|
| blood/movie/movie_tests.blood | T530 resource and byte opens, T532 Bink planes, T534 palette, T535 both depths and End, T544 setup rejection |
| blood/movie/playback_tests.blood | T531 missing and unsupported, T533 no track, T536 PST, T537 Bink audio, T538 Interplay audio, T539 device failures, T540 borders and clipping, T541 lateness, T542 input and restart, T543 subtitles, T545 damaged packets |
| blood/movie/throughput_tests.blood | T546 Bink and T547 Interplay workload checks plus bench_movie_T546 and bench_movie_T547 for the release median gate |
| blood/e2e/vectors_e2e.py | T548 test_T548_movies compares complete runs, including saved files, with extra checks for D814, D816 and D817 |

## Required API

See the Interface section of design.md for exact types and parameter order. Movie.open takes owned bytes, Movie.find takes a Manager and name, size and period report metadata, read returns an optional Packet, and Movie.play consumes the reader with screen, settings, subtitle enablement, cues, optional color and overlay callback. Expose MovieError, Outcome, Cue, Packet, Picture (including surface) and Native. Use the existing Host, Clock and AudioBackend services. The synthetic MVE header ends in 33 11 as in cannon.mve. The plugin literal ends in 11 33 but its string comparison stops at the embedded zero. Use the fixture bytes when checking all 26 bytes. The PST case specifies no playback output or leaked stream, without requiring a particular terminal status.

## Verification

Three targeted CMake build commands, two compilations of Vectors.cpp. The first failed on GetBitContext.h redefinitions and C++17-only syntax. The second fixed both and included existing runtime targets as authorized by the coordinator. The legacy EffectQueue initialization then asserted because opcode registration modules were absent. The third built FXOpcodes, IWDOpcodes and PSTOpcodes with the vector executable already current. The combined command is in design.md. No movie plugin target, full build, bridge build or CTest.

A preliminary capture aborted with heap corruption after a generator mistake in the raw-block Huffman code. I corrected that code from 17 to 19 and discarded the capture. The harness selects only the nine named shared clips. No deliberately malformed, mono Bink or trackless Bink case was selected. I reconstructed the intended layouts separately in Python and checked all four native picture hashes for each of the nine clips, including palette expansion, AC gradients, residual and both motion buffers. The stereo Bink packets have 960 samples each at 16000 Hz and distinct channels. The predictor clips reach both limits and unselected packets are absent. Only C++ generated the stored values.

The update and two consecutive comparisons passed all four Python tests, including independent T548 captures. Legacy child-process assertions and libpng warnings appear on stderr. There is no change to other reference or saved files.

With temporary failing declarations, blood check blood/movie passed. The native run executed 18 scenarios with 18 expected failures and no refusals. The guarded run also executed all 18 with the same result and passed an additional temporary check of the expanded benchmark inputs and six iterations (one warmup and five samples). The declarations and extra check have been removed. No performance result is available before implementation.

Final blood check, blood lint and blood test stop at load with only unbound_name for Picture, Movie, Outcome and MovieError. The test summary is `picked=0 executed=0 passed=0 failed=0 skipped=0 refused=1`. Picture and Movie block the metadata and pixel comparisons, Movie and Outcome block opening and playback, and MovieError blocks the benchmark workload. The implementation is absent. No production files or plugin sources were changed.

## Differences

| ID | Status | Evidence |
|---|---|---|
| D810 | Not exercised | DecodeFrame reads a dword unconditionally. Zero-track probe excluded. |
| D811 | Not exercised | Header defaults to zero channels and sound_init only assigns two. Mono Bink excluded. |
| D812 | Not exercised | ReadHeader clamps and DecodeFrame ignores an audio error. Testing either requires inconsistent input. |
| D813 | Not exercised | RenderFrame discards decoder return codes. Opcode 6 and damaged data are Blood-only. |
| D814 | Confirmed | bars packet two supplied raw unsigned bytes 0 0 0. T538 separately expects signed zeros. |
| D815 | Not exercised | IESubtitles is local to Interface::PlayMovie. The early lookup is inaccessible through the decoder and the final iterator dereference is unsafe. |
| D816 | Confirmed | All six MVE clips copied the fourth picture again on the false return. |
| D817 | Confirmed for copy omission and lookahead | Setting the Bink skip counter to one yielded three copies and four feeds. Every MVE had two feeds before the first wait. Relative Bink wake timing is source-only because the timer is suppressed. |

No findings were disproved. The proposal is unchanged.

## Round 1

Tests for the findings of review 1. Only tests, fixtures and the vector harness changed.

| Finding | Tests |
|---|---|
| 1 audio sizes | T537 `count` (packets 2 and 3 state 1924 and 4000 bytes for 1920) and `spare`. T545 `larger` and `cut` keep the refusals |
| 2 wrapped motion | T549 `wrap8` and `wrap16`. T545 `under` and `over` keep both limits |
| 3 picture in the second chunk | T549 `solo`. C++ loses its first picture, so that one is compared with the C++ hash of the same picture in `bars` |
| 4 variety and color | T550 `blocks`, `blocks2` and `crop`, T537 sound of `blocks` (DCT, 22050 Hz) and `blocks2` (RDFT, 44100 Hz), T549 variants of codes 7 to 10, T540 colors of `blocks` |
| 5 controller and touch | T542 buttons 0, 1 and 7 and one finger skip, buttons 2 and 11 do not |
| 6 no end marker | T549 `noend`. Half a chunk header after it stays Malformed |
| 7 first Bink picture | T551 `early` |
| 8 limit of pictures | manifest.txt says that `many` is refused for its index |

- `make.py` asserts that the varied clips contain every tree in both forms, run length, pattern, quantizer, scaled block, sound band, variant and
  side of the picture, so a new seed cannot silently lose coverage. The output is the same on every run. All older clips except `count` and both
  benchmark inputs are unchanged.
- T540 computes BT.601 in floating point from the native planes, which T550 compares with C++, and allows a rounding difference of one.
- C++ reads `blocks`, `blocks2`, `count`, `spare`, `wrap8`, `wrap16` and `solo`. The motion in the wrap clips stays inside the limit that C++ checks.
  `noend`, `crop`, `early` and the broken clips are for Blood only.
- One build of `blood_vectors`, without errors. `vectors_e2e.py` passes 4 of 4. In `movies.txt` only sections were added, no other vector changed.
- `blood test`: 484 of 488 pass. T537, T542, T549 and T551 fail for missing behaviour. T540, T545 and T550 pass already.
- With a prototype of the fixes in a scratch copy all tests pass. There the 26 mutants of the review and 12 mutants of the new behaviour are all caught.
- Hint for the fix of finding 3: the kept first picture must still be shown at 0 microseconds, and T549 checks that.
- Not tested: a sound packet that states less than one block, two fingers, a band quantizer above 95, mono sound that is not zero.
