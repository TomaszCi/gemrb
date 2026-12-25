# WS-01 Foundations

**Depends on:** WS-00 · **Unblocks:** 02, 09, and every later WS

## Scope

| Source | Lines | Blood target |
|---|---|---|
| `core/Strings/*` (String, StringView, CString/ResRef, StringMap, UTF8Comparison, StringConversion, Iconv) | 1.3k | `gemrb.strings` |
| `core/Logging/*`, `Debug.*` | 0.6k | `std.Log` + `log` package; thin `gemrb.log` |
| `RNG.*` | small | `gemrb.rng` (bit-identical to C++, see note) |
| `MurmurHash.*` | small | `gemrb.hash` |
| `Geometry.*`, `Region.h`, `Polygon.*`, `Orientation.h` | ~1.5k | `gemrb.geom` |
| `EnumFlags.h`, `EnumIndex.h`, `Predicates.h`, `Callback.h`, `Holder.h` | small | dropped; replaced by enums / ids (document mapping) |
| `BucketPriorityQueue.h`, `LRUCache.h`, `Cache.h`, `CircularBuffer.h` | small | `gemrb.collections` |
| `includes/*.h` constants (`ie_stats.h`, `ie_types.h`, `globals.h`, `damages.h`, `strrefs.h`, `opcode_params.h`, ...) | ~3k (excl. `fmt`) | `gemrb.ie` constants and enums |

## Design notes

- `ResRef` (8 bytes, case-insensitive) → `@derive(Copy, Eq, Hash)` struct
  holding `[u8; 8]`, compare lowercase.
- Encodings: game text is in legacy code pages (via iconv). Check whether
  `std.text` covers the needed code pages (CP1250–1252, CP1251, GBK, Big5,
  Shift-JIS, EUC-KR); else FFI to iconv in `gemrb.strings`.
- `RNG`: port the exact generator and seeding so differential traces match.

## Tests (port one-to-one)

`Test_String` (21), `Test_CString` (3), `Test_StringView` (3),
`Test_UTF8Comparison` (2), `Test_MurmurHash` (1), `Test_Orient` (1),
`Test_BucketPriorityQueue` (8). Add: RNG sequence test against C++ output for
three seeds; polygon point-in/intersect tests.

## Split

01a strings + encodings · 01b geom + orient · 01c hash/RNG/collections ·
01d constants (mechanical, can be scripted from the headers).
