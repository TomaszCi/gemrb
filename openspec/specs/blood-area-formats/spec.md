# blood-area-formats Specification

## Purpose

Read area and wall maps in Blood and preserve area data when saving a game.

## Requirements

### Requirement: R70 Areas
The `gemrb.formats` package SHALL read and write ARE V1.0 and V9.1, with the fields that each game adds.

#### Scenario: T189 Areas of all games are read
- **GIVEN** a generated ARE file for BG, PST, IWD and IWD2 with two entries of each kind: actors, one with its creature inside, regions, spawn points, entrances, containers with items, doors,
  ambients, variables, animations, tiles, map notes and traps with effects, and the songs, rest encounters and explored bitmap
- **WHEN** a Blood test reads them
- **THEN** all fields have the values that `make.py` lists, polygons and blocked cells included

#### Scenario: T190 Saved areas come back identical
- **GIVEN** the areas in `demo/`, those in `baldur.sav` of the fixture `0 - bg1`, and the generated ones, saved by C++ in `formats/expected/`
- **WHEN** a Blood test reads and writes them
- **THEN** the bytes of the files saved by C++ are identical, apart from D62
- **AND** the other files give equal values when they are written and read again, in the section order of C++

#### Scenario: T191 Door flags of IWD2
- **GIVEN** the vectors of the C++ function for each single flag and for random numbers, in both directions
- **WHEN** a Blood test converts the same flags
- **THEN** all results are equal

### Requirement: R71 Wall and tile maps
The package SHALL read WED files: overlays with their tile maps, doors, wall polygons and the groups of polygons.

#### Scenario: T192 Tile maps, doors and polygons equal C++
- **GIVEN** the two WED files in `demo/`, and a generated one with two overlays, animated and secondary tiles, a door with open and closed polygons, and polygons with a base line,
  with a hover line, with 2 corners and with height 0
- **WHEN** a Blood test reads them
- **THEN** all values are equal to the vectors, `door` finds a door without regard to case, and gives nothing for an unknown one

#### Scenario: T193 Refused areas and maps
- **GIVEN** ARE and WED files with a wrong signature, cut off at every length, and with an index of a vertex, item, polygon, tile or creature outside of the file
- **WHEN** a Blood test reads them
- **THEN** each read fails with `BadFormat` or gives the complete file, and none traps
