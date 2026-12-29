# blood-workspace Specification

## Purpose

Defines the Blood workspace that all ported GemRB modules live in: its location, toolchain version and packages.

## Requirements

### Requirement: R1 Blood workspace
The repository SHALL contain a Blood workspace at its root, pinned to toolchain
0.0.23, with one `gemrb.<area>` package per workstream area.

#### Scenario: T1 Workspace checks pass
- **GIVEN** a clean checkout with blood 0.0.23
- **WHEN** `blood check`, `blood lint` and `blood test` run at the repository root
- **THEN** each exits with 0, lint reports 0 findings, and at least one test passes

#### Scenario: T2 Every area has a package
- **GIVEN** a clean checkout
- **WHEN** the package manifests under `blood/` are read
- **THEN** every area named in `migration/blood/ws-00-bootstrap.md` has a package that sets `caps`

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
