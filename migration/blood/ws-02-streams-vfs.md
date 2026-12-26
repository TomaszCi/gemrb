# WS-02 Streams and VFS

**Depends on:** WS-01 · **Unblocks:** 03, 07

## Scope

| Source | Lines |
|---|---|
| `core/Streams/*` (DataStream, FileStream, MemoryStream, SlicedStream, MappedFileMemoryStream, FileCache, PosixFile) | 1.3k |
| `core/System/*` (VFS, FileFilters, swab) | 1.1k |

## Design notes

- `DataStream` becomes a reader over an owned `std.bytes.Bytes` (or a mapped
  file) with little-endian helpers and the IE XOR "encrypted" mode.
  Writers: `std.sys.Fs` + a `Writer`.
- All file access goes through `std.sys.Fs`, so tests can use `MemFs`.
- VFS: case-insensitive path resolution on case-sensitive file systems. The C++ VFS
  has no directory listing cache; the one of `CachedDirectoryImporter` is part of WS-03.
- `FileCache`: extracts BIF/compressed members to the cache dir; keep paths and
  naming identical so mixed C++/Blood runs share the cache.

## Tests

`Test_DataStream` (11) on `tests/resources/streams/*`, `Test_VFS` (19) on
`tests/resources/VFS/encoding`. Add: sliced stream bounds, mmap vs file read
equality (property test with `verify`).

## Bridge

With `USE_BLOOD`, C++ calls Blood for the stateless parts: `gemrb_blood_stream_decrypt`,
`gemrb_blood_fix_path` and `gemrb_blood_resolve_case`. The C++ stream classes keep their
file handles and positions, and the C++ code stays for builds without `USE_BLOOD`.
