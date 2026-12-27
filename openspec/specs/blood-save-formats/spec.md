# blood-save-formats Specification

## Purpose

Read and write saved games, world maps and stores in Blood while preserving the layouts used by GemRB.

## Requirements

### Requirement: R72 Saved games
The `gemrb.formats` package SHALL read and write GAM files of BG1, BG2, ToB, IWD, IWD2 and PST.

#### Scenario: T194 Saved games of all versions are read
- **GIVEN** a generated GAM file of each of the 6 versions with two party members and one other character with their creatures, variables, journal entries, familiars, saved locations,
  and for PST the maze, kill variables and bestiary, and one with the fields of the Enhanced Editions
- **WHEN** a Blood test reads them
- **THEN** all fields have the values that `make.py` lists, and a character without a creature inside keeps the name of its file

#### Scenario: T195 Saved games come back identical
- **GIVEN** `baldur.gam` of the fixture `0 - bg1`, the game in `demo/`, and the generated files, saved by C++ in `formats/expected/`
- **WHEN** a Blood test reads and writes them
- **THEN** the bytes of the files saved by C++ are identical
- **AND** the other files give equal values when they are written and read again

### Requirement: R73 World maps
The package SHALL read and write WMP files with several maps, their areas and links.

#### Scenario: T196 World maps
- **GIVEN** the WMP files of `demo/` and of `0 - bg1`, a generated one with two maps, and their C++ versions in `formats/expected/`
- **WHEN** a Blood test reads and writes them
- **THEN** the values of the generated file are those of `make.py`, and the files saved by C++ come back identical

### Requirement: R74 Stores
The package SHALL read and write STO V0.0, V1.0, V1.1 and V9.0.

#### Scenario: T197 Stores
- **GIVEN** the stores in `baldur.sav`, a generated file of each version with items, drinks, cures and categories, and their C++ versions in `formats/expected/`
- **WHEN** a Blood test reads and writes them
- **THEN** the values are those of `make.py`, the files saved by C++ come back identical, and `normalize` gives the supply, trigger and stock of the vectors

#### Scenario: T198 Refused saves
- **GIVEN** GAM, WMP and STO files with a wrong signature, GAM of version V0.0, and all three cut off at every length and with counts and offsets outside of the file
- **WHEN** a Blood test reads them
- **THEN** each read fails with `BadFormat` or gives the complete file, and none traps
