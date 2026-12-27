# blood-dialog-strings Specification

## Purpose

TBD - created by archiving change ws-04-text-tables. Update Purpose after archive.

## Requirements

### Requirement: R42 TLK files
The `gemrb.formats` package SHALL read the strings of a TLK file by their number, with the kind and the sound of each.

#### Scenario: T127 The TLK files of the repository
- **GIVEN** `demo/dialog.tlk` and `gemrb/tests/minimal/dialog.tlk`
- **WHEN** a Blood test reads them and all their strings
- **THEN** the language, the number of strings, and the kind, sound and text of each equal the vectors, and there is no string behind the last one (D28)

#### Scenario: T128 Damaged TLK files
- **GIVEN** an empty file, one with another signature, one cut off in its header, one with 450000 strings, one cut off in its table, and
  one with a string that is not inside the file, also for a string that has only a sound
- **WHEN** a Blood test reads them
- **THEN** the first four are refused, the strings that are not in the file do not exist (D28), and the one with only a sound does

### Requirement: R43 Custom strings
The package SHALL read and change the strings in the TOH and TOT files of a saved game, and give the bytes of both files.

#### Scenario: T129 Changes give the files of C++
- **GIVEN** the vectors, for which C++ made new custom strings and biographies, replaced them by strings that are longer, or shorter with a multiple of 512 bytes, and reopened the files
- **WHEN** a Blood test makes the same changes from no files
- **THEN** the numbers of the strings and the bytes of both files are equal after each step, and so are the texts, except for D30

#### Scenario: T130 Shorter, longer and full strings
- **GIVEN** custom strings with 0, 1, 511, 512, 513, 1024, 65535 and 65536 bytes
- **WHEN** a Blood test replaces each by each and reads both files again after each step
- **THEN** each has its new text, cut to 65535 bytes, the other strings do not change, and freed segments are used again (D29, D30)

#### Scenario: T131 Damaged custom strings
- **GIVEN** a TOH file with another signature, one with fewer entries than its header says, a TOT file whose size is not a multiple of 524, chains with a loop and out of the file, and a first free segment behind the file
- **WHEN** a Blood test reads them
- **THEN** the first is refused, the second has the entries that are there and their number in its header, the third is logged as an error and both files start empty, the strings of broken chains are empty (D31), and a new string gets a new segment

### Requirement: R44 Text for the player
`Strings` SHALL give the text of a number in the encoding of the game, from the TLK file or the custom strings, with its tags replaced by the service `Tokens`.

#### Scenario: T132 Tags and directives
- **GIVEN** a layer of `Tokens` with a few names
- **WHEN** a Blood test resolves texts with known, unknown, spaced, empty, too long and unclosed tags, `[sound]` directives with and without end, `%d`, `%s`, a `%` at the end and a zero in the middle
- **THEN** the results equal the vectors, and an unclosed tag and a zero end the text (D33)

#### Scenario: T133 Options of a text
- **GIVEN** a TLK file whose strings end with a line feed, with strings of each kind, in the encodings UTF-8, CP1252, GBK and SJIS,
  one with sounds whose unused or empty text is not inside the file, and one that also has strings with the numbers of the biographies
- **WHEN** a Blood test asks for the numbers 0, 1, one behind the end, the first and the last biography, a custom string and 0xFFFFFFFF, with each option
- **THEN** 0 is empty unless it is allowed, tags are replaced if the string or the caller asks for it, the number is put in front on demand,
  the line feed at the end is removed, and the text, its sound and whether that is played equal the vectors, except for D28 and D32
- **AND** a zero ends the text of a custom string, and nothing is stored behind it

#### Scenario: T134 Known differences of strings
- **GIVEN** the rows of `known_differences_tables.txt`
- **WHEN** a Blood test makes the same inputs
- **THEN** the rows hold the C++ results of D28, D29, D30, D32 and D40, and Blood gives those of the table in `proposal.md`
