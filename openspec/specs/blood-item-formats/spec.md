# blood-item-formats Specification

## Purpose

Read effects, items, spells and projectiles in Blood and write effects for saved games.

## Requirements

### Requirement: R66 Effects
The `gemrb.formats` package SHALL read and write effects of version 1 and 2 without losing a field.

#### Scenario: T179 Effects are read and written
- **GIVEN** the 3 EFF files of the repository, and generated effects of both versions, with and without a variable name, whose fields all differ
- **WHEN** a Blood test reads and writes them
- **THEN** all fields have the values that `make.py` lists, and the bytes are identical, apart from reserved bytes, which are zeros

#### Scenario: T180 Normalized effects equal C++
- **GIVEN** the vectors of effects with each save flag, with dice, with the opcodes 396, 398, 458, 459 and 511, for a game with and without the Enhanced Edition effects
- **WHEN** a Blood test calls `normalize`
- **THEN** all fields are equal to C++

### Requirement: R67 Items, spells and projectiles
The package SHALL read ITM V1, V1.1 and V2.0, SPL V1 and V2.0, and PRO V1.0 with all abilities and effects.

#### Scenario: T181 Items and spells
- **GIVEN** the items in `demo/`, all SPL files in `gemrb/`, and a generated file of each version with two abilities, each with effects of its own
- **WHEN** a Blood test reads them, and normalizes them with each game flag on and off
- **THEN** the values of the generated files are those of `make.py`, and the normalized values of all files are equal to the vectors

#### Scenario: T182 Projectiles
- **GIVEN** all PRO files in `gemrb/`, and generated ones of kind 1, 2 and 3, with a cone of 400 degrees and a tile size of 0
- **WHEN** a Blood test reads and normalizes them
- **THEN** the values are equal to the vectors, and only kind 3 has an area

#### Scenario: T183 Refused files
- **GIVEN** for each of the 4 formats a file with a wrong signature, the generated file cut off at every length, and one with an ability or effect index outside of the file
- **WHEN** a Blood test reads them
- **THEN** each read fails with `BadFormat` or gives the complete file, if only unread bytes at the end are missing, and none traps
