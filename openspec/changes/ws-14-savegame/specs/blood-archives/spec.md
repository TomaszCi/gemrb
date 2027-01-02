## MODIFIED Requirements

### Requirement: R32 SAV archives
The package SHALL read saved games into memory and write them, with the format of `SAVImporter`.

#### Scenario: T102 Unpacking a saved game
- **GIVEN** `saves/0 - bg1/baldur.sav` with 161 members, of which 141 are areas
- **WHEN** a Blood test reads the archive
- **THEN** it has the 161 members in the order of the file, with lower case names and their decompressed sizes
- **AND** each member gives the bytes that zlib gives for its part of the file, and no file is written

#### Scenario: T103 Writing a saved game
- **GIVEN** an empty file, a file of 100000 bytes, an area, and the compressed member of an area taken from another archive
- **WHEN** a Blood test packs them, reads the result, and lets the zlib of Python read the archive
- **THEN** both give the same names and bytes, the names keep their case in the archive, and an archive without members is the 8 bytes `SAV V1.0`

#### Scenario: T104 Damaged saved games
- **GIVEN** a small SAV archive cut off after every possible number of bytes, with another signature, without members, with a name of length 0, of the highest length and one that is not UTF-8 (D25), with a member whose bytes are no zlib data or have another size, and with a name that contains directories
- **WHEN** a Blood test reads each
- **THEN** all but the last and those cut exactly between two members fail without a trap, and the last has the part of its name behind the directories
