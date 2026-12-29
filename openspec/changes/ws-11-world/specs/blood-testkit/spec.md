## REMOVED Requirements

### Requirement: R4 Shared test helpers
**Reason**: `with_demo_game` is no longer a placeholder that has to fail. It moves to `gemrb.testkit.world`, so the scenario T8 of the placeholder ends.
**Migration**: R264 keeps the other helpers with the scenarios T6 and T7, and R261 describes the demo game. No package used the placeholder except its own test.

## ADDED Requirements

### Requirement: R264 Shared helpers without the demo game
The `gemrb.testkit` package SHALL provide fixture paths and stable hashes for bytes,
pixels and PCM samples, and MUST NOT depend on the packages that it tests.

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

#### Scenario: T8 The placeholder of the demo game is gone
- **GIVEN** the package `gemrb.testkit`
- **WHEN** its names are listed
- **THEN** `with_demo_game` and `DemoGameUnavailable` are not among them, and no package of the workspace uses them

### Requirement: R261 Demo game in tests
The package `gemrb.testkit.world` SHALL start the demo game for a test, without window, sound and scripts of the GUI.

#### Scenario: T621 Starting the demo game
- **GIVEN** the workspace root as the working directory, without a display and a sound device
- **WHEN** a test calls `with_demo_game` with a body
- **THEN** the body gets a `World` made from `demo/` and `gem-demo.gam`, whose first area is `ar0100` with its 3 actors, and can load `ar0110`
- **AND** a second call in the same test starts with a new game, whose first ids are the same

#### Scenario: T622 A game that is not there
- **GIVEN** a directory without the demo game
- **WHEN** the same function starts it
- **THEN** it fails with an error that names the missing file, and does not run the body
