# blood-archives Specification

## Purpose

Defines how ported GemRB code reads the KEY, BIF and SAV archives of the games, how it caches decompressed ones, and how it writes SAV archives.

## Requirements

### Requirement: R30 KEY files
The `gemrb.res` package SHALL read the list of resources and archives of a `chitin.key` file, and find the
archives with the rules of `KEYImporter`.

#### Scenario: T96 KEY files of the repository
- **GIVEN** `demo/chitin.key`, which lists resources without archives, and `gemrb/tests/minimal/chitin.key`, which lists nothing
- **WHEN** a Blood test opens both, counts their resources, and asks both for `AR0100` as an area
- **THEN** the demo has as many different entries as its header and names give, the other one 0
- **AND** the demo has the area under `AR0100` and `ar0100` but gives no resource, and the other one does not have it

#### Scenario: T97 Finding archives
- **GIVEN** the fixture game, whose KEY names archives as `data\Plain.bif`, `\data\Packed.bif` and `data:Blocks.bif`, with files whose case differs, `Packed` only as `.cbf`, and `Plain` in two of the archive directories with different content
- **WHEN** a Blood test loads a resource of each archive, and one of an archive that is in no directory
- **THEN** the first three have the content of the fixture, `Plain` is taken from the first directory, and the last gives no resource and logs an error, while `has` is true for it

#### Scenario: T98 Names and types of a KEY file
- **GIVEN** a KEY with two entries of the same name and type, an entry with an empty name, a type that `ResType` does not have, and a script `ai` of type `03EF`
- **WHEN** a Blood test asks for them in another case, with 9 letters whose first 8 match, and for `ai` as `Bcs` and `Bs`
- **THEN** the first of the two entries counts, the empty name is not found, the other type does not disturb, the name with 9 letters is found, and `ai` is found and loaded as both types (D20)

#### Scenario: T99 Archives of a language
- **GIVEN** an open KEY and a directory with another `Plain.bif`, one with `plain.bif`, an empty one and a missing one
- **WHEN** a Blood test merges the empty and the missing one, then the one in another case, then the first, and then one more with `Plain.bif`
- **THEN** the content of `Plain` stays after the first three (D22), and then comes from the first and from the last directory (D23), while other archives stay
- **AND** a directory given in another case works, and so does an archive that the KEY file names with a separator at its start

### Requirement: R31 BIF archives
The package SHALL read files and tile sets from archives with the signatures `BIFFV1  `, `BIF V1.0` and `BIFCV1.0`,
and MUST keep decompressed archives in the cache directory under their file name.

#### Scenario: T100 The three forms
- **GIVEN** the fixture archives, one of each form, the `BIFCV1.0` one with several blocks, each with files and a tile set
- **WHEN** a Blood test loads a file, the tile set, and a locator that is missing, from each, twice
- **THEN** the bytes equal those of the fixture, the resource is named `<name>.<extension>` in lower case, the missing locator gives none, and the cache holds the two compressed archives, with the bytes of their uncompressed form
- **AND** the second load reads the cache: after the original is removed it still succeeds

#### Scenario: T101 Damaged archives
- **GIVEN** a KEY and archives of each form, cut off after every possible number of bytes, with an unknown signature, without entries, with an entry that goes past the end, with the highest numbers in the header, with a total size that is not the one of the content, and with damaged zlib data
- **WHEN** a Blood test opens each and loads a resource
- **THEN** each gives a failure or no resource, none traps, none gives wrong bytes, and nothing stays in the cache directory (D18, D21)
- **AND** as in C++, an entry that goes past the end only affects its own resource, in all three forms, so such an archive is cached; the same goes for a `BIFCV1.0` archive whose total size ends exactly between two blocks

### Requirement: R32 SAV archives
The package SHALL unpack and write saved games with the format of `SAVImporter`.

#### Scenario: T102 Unpacking a saved game
- **GIVEN** `saves/0 - bg1/baldur.sav` with 161 members, of which 141 are areas, and a cache directory with an old `friend.sto`
- **WHEN** a Blood test unpacks it
- **THEN** the cache holds exactly the 20 other members with lower case names and their decompressed sizes, the old file is replaced, and the 141 areas are listed with lower case names without extension
- **AND** at the position of each area are its two sizes, followed by zlib data of the decompressed size

#### Scenario: T103 Writing a saved game
- **GIVEN** an empty file, a file of 100000 bytes, an area, and the compressed member of an area taken from another archive
- **WHEN** a Blood test packs them, unpacks the result, and lets the zlib of Python read the archive
- **THEN** both give the same names and bytes, the names keep their case in the archive, and an archive without members is the 8 bytes `SAV V1.0`

#### Scenario: T104 Damaged saved games
- **GIVEN** a small SAV archive cut off after every possible number of bytes, with another signature, without members, with a name of length 0, of the highest length and one that is not UTF-8 (D25), and with a name that contains directories
- **WHEN** a Blood test unpacks each
- **THEN** all but the last and those cut exactly between two members fail without a trap, and the last is written inside the cache directory only
