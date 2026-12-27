# blood-dialogs-and-windows Specification

## Purpose

Read dialog commands and window controls in Blood and verify game format behavior against C++ reference files.

## Requirements

### Requirement: R75 Dialogs
The `gemrb.formats` package SHALL read DLG files with their states, transitions, triggers and actions, the latter two as separate commands.

#### Scenario: T199 Dialogs equal C++
- **GIVEN** `riddler.dlg`, and generated files with and without the flags field of BG2, with a state without trigger, a transition without text, journal, trigger or action, and one that ends the dialog
- **WHEN** a Blood test reads them
- **THEN** all values are equal to the vectors, and the order in which states are tried is that of their triggers

#### Scenario: T200 Commands are split as in C++
- **GIVEN** the vectors of `GetStrings` for texts without line ends, with a missing quote or bracket, a command over two lines, comments, `13.,` and `;` between commands, and for random texts of these parts
- **WHEN** a Blood test splits the same texts
- **THEN** all commands are equal, outside of D67

### Requirement: R76 Window layouts
The package SHALL read CHU files with their windows and all kinds of controls.

#### Scenario: T201 Windows and controls
- **GIVEN** all CHU files in `demo/` and `gemrb/`, and a generated one with two windows and one control of each of the 7 kinds and one of an unknown kind
- **WHEN** a Blood test reads them
- **THEN** the values of the generated file are those of `make.py`, and the numbers, frames and kinds of all windows and controls are equal to the vectors, outside of D69

#### Scenario: T202 Refused dialogs and windows
- **GIVEN** DLG and CHU files with a wrong signature, cut off at every length, and with indexes of states, texts and controls outside of their tables
- **WHEN** a Blood test reads them
- **THEN** each read fails with `BadFormat` or gives the complete file, and none traps

### Requirement: R77 Formats equal the C++ code
The committed vectors and the files in `formats/expected/` SHALL come from the C++ code.

#### Scenario: T203 Vectors of the formats are current
- **GIVEN** a build without `USE_BLOOD`
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `formats.txt`, `known_differences_formats.txt` and the files in `formats/expected/` are identical to the committed ones

#### Scenario: T204 Known differences are confirmed
- **GIVEN** a fixture for each of D61 to D73, and for D60 where C++ has a defined result
- **WHEN** the vector program runs C++ on it, and a Blood test reads the same fixture
- **THEN** `known_differences_formats.txt` shows the C++ result of the table in the proposal, and Blood gives the other one
