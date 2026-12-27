# blood-text-tables Specification

## Purpose

Read 2DA tables, IDS symbols and INI files in Blood and verify their contents against the C++ readers.

## Requirements

### Requirement: R38 2DA tables
The `gemrb.formats` package SHALL read 2DA files, plain and encrypted, and give their fields by position and by name, without regard to case.

#### Scenario: T117 Ported tests of 2DA files
- **GIVEN** the fixtures `sample.2da`, `sample_encrypted.2da` and `sample2.2da`
- **WHEN** the Blood ports of all 12 tests in `Test_2DAImporter.cpp` run on them
- **THEN** they pass with the expected values of the C++ tests

#### Scenario: T118 Unusual 2DA files
- **GIVEN** an empty file, one that ends after each of its first three lines, one without a signature, and one with comments, blank lines, tabs,
  a row without fields, a `*`, and more fields than columns
- **WHEN** a Blood test reads them
- **THEN** a missing signature is logged as a warning with the file name and the file is read, `*` and missing fields give the default,
  the last column has the rest of its line, and files that end early have no columns and rows (D27)

### Requirement: R39 IDS symbols
The package SHALL read IDS files, plain and encrypted, and translate between numbers and names.

#### Scenario: T119 Ported tests of IDS files
- **GIVEN** the fixtures `sample.ids` and `sample_encrypted.ids`
- **WHEN** the Blood ports of all 8 tests in `Test_IDSImporter.cpp` run on them
- **THEN** they pass with the expected values of the C++ tests, and an index behind the end traps

#### Scenario: T120 Unusual IDS files
- **GIVEN** files with and without the `IDS` line, with a count, comments, hexadecimal and negative numbers, numbers without a name, and names with spaces
- **WHEN** a Blood test reads them and adds a symbol
- **THEN** names are in lower case, except for the added one, entries without a name are left out, and an empty file has no highest value

### Requirement: R40 INI files
The package SHALL read INI files and give values as text, whole numbers, floats and truth values.

#### Scenario: T121 Ported tests of INI files
- **GIVEN** the fixture `sample.ini`
- **WHEN** the Blood ports of all 9 tests in `Test_INIImporter.cpp` run on it
- **THEN** they pass with the expected values of the C++ tests

#### Scenario: T122 Unusual INI files
- **GIVEN** a file with keys before the first section, comments, an empty section in the middle and one at the end, a section name without `]`,
  a key twice, a key without a value, and a line without `=`
- **WHEN** a Blood test reads it
- **THEN** the section in the middle is left out with a warning, the line without `=` is logged as an error with the file name, section and line,
  the last value of a key counts, and a key without a value gives the default

### Requirement: R41 Text tables equal the C++ code
For every valid input outside of the known differences, the package SHALL give the results of the C++ plugins.

#### Scenario: T123 Vectors of text tables come from the C++ code
- **GIVEN** a build without `USE_BLOOD`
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
