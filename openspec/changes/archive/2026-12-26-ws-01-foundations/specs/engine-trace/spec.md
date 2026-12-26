## ADDED Requirements

### Requirement: R21 The engine always exits
The logger of the C++ engine MUST stop in every build when it is destroyed, whatever its thread does at
that moment.

#### Scenario: T67 The logger stops every time
- **GIVEN** a program that uses the C++ `Logger` of `gemrb_core`
- **WHEN** it creates a logger, logs one message and destroys the logger 50000 times
- **THEN** it ends within 60 seconds with 0
