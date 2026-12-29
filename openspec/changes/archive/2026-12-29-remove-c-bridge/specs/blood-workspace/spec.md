## ADDED Requirements

### Requirement: R300 No bridge between C++ and Blood
The C++ engine and the Blood code MUST NOT be linked or call each other. The repository MUST NOT contain exported
Blood functions for the engine, a build of Blood code as a library, or a CMake option that needs the Blood toolchain.
Bindings from Blood to third-party C libraries are allowed.

#### Scenario: T700 A bridge is refused
- **GIVEN** the files of `gemrb/`, `cmake/` and `blood/` and the root `CMakeLists.txt`, without documentation
- **WHEN** `blood/check.sh` runs
- **THEN** it fails if one of them contains `USE_BLOOD`, `gemrb_blood`, `gemrb.cabi`, `@export` or `--emit staticlib`, and names the line

#### Scenario: T701 The C++ build does not need Blood
- **GIVEN** a build with `USE_TESTS=ON` and no other option
- **WHEN** `xvfb-run ctest` runs
- **THEN** the 7 C++ tests run and pass, and the build did not run `blood`

### Requirement: R301 C++ is the reference through files
The Blood code SHALL be compared with the C++ code through committed vectors that the C++ program `blood_vectors` writes.

#### Scenario: T59 Vectors come from the C++ code
- **GIVEN** a C++ build
- **WHEN** its program `blood_vectors` runs and the output is compared with `gemrb/tests/resources/foundations/`
- **THEN** all files are identical

#### Scenario: T93 Vectors of streams come from the C++ code
- **GIVEN** a C++ build
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `streams.txt` and `known_differences_streams.txt` are identical to the committed files
