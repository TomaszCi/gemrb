## MODIFIED Requirements

### Requirement: R41 Text tables equal the C++ code
For every valid input outside of the known differences, the package SHALL give the results of the C++ plugins.

#### Scenario: T123 Vectors of text tables come from the C++ code
- **GIVEN** a C++ build
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `tables.txt` and `known_differences_tables.txt` are identical to the committed files

#### Scenario: T124 The tables of all games
- **GIVEN** each `.2da`, `.ids` and `.ini` file under `gemrb/unhardcoded` and `demo`
- **WHEN** a Blood test reads them
- **THEN** none fails, there are as many as on the disk, and the numbers of rows and columns, the names, the default, and all fields as text and as signed and
  unsigned numbers equal the vectors, as do all symbols and all sections, keys and values

#### Scenario: T125 Random text tables
- **GIVEN** the vectors, for which C++ read random 2DA, IDS and INI files of short pieces such as names, numbers, spaces, tabs, comments, brackets and line ends
- **WHEN** a Blood test makes the same files and lookups
- **THEN** all results are equal, including the searches by name, prefix and number
- **AND** the numbers read from a list of texts with signs, white space, octal, hexadecimal, too large and malformed numbers are equal, and so are IDS files with more text behind their header

#### Scenario: T126 Known differences of text tables
- **GIVEN** the rows of `known_differences_tables.txt`
- **WHEN** a Blood test makes the same inputs
- **THEN** the rows hold the C++ results of D26, D27 and D36, and Blood gives those of the table in `proposal.md`, also for D41, which has no row
