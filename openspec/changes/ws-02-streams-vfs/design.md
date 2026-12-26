## Context

See `proposal.md` for D9 to D17. Verified in Blood 0.0.23: a `Copy` struct may borrow a slice, and
`std.sys.Fs.mmap_ro_os` maps empty files and works in `std.sys.MemFs`.

## Code changes

- `blood/streams/`, namespace `gemrb.streams`, dependencies `gemrb.geom` and `gemrb.strings`, `caps` for
  files and environment:
  - `streams.blood`: `Reader`, `File`, `Writer`.
  - `vfs.blood`: paths, case, directories, filters.
  - `cache.blood`: the file cache.
- `blood/cabi/`: exports `gemrb_blood_stream_decrypt`, `gemrb_blood_fix_path` and
  `gemrb_blood_resolve_case`. The path functions write to a buffer of the caller and return the length,
  or -3 for a buffer that is too small. `gemrb_blood_fix_path` only cleans up separators, in any encoding;
  `gemrb_blood_resolve_case` returns -2 for a path that is not UTF-8. Version 1 stays, because no existing function changes.
- `gemrb/core/Streams/DataStream.cpp` (`ReadDecrypted`) and `gemrb/core/System/VFS.cpp` (`FixPath`,
  `ResolveCase`): `#ifdef USE_BLOOD` branches. `ResolveCase` keeps its C++ checks for `CaseSensitive`
  and for an exact match before the call, so the frequent case stays cheap. After -2 the case of the path stays as it is.
- `blood/e2e/Vectors.cpp`: the files `streams.txt` and `known_differences_streams.txt`.
- `blood/e2e/Test_Bridge.cpp`: the tests of the exports and of the C++ functions that use them.
- `gemrb/tests/resources/streams/`: a zlib fixture made with zlib, not with Blood.
- `blood/AGENTS.md`: the exports, D9 to D17, and the replacements of the stream classes.

## Interface

The tests use these names. All are in `gemrb.streams`.

| Blood | C++ |
|---|---|
| `Reader.new(bytes: [u8])`, a `Copy` value that borrows | `MemoryStream` |
| `open(path) -> File`, linear; `File.reader()`, `File.close(move file)` | `MappedFileMemoryStream`, `FileStream::OpenFile` |
| `size`, `position`, `remaining` | `Size`, `GetPos`, `Remains` |
| `seek(at)`, `skip(offset: i64)` | `Seek` from the start and from the position |
| `check_encrypted() -> bool`, `set_big_endian(bool)` | the same |
| `read(count) -> Vec<u8>`, `read_into(mut [u8])` | `Read` |
| `read_u8`, `read_u16`, `read_u32`, `read_i8`, `read_i16`, `read_i32` | `ReadScalar`, `ReadEnum` |
| `read_point`, `read_size`, `read_region`, `read_region_as_points` | `ReadPoint`, `ReadSize`, `ReadRegion` |
| `read_name(count) -> Vec<u8>` | `ReadRTrimString`: cut at the first zero byte, without white space at the end |
| `read_line(limit: u64 = 0) -> Option<Vec<u8>>` | `ReadLine` |
| `slice(at, count) -> Reader` | `SlicedStream`, `SliceStream` |
| copy of a `Reader` | `Clone` |
| `Writer.new()`, `push_u8`, `push_u16`, `push_u32`, `push_point`, `push_filling(count)`, `push_name(bytes, count)`, `view_of`, `into_vec` | `WriteScalar`, `WritePoint`, `WriteFilling`, `WriteString` |
| `append`, `join(parts)`, `join_resolved(parts)`, `with_extension(name, extension)` | `PathAppend`, `PathJoin<false>`, `PathJoin<true>`, `PathJoinExt` |
| `fix_path`, `resolve_case`, `resolve_file_path`, `file_name` | `FixPath`, `ResolveCase`, `ResolveFilePath`, `ExtractFileFromPath` |
| `dir_exists`, `file_exists`, `modified -> Option<std.time.Timestamp>` | `DirExists`, `FileExists`, `FileModificationTime` |
| `list(path, hidden: bool = false) -> Vec<Entry>`, `Entry { name, is_dir }` | `DirectoryIterator` |
| `make_dir`, `make_dirs`, `remove_dir`, `remove_file`, `remove_files(path, condition)` | `MakeDirectory`, `MakeDirectories`, `RemoveDirectory`, `UnlinkFile`, `DelTree` |
| `has_extension(name, extension)`, `has_suffix(name, suffix)` | `ExtFilter`, `EndsWithFilter` |
| `home_path`, `user_profile_path` | the same |
| `cache_compressed(mut reader, cache_dir, name, compressed_size, overwrite) -> File` | `CacheCompressedStream` |

Failures of a reader are `OutOfBounds`, of the cache `CacheError` or `std.sys.IoError`.
File functions need `std.sys.Fs`, so tests can provide `std.sys.MemFs`.

## Decisions

- A reader borrows instead of owning, so a slice or a copy of a 100 MB archive costs nothing. The owner
  is a `File`, a `Vec` or a `Bytes`.
- Decryption happens on reading, because the position decides the key byte and the file is read-only.
- `compressed_size` is only used to step over a member that is cached. The end of the zlib data
  decides how much is read, as in C++.
- The vectors avoid inputs that hit a defect. Those are in `known_differences_streams.txt`, where tests assert
  both values.

## Risks

- A mapped file that another program shortens crashes the reader. C++ has the same risk.
- `ResolveCase` lists and sorts each directory of a missing path. The demo replay shows whether this costs time.
- `blood test --asan` cannot run here; `--guard` is the gate, as accepted in WS-01.

## How to run

```sh
blood/check.sh          # while working
blood/check.sh full     # the whole E2E suite
```
