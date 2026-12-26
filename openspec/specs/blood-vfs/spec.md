# blood-vfs Specification

## Purpose

Defines how ported GemRB code handles paths, finds files without regard to case, manages directories, and caches decompressed archive members.

## Requirements

### Requirement: R25 Paths
The `gemrb.streams` package SHALL join, clean up and split paths with the results of `VFS.cpp`.

#### Scenario: T80 Ported VFS tests pass
- **GIVEN** the 19 tests of `Test_VFS.cpp`, ported under their GoogleTest names
- **WHEN** `blood test` runs
- **THEN** all pass with the expected values of the C++ file for Linux

#### Scenario: T81 Cleaning up paths
- **GIVEN** the paths `a//b`, `a///b//c`, `/a/`, `a//b/`, `a//b//c/`, `/`, `//` and an empty path
- **WHEN** a Blood test cleans them up
- **THEN** the results are `a/b`, `a/b/c`, `/a`, `a/b`, `a/b/c`, `/`, `/` and an empty path (D9, D10)
- **AND** the file names of `a/b.c`, `a:b`, `a/` and `a` are `b.c`, `b`, an empty name and `a`

#### Scenario: T82 Home directory
- **GIVEN** `HOME=/h`, with and without `XDG_DATA_HOME=/x`, and no `HOME`
- **WHEN** a Blood test resolves `~`, `~/x` and `~x/y`, and asks for the user profile path
- **THEN** the results are `/h`, `/h/x` and `/h/x/y`, the profile is `/x` or `/h/.local/share`, and without `HOME` the paths stay and the profile is empty

#### Scenario: T83 Paths equal the C++ code
- **GIVEN** the vectors `streams.txt` with random paths, extensions and suffixes that hit no defect
- **WHEN** a Blood test cleans up, joins, splits and filters the same inputs
- **THEN** all results are equal

### Requirement: R26 Names without regard to case
The package SHALL find files and directories whose names differ only in case from the path, and
SHALL prefer an exact match.

#### Scenario: T84 Case of each component
- **GIVEN** a memory file system with `case/Dir/File.txt`, `case/.hidden`, `case/Ö.txt`, `both/A` and `both/a`
- **WHEN** a Blood test resolves `case/dir/file.TXT`, `case/dir/none/x`, `case/dir/`, `CASE`, `CASE/dir`, `case/.HIDDEN`, `case/ö.TXT`, `case/ä.txt`, `both/a` and an empty path
- **THEN** the results are `case/Dir/File.txt`, `case/Dir/none/x`, `case/Dir/`, `case`, `CASE/dir`, `case/.HIDDEN`, `case/Ö.txt`, `case/ä.txt`, `both/a` and an empty path
- **AND** with `x/Dir` and `x/dir/File`, the path `x/dir/file` gives `x/dir/File`, and with `A` and `a`, the path `a` stays

#### Scenario: T85 Names whose case changes their length
- **GIVEN** a directory with a file `ẞ.txt` (3 bytes for the letter)
- **WHEN** a Blood test resolves `ß.txt` (2 bytes) in it
- **THEN** the result is the path of `ẞ.txt`, and the file exists

### Requirement: R27 Directories and files
The package SHALL list, create and remove directories and files through `std.sys.Fs`.

#### Scenario: T86 Listing
- **GIVEN** a real directory with a file, a directory, a hidden file, a link to the directory and a link to nothing
- **WHEN** a Blood test lists it without and with hidden files, and lists a directory that does not exist
- **THEN** the hidden file is only in the second list, the link to the directory counts as a directory, the link to nothing does not, and the missing directory gives an empty list

#### Scenario: T87 Creating and removing
- **GIVEN** a real empty directory
- **WHEN** a Blood test creates `a/ b /c ` twice, creates a directory where a file is and below that file, removes a directory that is not empty, one that is empty and one that is missing, and removes a directory as a file
- **THEN** both creations succeed with the exact names and the mode `0700`, the ones at the file fail (D17), only the directory that is not empty is refused, and the directory survives its removal as a file
- **AND** removing a file as a directory fails, and the file survives

#### Scenario: T88 Removing the files of a directory
- **GIVEN** a directory with `a.tmp`, `b.sav`, `.hidden` and `sub/c.tmp`
- **WHEN** a Blood test removes its files with the condition that the extension is `TMP`, then all, and calls it for an empty path
- **THEN** first only `a.tmp` is gone, then also `b.sav`, `.hidden` and `sub/c.tmp` stay, and the empty path removes nothing

### Requirement: R28 File cache
The package SHALL store decompressed members in the cache directory under the file name of the
member, so that C++ and Blood runs share the cache.

#### Scenario: T89 A member is decompressed once
- **GIVEN** a reader with 5 other bytes, a zlib member written by zlib and 3 more bytes, positioned at the member, and an empty cache directory
- **WHEN** a Blood test caches it as `data/Area.bif`, then again from the start of the member after the cached file was changed, then again with overwrite
- **THEN** each time the reader stands before the 3 bytes; the file `Area.bif` in the cache directory has the original content, then the changed content is returned, then the original content again
- **AND** a member of an encrypted reader is decompressed too, and a wrong compressed size does not matter for a member that is not cached

#### Scenario: T90 Damaged members leave no file
- **GIVEN** a member that is cut off, one with a wrong checksum, and one that is no zlib data
- **WHEN** a Blood test caches each, and once more over an existing file with overwrite
- **THEN** each call fails, the cache directory holds no new file, and the existing file keeps its content (D14)
- **AND** a cached member whose compressed size goes past the end of the reader is refused

#### Scenario: T91 The cache cannot be written
- **GIVEN** a cache directory that does not exist
- **WHEN** a Blood test caches a valid member
- **THEN** the call fails with an input/output error
