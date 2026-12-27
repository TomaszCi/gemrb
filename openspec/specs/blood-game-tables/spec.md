# blood-game-tables Specification

## Purpose

Load game tables once and use them to supply rules, engine messages and spawn definitions.

## Requirements

### Requirement: R45 Each table is read once
`Tables` SHALL load 2DA files through the service `Resources`, keep them, and lend them without a copy.

#### Scenario: T135 The cache of tables
- **GIVEN** a layer of `Resources` that counts how often a file is loaded
- **WHEN** a Blood test loads a table twice with another case of its name, and a missing one twice, silent and not
- **THEN** the table was loaded once, its fields are the same, and the missing one was looked for each time with the given `silent`
- **AND** a rule that is asked twice looks for its missing table once

#### Scenario: T136 Symbols and INI files as resources
- **GIVEN** `demo/override` as the source of `Resources`
- **WHEN** a Blood test loads `trigger` as symbols, `gemrb` as INI file and missing names
- **THEN** both have the content of the files, and the missing ones give nothing

### Requirement: R46 Rules from tables
`Tables` SHALL give the rules that `GameData` reads from 2DA files, with the same results for the tables of each game.

#### Scenario: T137 The rules of all games
- **GIVEN** the vectors, for which C++ read `shared` and the directory of each game under `gemrb/unhardcoded`, and a directory of fixtures with the tables that no game directory has
- **WHEN** a Blood test asks for each rule with parameters inside, at the edge and outside of its table
- **THEN** all results are equal
- **AND** names that start with `*` are empty, the divisors of class and kit are added, the limit of traps comes from its table, the lowest level does not trap, item sounds with fewer than four rows have none for `1A`,
  and rows of bonus spells for abilities that do not exist are logged once as warnings

#### Scenario: T138 Games without a table
- **GIVEN** a source of `Resources` without files
- **WHEN** a Blood test asks for each rule twice
- **THEN** both calls give the result that C++ gives for a missing table (D35)

#### Scenario: T139 Known differences of rules
- **GIVEN** the rows of `known_differences_tables.txt`
- **WHEN** a Blood test makes the same calls, and those of D37 that C++ does not define
- **THEN** the rows hold the C++ results of D34, D35 and D37 (the column), and Blood gives those of the table in `proposal.md`

### Requirement: R47 Messages of the engine
`Messages` SHALL give the string numbers of `strings.2da`, with the variants of PST for the character that speaks.

#### Scenario: T140 Messages of all games
- **GIVEN** the vectors, for which C++ read `strings.2da` of each game
- **WHEN** a Blood test asks for each message, without a speaker and with speakers whose `SPECIFIC` stat is 0 to 11
- **THEN** all numbers are equal, also for flags that are not digits, and an index behind the last message has none

### Requirement: R48 Spawn files
`SpawnFile` SHALL read the spawn INI file of an area into creatures, events and variables, without a running game.

#### Scenario: T141 A spawn file with all keys
- **GIVEN** a fixture that uses every key that `IniSpawn.cpp` reads
- **WHEN** a Blood test reads it with each level of detail
- **THEN** the death place of the party, the variables, whose names lose all white space, and each field of the entries, events and creatures equal the vectors

#### Scenario: T142 Random spawn files
- **GIVEN** the vectors, for which C++ read spawn files with random keys and values from lists of valid and malformed ones
- **WHEN** a Blood test makes the same files
- **THEN** all fields are equal, and creatures that are missing, disabled, without a file or above the level of detail are left out

#### Scenario: T143 Malformed values and no file
- **GIVEN** variables shorter than their context, `spec = [`, spawn points that are cut off or have no separator, names that are too long, and an area without a file
- **WHEN** a Blood test reads them
- **THEN** the rows hold the C++ results of D38 and D39, Blood gives those of the table in `proposal.md`, malformed points are logged as errors, and without a file only the area of the death place is set
