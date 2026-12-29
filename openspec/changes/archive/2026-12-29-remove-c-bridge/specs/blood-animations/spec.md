## MODIFIED Requirements

### Requirement: R64 Images equal the C++ code
For every valid input outside of D42 to D59, the package SHALL give the results of the C++ importers.

#### Scenario: T175 Vectors of images come from the C++ code
- **GIVEN** a C++ build
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `images.txt`, `animations.txt` and `known_differences_images.txt` are identical to the committed files

#### Scenario: T176 Known differences are confirmed
- **GIVEN** `known_differences_images.txt`, which holds the C++ results for the fixtures of D43, D44, D48, the crash of D49 and the jump of D54
- **WHEN** a Blood test reads the same fixtures
- **THEN** each result of Blood differs from the one of C++ and is the one that `make.py` or the scenario above expects
- **AND** D42, D45 to D47 and D50 to D53 and D55 have no row, because C++ has no defined result, and neither have D56 to D59, because Blood refuses these files on purpose
