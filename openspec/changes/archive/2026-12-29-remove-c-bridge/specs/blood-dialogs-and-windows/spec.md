## MODIFIED Requirements

### Requirement: R77 Formats equal the C++ code
The committed vectors and the files in `formats/expected/` SHALL come from the C++ code.

#### Scenario: T203 Vectors of the formats are current
- **GIVEN** a C++ build
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `formats.txt`, `known_differences_formats.txt` and the files in `formats/expected/` are identical to the committed ones

#### Scenario: T204 Known differences are confirmed
- **GIVEN** a fixture for each of D61 to D73, and for D60 where C++ has a defined result
- **WHEN** the vector program runs C++ on it, and a Blood test reads the same fixture
- **THEN** `known_differences_formats.txt` shows the C++ result of the table in the proposal, and Blood gives the other one
