## MODIFIED Requirements

### Requirement: R227 Reference vectors
The checked-in movie vectors SHALL reproduce the outputs of the unchanged C++ decoders on shared safe fixtures.

#### Scenario: T548 Fresh vectors
- **GIVEN** the generated clips and a C++ build
- **WHEN** `vectors_e2e.py` runs `blood_vectors` twice in separate runs
- **THEN** both runs match the committed files byte for byte, including ordered native hashes and PCM, with every defined exception recorded separately and no change to unrelated vectors
