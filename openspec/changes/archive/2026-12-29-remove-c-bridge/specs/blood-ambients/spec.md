## MODIFIED Requirements

### Requirement: R114 Test vectors of audio
The committed vectors SHALL come from the C++ code.

#### Scenario: T331 Vectors and differences are current
- **GIVEN** a build of `blood_vectors`
- **WHEN** `vectors_e2e.py` runs
- **THEN** the files `audio.txt` and `known_differences_audio.txt` equal the committed ones, and the second one shows D100 to D103 and D110 to D114 (D111 on the null device of OpenAL)
