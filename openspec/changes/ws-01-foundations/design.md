## Context

See `proposal.md` for the known differences D1 to D8 and `migration/blood/ws-01-foundations.md`
for the source files. The random numbers were prototyped in Blood: draw 10000 of seed 5489 and
12 bounded draws of seed 42 were equal to g++.

## Code changes

- `blood/strings/`: string helpers, `ResRef`, variable names, case-insensitive keys (the
  replacement of `StringMap`), comparison and encodings. `iconv.c` wraps `iconv`, because safe
  Blood has no address of a slice for its `char**`. The manifest gets `ffi` with `c_sources`.
- `blood/rng/`, `blood/hash/`: mt19937_64 with the bounded draw and the chance of libstdc++; Murmur3.
- `blood/geom/`: points, regions, geometry, orientation, polygons.
- `blood/collections/`: path finder queue with its occupancy bitmap, the caches, the history buffer.
- `blood/ie/`: `generate.py` computes the constants with the C++ compiler and writes `ie.blood`.
- `blood/log/`: a level and one function per level on `std.Log`, and a layer that writes to
  `std.sys.Stdio`.
- `blood/cabi/`: exports for raw, bounded and percent draws on a state buffer owned by C++, for the
  Murmur hash, and for decoding to and encoding from UTF-16. Version 1 stays, because no
  existing function changes.
- `cmake/Blood.cmake`: also depend on `blood/**/*.c`. `USE_BLOOD` becomes a public definition,
  because `RNG.h` is a template header that plugins compile too.
- `gemrb/core/RNG.{h,cpp}`, `MurmurHash.cpp`, `Strings/StringConversion.cpp`: `#ifdef USE_BLOOD`
  branches. The calls to Blood stay in the `.cpp` files of `gemrb_core`.
- `gemrb/core/Logging/Logger.cpp`: the destructor holds `queueLock` while it clears `running` (R21).
- `gemrb/CMakeLists.txt`: the target `blood_vectors`, excluded from `all` and not a CTest, and the
  new sources of `Test_blood_bridge`.
- `blood/e2e/`: `Vectors.cpp`, `vectors_e2e.py`, `bridge_e2e.py`, `test_generate.py`, `Test_Bridge.cpp`.
- `gemrb/tests/resources/foundations/`: the vectors, read through `gemrb.testkit`.
- `blood/AGENTS.md`: the new exports, the table of D1 to D8, and the replacements:
  `EnumFlags` becomes integer constants, `EnumIndex` an enum with `match` or a `Vec`, `Predicates` a
  closure parameter, `Callback` a message enum, `Holder` an owner with ids.

## Differences between the builds

| Case | Default build (C++) | `USE_BLOOD=ON` |
|---|---|---|
| Wide text in `StringFromTLK` | cut to a multiple of `sizeof(wchar_t)`; empty if the cut splits a character (D3) | all bytes are decoded; the wide flag is ignored |
| Last character of CP1255 and CP1258 text | may be lost (D7) | kept |
| Text converted to an encoding with shift sequences, such as ISO-2022-JP | lacks the closing sequence (D7); empty if the result does not fit the buffer, such as one "あ" | complete |
| Malformed or unencodable text, unknown encoding | empty string, `ERROR` message of `String` with the text of `errno` | empty string, `ERROR` message of `String` with the encoding and the kind of error |
| All other conversions, random numbers, Murmur hash | C++ | the same results |

The exports cannot fail, so they return the number of units, or -1 (unknown encoding), -2
(malformed text), -3 (buffer too small). C++ doubles its buffer and calls again on -3. A call that
traps is logged as an `ERROR` and gives an empty string. D1, D2, D4, D5, D6 and D8 are in code that the engine does not call in Blood, so
they do not change either build.

## Decisions

- The vectors are the oracle. They come from a build without `USE_BLOOD`; otherwise Blood would be
  compared with itself. `blood_vectors` stops the compiler when `USE_BLOOD` is defined.
- Rows of a known difference are in files of their own, `known_differences_*`. Tests assert both
  values, so a fix in C++ or a regression in Blood is noticed.
- Angles are compared with a tolerance, because the C++ build uses `-ffast-math`.

## Risks

- `sin` and `cos` of `f32` differ from glibc in the last bit for about one input in six. A sweep of
  rotated points gave equal integers, but the vectors cover only samples.
- iconv is the one of glibc. SJIS `5C` is "¥" there; other libraries may differ.
- `blood test --asan` needs the package `libclang-rt-19-dev`, which the development environment
  does not offer. The user accepted `--guard` as the gate instead.

## How to run

From the repository root:

```sh
blood check && blood lint && blood test && blood test --guard
python3 blood/ie/generate.py --check
python3 blood/e2e/test_generate.py

cmake -B build/cpp -G Ninja -DUSE_TESTS=ON -DGEMRB_TRACE=ON
cmake --build build/cpp && cmake --build build/cpp --target blood_vectors
python3 blood/e2e/vectors_e2e.py build/cpp/gemrb/blood_vectors
(cd build/cpp && xvfb-run -a ctest --output-on-failure)

cmake -B build/blood -G Ninja -DUSE_TESTS=ON -DUSE_BLOOD=ON -DGEMRB_TRACE=ON
cmake --build build/blood
(cd build/blood && xvfb-run -a ctest --output-on-failure)

cmake -B build/default -G Ninja -DUSE_TESTS=ON
cmake --build build/default
(cd build/default && xvfb-run -a ctest --output-on-failure)
nm -C build/default/gemrb/core/libgemrb_core.so | grep -c gemrb_blood_   # prints 0
```

Demo smoke run, which plays the demo in each engine and then compares both:

```sh
xvfb-run -a python3 blood/e2e/trace_e2e.py build/cpp/gemrb/gemrb build/cpp/gemrb/plugins
xvfb-run -a python3 blood/e2e/trace_e2e.py build/blood/gemrb/gemrb build/blood/gemrb/plugins
xvfb-run -a python3 blood/e2e/bridge_e2e.py build/cpp/gemrb/gemrb build/cpp/gemrb/plugins \
  build/blood/gemrb/gemrb build/blood/gemrb/plugins
```
