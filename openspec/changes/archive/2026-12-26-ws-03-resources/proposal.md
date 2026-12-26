# WS-03 resources and archives of the Blood migration

## Why

All importers from WS-04 on ask for a resource by name and type, and do not care whether it is a file in an
override directory or a member of an archive. They need the search order and the archive formats of the C++ code in Blood.

## What Changes

- Fill `gemrb.res`: resource types with their numbers on the disk, sources (directory, cached directory,
  KEY with its BIF archives, null) and a manager that searches them in order.
- One service, `Resources`, through which all later packages load data.
- Read BIF archives in their three forms: `BIFFV1`, `BIF V1.0` (`.cbf`) and `BIFCV1.0`.
- Read and write SAV archives.
- Fixtures for these formats, written with Python and zlib instead of Blood.
- Test vectors of the KEY, BIF, SAV and directory code, printed by the C++ code.
- Document the known differences D18 to D25, and what replaces the plugin classes, in `blood/AGENTS.md`.

## Known differences from C++

Blood has the correct behaviour. The C++ code keeps the defect. All were found by reading the C++ code.
The vectors confirm them by a run (T115), except D21, which has no defined result, and D25.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D18 | a failed decompression of a `BIFCV1.0` archive leaves a partial file in the cache, which is used later | nothing is written |
| D19 | `AddSource` with `RM_REPLACE_SAME_SOURCE` reports success if there is no source to replace | it reports that nothing was replaced |
| D20 | `Exists` does not find a `.bs` script in a KEY file, although `GetResourceStream` loads it, under the name `<name>.bcs` | both find it, and its name is `<name>.bs` |
| D21 | a KEY, BIF or SAV file that is cut off is read on with undefined numbers | it is refused |
| D22 | `AddPathToSource` with a directory without BIF files replaces the first archive in `data/` by the directory, and crashes when one of its resources is loaded | nothing changes |
| D23 | after `AddPathToSource` replaced an archive, a second call cannot replace it again | it can |
| D24 | `IE_LUA_CLASS_ID` has no extension, so directories are searched for a file without one | the extension is `lua` |
| D25 | a member of a SAV archive whose name is not UTF-8 is unpacked (read, not run) | the archive is refused |

## Out of scope

- Any change of the C++ engine, and exports for the C++ engine (decision below).
- `SaveGameAREExtractor`, the choice of files for a saved game, and the progress bar while loading (WS-14).
  Unpacking gives the position of each area in the archive, which the extractor needs.
- The list of directories of a game, `Interface.cpp`, which depends on the configuration (WS-16).
- Decoding of resources (WS-04 and later). `find_map` takes the decoder as a closure.
- Audio and video drivers, script engines and opcode plugins: each becomes a layer in its workstream.
- Writing KEY and BIF files. The C++ code does not do it either.

## Decisions

Answers of the user:

- **C++ build:** one build without `USE_BLOOD`, kept in `build/blood-check/cpp`, and one run of all C++ tests.
  The other two builds of `check.sh full` are not made, because no engine code and no export changes.
- **Bridge:** none. This deviates from rule 4 of `migration/blood/README.md`.
- **Services:** only `Resources`. The sources are values in a `Vec`; BIF, SAV and zlib are functions, because
  each has one implementation. This deviates from `ws-03-resources.md`.
- **A/B tests:** added after the first approval, as in WS-01 and WS-02. Only `blood_vectors` is compiled for them, on the kept build.
- **SAV names that are not UTF-8:** refused (D25), found by the first review.
- **C++ defects:** fixed only in Blood, as in WS-01 and WS-02.

Planner defaults, not decided by the user:

- Other C++ behaviour is reproduced. This includes: a KEY source reports a resource whose BIF file is missing;
  of two entries with the same name and type the first counts; names in a KEY source are cut to 8 bytes, and names
  in directories are not and may contain directories; a decompressed archive in the cache is used
  without looking at the original; a language directory replaces archives only if the case of the name is equal.
- A name that differs only in case from another in a cached directory is logged, and the first in byte order is used.
- The compressed bytes of a SAV file differ from those of zlib, as they do between versions of zlib. The content is equal.
- An empty directory is accepted as a source. C++ refuses it, except for the cache, with a warning. The only effect is that files
  added to it later are found. If WS-16 needs the warning, it can list the directory first.
- An unpacked SAV file that is damaged in the middle leaves the members before the damage in the cache, as in C++.
