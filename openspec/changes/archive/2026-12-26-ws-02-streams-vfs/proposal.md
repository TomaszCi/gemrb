# WS-02 streams and VFS of the Blood migration

## Why

The resource manager (WS-03) and the audio decoders (WS-07) read all game data through data
streams, and find files whose names differ in case from what the game asks for. Both need these
parts in Blood, with the results of the C++ code for every valid file.

## What Changes

- Fill `gemrb.streams`: a reader over bytes or a mapped file, with little-endian and big-endian
  numbers, points, regions, names, lines, slices and the XOR encryption of the Infinity Engine; and a writer.
- Path functions, case-insensitive path resolution, directory listings, file filters, creation and
  removal of directories and files.
- The file cache for compressed members, with the paths and names of the C++ code.
- With `USE_BLOOD=ON` the C++ engine decrypts streams, cleans up paths and resolves the case of
  paths in Blood. The C++ code stays and is used in every other build.
- Test vectors of these functions printed by the C++ code.
- Document the known differences D9 to D17 in `blood/AGENTS.md`.

## Known differences from C++

Blood has the correct behaviour. The C++ code keeps the defect. All were confirmed on 2026-12-26
with a throwaway C++ program linked to `gemrb_core`, except D14, which was only read.

| Id | C++ behaviour, as observed | Blood behaviour |
|---|---|---|
| D9 | `FixPath` loses text if a path has doubled separators and a separator at its end: `a//b/` gives `a`, `a//b//c/` gives `a/b` | `a/b`, `a/b/c` |
| D10 | `FixPath("/")` gives an empty path | `/` |
| D11 | `ReadLine` never gets past a CR that is the last byte: the position stays before it, and each further call returns the error value | the CR ends the line, the next call finds the end |
| D12 | `Seek` in an encrypted `FileStream` is off by 2 bytes: byte 10 of the fixture reads 42 | 10, as in the mapped stream |
| D13 | a clone of an encrypted stream reads the encrypted bytes, and a second `CheckEncrypted` turns decryption off | a copy stays encrypted, a second check gives the same answer |
| D14 | a failed decompression leaves a partial file in the cache, which the next run uses as complete | nothing is written |
| D15 | a seek past the end fails, but leaves the position there, so that `Remains` wraps to about 2^64 | the position does not change |
| D16 | a slice that does not fit into its parent is created: a small one holds undefined bytes, a large one has the wrong size | the slice is refused |
| D17 | `MakeDirectories` drops white space at the end of the path, and `MakeDirectory` reports success if a file has that name | the name is used as given, and a file in the way is an error |

D1 of WS-01 also ends here for paths: C++ resolves `ä.txt` to a file `Ö.txt`, Blood does not.

## Out of scope

- Any change of C++ behaviour in a build without `USE_BLOOD`, including fixes of D9 to D17.
- Streams owned by Blood behind C handles, and engine calls other than decryption, `FixPath` and `ResolveCase`.
- The directory listing cache. The C++ VFS has none; the one of `CachedDirectoryImporter` is part of WS-03.
- `GemDataPath`, `BinaryPath` and the switch `CaseSensitive`, which depend on the build and the
  configuration (WS-16). Bundle paths of macOS and everything for Windows (WS-17).
- The list of file extensions that belong to a saved game (WS-14). `remove_files` takes a condition instead.
- `swab.h`: Blood reads both byte orders explicitly.
- Writing into the middle of a file, `FileStream::Modify`. Only `TlkOverride` uses it, so it goes to WS-04.
- The formats BIF, BIFC and SAV around the compressed members (WS-03).

## Decisions

Answers of the user:

- **Bridge:** only the stateless parts call Blood. C++ keeps its classes, file handles and
  positions. This deviates from `ws-02-streams-vfs.md`, which delegates the stream classes.
- **C++ defects:** fixed only in Blood, as in WS-01.
- **Directory cache:** left to WS-03. This corrects `ws-02-streams-vfs.md`.
- **Branch:** `blood/ws-02-streams-vfs`.

Planner defaults, not decided by the user:

- C++ behaviour other than D1 and D9 to D17 is reproduced. This includes: the first component of a
  path is not corrected if more components follow (`CASE/dir` stays), hidden files are not found under
  another case, the part of a path before a missing component is still corrected, `~x/y`
  becomes `$HOME/x/y`, and a line limit counts the bytes of the line end.
- A failed operation is a failure in Blood instead of -1 or `false`. Reads are complete or fail, and
  a failed read does not move the position.
- Paths are UTF-8 `str`. Names in a directory that are not UTF-8 are not listed. In the C++ engine, a path
  that is not UTF-8 is still cleaned up by `FixPath`, and found if its case is exact.
- Several names that differ only in case: the first in byte order is used. In C++ it is the
  first that the file system lists.
- Lines and names are bytes, because their encoding belongs to the game.
- A mapped file is the only kind of file reader. C++ uses it wherever `mmap` exists.
- A file reaches the cache complete or not at all, through a temporary file next to it.
