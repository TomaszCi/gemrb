# blood-creature-format Specification

## Purpose

Read and write creatures and exported characters in Blood across supported game versions.

## Requirements

### Requirement: R68 Creatures
The `gemrb.formats` package SHALL read and write creatures of BG1, BG2, PST, IWD and IWD2 as the values in the file.

#### Scenario: T184 Creatures of all versions are read
- **GIVEN** a generated CRE file of each of the 5 versions, whose fields all differ, with items, known and memorized spells on two pages, and effects
- **WHEN** a Blood test reads them
- **THEN** all fields have the values that `make.py` lists, and `attacks()` and `kit()` give the values of C++

#### Scenario: T185 Files of the C++ writer come back identical
- **GIVEN** the creatures in `demo/` and the generated ones, saved by C++ in `formats/expected/`
- **WHEN** a Blood test reads and writes them
- **THEN** the bytes are identical
- **AND** the values are those of the fixture, except for the fields that the test lists as changed by the rules of WS-11

#### Scenario: T186 Files with another section order
- **GIVEN** a BG2 creature whose sections are in reverse order, with gaps between them
- **WHEN** a Blood test reads it, writes it and reads the result
- **THEN** both values are equal, and the sections of the result are in the order of the C++ writer

### Requirement: R69 Exported characters
The package SHALL read and write CHR files, with their quick slots and the creature inside.

#### Scenario: T187 Characters
- **GIVEN** a generated CHR file for each of the 5 versions, and their C++ versions in `formats/expected/`
- **WHEN** a Blood test reads and writes them
- **THEN** all fields have the values of `make.py`, the files of C++ come back identical, and innate and song slots of IWD2 are kept

#### Scenario: T188 Refused creatures
- **GIVEN** creatures with a wrong signature, of version V0.0, cut off at every length, with an item, spell or effect index outside of its table, a CHR whose creature is outside of the file,
  and a count of 4294967295
- **WHEN** a Blood test reads them
- **THEN** each read fails with `BadFormat` or gives the complete file, and none traps
