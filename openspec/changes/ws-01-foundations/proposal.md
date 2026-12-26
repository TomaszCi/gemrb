# WS-01 foundations of the Blood migration

## Why

Every later workstream needs strings and game text encodings, geometry, random numbers,
hashes, containers, the Infinity Engine constants and logging in Blood. They have to behave
like the C++ code, because later engine traces are compared with it draw by draw.

## What Changes

- Fill `gemrb.strings`: string helpers, `ResRef` and variable names, encodings, case-insensitive
  UTF-8 comparison.
- Add the packages `gemrb.rng`, `gemrb.hash`, `gemrb.geom`, `gemrb.collections`, `gemrb.ie`
  (constants) and `gemrb.log`.
- With `USE_BLOOD=ON` the C++ engine takes its random numbers, Murmur hash and text conversions
  from Blood. The C++ implementations stay and are used in every other build.
- Add test vectors printed by the C++ code, and checks that they and the constants are current.
- Document the replacements for `EnumFlags.h`, `EnumIndex.h`, `Predicates.h`, `Callback.h` and
  `Holder.h`, and the known differences, in `blood/AGENTS.md`.

## Known differences from C++

D1 to D4 were confirmed on 2026-12-26 with a throwaway C++ program linked to `gemrb_core`.
D5 and D6 were found by reading the code and confirmed by the vector generator, D7 was
confirmed in review, and D8 was only read.
Blood has the correct behaviour. The C++ code keeps the defect.

| Id | C++ behaviour, as observed | Blood behaviour |
|---|---|---|
| D1 | `UTF8_stricmp` treats all non-ASCII characters of equal width as equal: "ä" = "ö", "ж" = "ä", "你" = "好" | characters are equal only if their lower case is equal |
| D2 | the main log level drops the more severe messages: at `ERROR`, `FATAL` is lost while `MESSAGE` and `DEBUG` are written | a level keeps itself and everything more severe |
| D3 | `StringFromTLK` cuts text in wide encodings (GBK, BIG5, EUCKR, SJIS) to a multiple of `sizeof(wchar_t)`, 4 on Linux: GBK `C4 E3` gives "", `C4 E3 BA C3 61` loses the "a", `61 C4 E3 BA C3` gives "" | all bytes are decoded |
| D4 | `LRUCache::Touch` on the only entry loses it for eviction: a cache of size 1 grew to 4 entries, and a cache of size 2 evicted the wrong entry and then read freed memory (AddressSanitizer) | the least recently used entry is evicted, and the size limit holds |
| D5 | `PlotEllipse` of a region of 1 by 1 wraps the radius to 65535 and gives the points of a huge circle | all points are the one pixel of the region |
| D6 | `FlipOrientation(S)` gives 16, the invalid orientation | S |
| D7 | text in CP1255 and CP1258 loses its last character, because `iconv` is never told that the text ends: CP1255 `E0` gives "" | the character is kept |
| D8 | `LRUCache::SetAt` of a key that exists evicts an entry first if the cache is full | nothing is evicted |

One more difference has no defined C++ result: if more than 16 edges of a polygon cross one row,
`std::sort` leaves the order of equal edges open, and single pixels may differ.

No engine code calls `LRUCache::Touch` or `SetMainLogLevel` today; only tests set the main level.
D1 affects file lookup of names with non-ASCII characters. D3 affects Chinese, Japanese and Korean games.

## Out of scope

- Any change of C++ behaviour in a build without `USE_BLOOD`, including fixes of D1 to D8.
  The only exception is the hang of the logger on exit (R21).
- Engine calls into Blood for anything but random numbers, Murmur hash and text conversion.
- The `log` package. This deviates from the plan, which names `std.Log` and `log`.
- Coloured log output, the log file and the message window as log targets (WS-10, WS-16).
- `includes/` files without game constants: `Platform.h`, `win32def.h`, `exports.h`,
  `attributes.h`, `plugindef.h`, `CocoaWrapper.h`, and the `PLUGIN_*` ids of `SClassID.h`.
  `RGBAColor.h` goes to WS-05.
- Functions of `globals.h`: those on `Scriptable` go to WS-11, the number parsing to WS-04.
- `ieVarsMap` (WS-11) and the global debug mode switch of `Debug.cpp` (WS-16). The debug mode
  constants are included.
- Targets other than Linux with glibc for the iconv binding.

## Decisions

Answers of the user:

- **Bridge:** random numbers, Murmur hash and encodings are bridged, only under `USE_BLOOD`.
  The C++ implementations stay. This deviates from the strategy, which deletes flipped C++ code.
- **C++ defects:** the four defects are fixed only in Blood. The C++ behaviour is not modified,
  and each difference is documented in `design.md` and `blood/AGENTS.md`. This deviates from
  `02-test-parity.md`, which fixes C++ first.
- **Logging:** `std.Log` only.
- **Text type:** UTF-8 `str`. Positions are byte offsets, not UTF-16 units.

- **Thin `gemrb.log`:** it stays on top of `std.Log`, because `std.Log` alone writes nothing and
  D2 needs a level filter to be correct in.
- **Polygon oddities:** two are reproduced as in C++. `PointIn` checks only the first span of a
  row that starts left of the point, so the right arm of a "U" is outside, and `IntersectsRect`
  is false for a rectangle that encloses the polygon.
- **Ellipse of 1 by 1 and flipped S:** the user chose the correct behaviour in Blood (D5, D6).
- **Lost last characters:** Blood flushes `iconv` (D7), so builds with `USE_BLOOD` keep them.
- **Logger hang:** the review found that `Logger::~Logger` can lose its wake-up, so that the engine
  hangs on exit. This is the one C++ fix of this change that applies to every build.
- **Memory checks:** `blood test --guard` is the gate. `blood test --asan` cannot run in the
  development environment and is reported as not done.

Planner defaults, not decided by the user:

- C++ behaviour other than D1 to D8 is reproduced.
- A history buffer of size 0 stays empty; in C++ it has undefined behaviour. A message sent directly to
  `std.Log` gets the label of its level.
- Polygons with corners that C++ computes with integer overflow work, or are refused as invalid.
- Bounded draws follow libstdc++, the library of the Linux builds. Other C++ libraries may
  draw other numbers.
- The generator gets its seed from the caller. Blood code does not read the clock for it.
- Where C++ asserts or has undefined behaviour, Blood fails or returns `.None`.
- Text conversion fails instead of returning an empty string. Only the C interface maps failures
  to an empty string.
- An ASCII character is equal only to an ASCII character when case is ignored, as in C++.
- Constants are `pub const`, because several C++ enums give two names to one value.
- `FATAL` is logged as `Error` and `COMBAT` as `Info` in `std.Log`. Both keep their GemRB label.
- `BucketPriorityQueue` is ported with its storage layout, because the layout decides which of
  several equally cheap entries comes first, and with that which path is found.
- One OpenSpec change for the parts 01a to 01d.
