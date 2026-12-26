# blood-testkit Specification

## Purpose

TBD - created by archiving change blood-ws-00-bootstrap. Update Purpose after archive.

## Requirements

### Requirement: R4 Shared test helpers
The `gemrb.testkit` package SHALL provide fixture paths and stable hashes for bytes,
pixels and PCM samples, and MUST report the demo game as unavailable until it is
implemented.

#### Scenario: T6 Fixture path reads a shared fixture
- **GIVEN** the workspace root as the working directory
- **WHEN** a Blood test reads `fixture_path("INIImporter/sample.ini")`
- **THEN** the content is the content of `gemrb/tests/resources/INIImporter/sample.ini`

#### Scenario: T7 Hashes are stable
- **GIVEN** the published FNV-1a 64-bit test vectors
- **WHEN** the byte hash runs on them
- **THEN** it returns the published values
- **AND** the pixel hash differs for equal bytes with different dimensions
- **AND** the PCM hash equals the byte hash of the little-endian samples

#### Scenario: T8 Demo game placeholder fails loudly
- **GIVEN** a Blood test
- **WHEN** it calls `with_demo_game`
- **THEN** the call fails with `DemoGameUnavailable` and does not run the body
