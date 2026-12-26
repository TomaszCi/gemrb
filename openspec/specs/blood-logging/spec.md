# blood-logging Specification

## Purpose

Defines how Blood code writes log messages in the format of the C++ engine.

## Requirements

### Requirement: R19 Log messages
The `gemrb.log` package SHALL write messages through `std.Log`, one line each, in the format of
the uncoloured C++ log, and SHALL keep the messages of the chosen level and all more severe ones.

#### Scenario: T51 Line format
- **GIVEN** captured standard output and the level `DEBUG`
- **WHEN** a Blood test logs the text "hi {} 你" of the owner "Core" as fatal, error, warning, message, combat and debug
- **THEN** the output is the six lines `[Core/FATAL]: hi {} 你`, `[Core/ERROR]: hi {} 你`, `[Core/WARN]: hi {} 你`, `[Core]: hi {} 你`, `[Core/COMBAT]: hi {} 你`, `[Core/DEBUG]: hi {} 你`, in this order

#### Scenario: T52 Level filter, unlike in C++ (D2)
- **GIVEN** captured standard output
- **WHEN** a Blood test logs one message of every level at each of the levels `FATAL`, `ERROR`, `MESSAGE` and `DEBUG`
- **THEN** the written labels are FATAL; FATAL, ERROR; FATAL, ERROR, WARN and the message without label; and all six
- **AND** the C++ vectors record ERROR, WARN, the message without label, COMBAT and DEBUG, without FATAL, for the level `ERROR`

#### Scenario: T53 No logger
- **GIVEN** a Blood test that provides `std.Log.Null`
- **WHEN** it logs a message
- **THEN** nothing is written and nothing fails
