## MODIFIED Requirements

### Requirement: R138 Test vectors of the host
The committed vectors SHALL come from the C++ code.

#### Scenario: T427 Vectors and differences are current
- **GIVEN** a build of `blood_vectors`
- **WHEN** `vectors_e2e.py` runs
- **THEN** the files `host.txt` and `known_differences_host.txt` equal the committed ones, and the second one shows D130 to D135, D138 and D139, and `host.txt` shows D136

#### Scenario: T428 A game in a window
- **GIVEN** a small program of the tests that opens a window under xvfb, draws a sprite and fog, and ends when a hot key is pressed
- **WHEN** it runs, and the key is sent
- **THEN** the shown pixels are those of the surface, and it ends without an error
