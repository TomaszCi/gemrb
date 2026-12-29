## MODIFIED Requirements

### Requirement: R37 Resources equal the C++ code
For every valid input outside of D18 to D25, the package SHALL give the results of the C++ plugins.

#### Scenario: T114 Vectors of resources come from the C++ code
- **GIVEN** a C++ build
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `resources.txt` and `known_differences_resources.txt` are identical to the committed files

#### Scenario: T115 Blood and C++ read the same archives
- **GIVEN** the vectors, for which C++ looked up and loaded resources of the fixture game, of `demo/chitin.key`, of `demo/override` through both kinds of directory, of random KEY and BIF files with duplicate names, unknown types and missing locators, and unpacked `baldur.sav`
- **WHEN** a Blood test makes the same inputs and lookups
- **THEN** whether a resource exists and loads, its source, size and hash, and the names, positions, sizes and hashes of the unpacked members are equal
- **AND** the rows of `known_differences_resources.txt` hold the C++ results of D18 to D20 and D22 to D24, which differ from those of Blood; D21 is undefined in C++, and D25 was only read, so they have no row

#### Scenario: T116 C++ reads what Blood writes
- **GIVEN** `archives/blood.sav`, which holds an empty file, a file of 100000 bytes and an area
- **WHEN** a Blood test packs the same files, and the vector program unpacks the archive with the C++ code
- **THEN** the packed bytes equal `blood.sav`, and the vectors have the names, sizes and hashes of the packed files
