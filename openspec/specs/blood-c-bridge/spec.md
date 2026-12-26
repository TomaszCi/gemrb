# blood-c-bridge Specification

## Purpose

Defines how the C++ engine links and calls code written in Blood while the migration is in progress.

## Requirements

### Requirement: R2 C ABI bridge
With `USE_BLOOD=ON`, the build SHALL generate `gemrb_blood.h` and a static library
from `gemrb.cabi`, and link the library into `gemrb_core`.

#### Scenario: T3 C++ calls an exported Blood function
- **GIVEN** a build with `USE_BLOOD=ON` and `USE_TESTS=ON`
- **WHEN** a C++ program linked only to `gemrb_core` includes `gemrb_blood.h` and calls `gemrb_blood_abi_version()`
- **THEN** the call returns 1 and `blood_last_trap_code()` returns 0

#### Scenario: T4 Existing tests pass with the bridge
- **GIVEN** a build with `USE_BLOOD=ON` and `USE_TESTS=ON`
- **WHEN** `xvfb-run ctest` runs
- **THEN** all tests pass

### Requirement: R3 Bridge is off by default
With `USE_BLOOD` not set, the build MUST NOT run or need the Blood toolchain.

#### Scenario: T5 Default build is unchanged
- **GIVEN** a build with `USE_TESTS=ON` and no other option
- **WHEN** `xvfb-run ctest` runs
- **THEN** the same 7 tests as before the change run and pass, and `gemrb_core` contains no `gemrb_blood_` or trace symbol
