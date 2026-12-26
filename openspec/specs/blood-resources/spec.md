# blood-resources Specification

## Purpose

Defines the types of game resources, the sources they come from, the order in which these are searched, and the one service through which other packages load them.

## Requirements

### Requirement: R33 Resource types
The `gemrb.res` package SHALL have a type for each `SClass_ID` with an extension, with the same number and extension.

#### Scenario: T105 Numbers and extensions
- **GIVEN** `gemrb/includes/SClassID.h` and the table of `TypeExt` in `gemrb/core/ResourceManager.cpp`
- **WHEN** a Blood test reads both files and compares them with all types of Blood
- **THEN** every type of the table has the same number and extension, Blood has only `Lua` in addition (D24), `Bio` has the extension `bio` or `res`, and `Bs` and `Bcs` have the same number in KEY files

### Requirement: R34 Directories as sources
The package SHALL find resources in directories without regard to case, either on the disk at each lookup or in a list
made when the source was created.

#### Scenario: T106 Demo files
- **GIVEN** `demo/override` as a directory and as a cached directory
- **WHEN** a Blood test asks both for each resource that `demo/chitin.key` lists, with the letters of its name in the other case
- **THEN** both find the same ones, with the bytes of the file, and neither finds a name that is not there

#### Scenario: T107 Changes on the disk
- **GIVEN** both sources on a directory with `a.2da`, a directory `d.2da`, and `sub/b.wav`
- **WHEN** `c.2da` is added, `a.2da` is removed, and a Blood test asks for all of them, for `sub/b` and for `d`
- **THEN** the directory finds `c` and `sub/b` and not `a`; the cached one does not find `c` and `sub/b`, has `a` but gives no resource for it; and neither finds `d`
- **AND** both refuse a directory that is missing and a file

#### Scenario: T108 Names that differ only in case
- **GIVEN** a directory with `A.2da` and `a.2DA`
- **WHEN** a Blood test makes a cached source of it and asks for `a`
- **THEN** an error with the name is logged, and `A.2da` is found

### Requirement: R35 Search order
The manager SHALL search its sources in the order in which they were added.

#### Scenario: T109 An override hides an archive
- **GIVEN** a manager with a null source, an override directory, a cache directory and the fixture KEY, with a resource that is in the last three, one in the last two and one only in the KEY
- **WHEN** a Blood test loads each, in this order of sources and with the KEY first
- **THEN** each comes from the first source that has it, which the log names, and `has` is true for all

#### Scenario: T110 Replacing and merging sources
- **GIVEN** a manager with the sources `x`, `y` and `x`
- **WHEN** a Blood test replaces `x`, replaces `z`, and merges a language directory into the KEY source and into `z`
- **THEN** only the first `x` is replaced and keeps its place, replacing `z` gives false and changes nothing (D19), and only the KEY source uses the archives of the language

#### Scenario: T111 Several formats
- **GIVEN** a first source with `a.bmp`, a second one with `a.png` and `a.bmp`
- **WHEN** a Blood test asks for `a` with the formats PNG and BMP, without a preferred type and with BMP, and with a decoder that refuses the first resource it gets
- **THEN** the results are the PNG of the second source, the BMP of the first source, and with the decoder the next resource in this order: formats first, then sources

#### Scenario: T112 Missing resources
- **GIVEN** a manager with one directory
- **WHEN** a Blood test asks for an empty name, and for a missing name with and without `silent`
- **THEN** nothing is found, the missing name is logged once with each file name that was tried, and the empty name and `silent` log nothing

### Requirement: R36 One service for all data
Packages that load data SHALL need only the service `Resources`, and MUST NOT depend on where the data is.

#### Scenario: T113 Loading through the service
- **GIVEN** a function that needs only `Resources` and `std.Log`
- **WHEN** a Blood test provides a manager with the demo override and calls the function, and then provides a test layer without files
- **THEN** the first call reads `ar0100` as an area from the demo, and the second gives what the test layer returns

### Requirement: R37 Resources equal the C++ code
For every valid input outside of D18 to D25, the package SHALL give the results of the C++ plugins.

#### Scenario: T114 Vectors of resources come from the C++ code
- **GIVEN** a build without `USE_BLOOD`
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `resources.txt` and `known_differences_resources.txt` are identical to the committed files

#### Scenario: T115 Blood and C++ read the same archives
- **GIVEN** the vectors, for which C++ looked up and loaded resources of the fixture game, of `demo/chitin.key`, of `demo/override` through both kinds of directory, of random KEY and BIF files with duplicate names, unknown types and missing locators, and unpacked `baldur.sav`
- **WHEN** a Blood test makes the same inputs and lookups
- **THEN** whether a resource exists and loads, its source, size and hash, and the names, positions, sizes and hashes of the unpacked members are equal
- **AND** the rows of `known_differences_resources.txt` hold the C++ results of D18 to D20 and D22 to D24, which differ from those of Blood; D21 is undefined in C++, and D25 was only read, so they have no row

#### Scenario: T116 C++ reads what Blood writes
- **GIVEN** `archives/blood.sav`, which holds an empty file, a file of 100000 bytes and an area
- **WHEN** a Blood test packs the same files, and the vector program unpacks the archive with the C++ code
- **THEN** the packed bytes equal `blood.sav`, and the vectors have the names, sizes and hashes of the packed files
