# engine-trace Specification

## Purpose

Defines the trace, input recording and replay of the C++ engine, the oracle that the Blood engine is compared with.

## Requirements

### Requirement: R5 Trace per AI tick
An engine built with `GEMRB_TRACE=ON` SHALL write to the file named by
`GEMRB_TRACE_FILE` one block per AI tick: game time, random draws, changed globals,
and for each actor its position, stats hash, effects hash and action queue.

#### Scenario: T9 Demo session gives a trace
- **GIVEN** a build with `GEMRB_TRACE=ON` and an input file that quits the demo game after a fixed frame
- **WHEN** the engine runs that session under `xvfb-run`
- **THEN** it exits with 0, tick numbers start at 1 without gaps, and the trace holds random draws, globals and moving actors

### Requirement: R6 Reproducible replay
The engine SHALL replay the seed and the events of the file named by
`GEMRB_REPLAY_FILE`, ignore live input, and advance time by a fixed step per frame.

#### Scenario: T10 Same input gives the same trace
- **GIVEN** one input file
- **WHEN** the engine replays it twice
- **THEN** both traces are identical byte for byte

#### Scenario: T11 Another seed gives another trace
- **GIVEN** two input files that differ only in the seed
- **WHEN** the engine replays both
- **THEN** the traces differ

#### Scenario: T12 Replayed clicks reach the game
- **GIVEN** an input file that clicks on the ground near the player character
- **WHEN** the engine replays it
- **THEN** the player character moves, and it does not move without the clicks

#### Scenario: T13 Invalid input file is refused
- **GIVEN** an input file with a malformed line, or a path that does not exist
- **WHEN** the engine starts with it
- **THEN** it exits with a non-zero code, and for a malformed line the log names the line number

### Requirement: R7 Input recording
The engine SHALL write the seed and all mouse, keyboard and text events to the file
named by `GEMRB_RECORD_FILE`, in the format that replay reads.

#### Scenario: T14 A recording replays to the same trace
- **GIVEN** a session that is traced and recorded
- **WHEN** the engine replays the recording
- **THEN** the trace of the replay is identical to the trace of the session

#### Scenario: T15 Closing the window is recorded
- **GIVEN** a recorded session of the demo game that ends because the window is closed
- **WHEN** the engine replays the recording
- **THEN** the trace of the replay is identical to the trace of the session, including its last tick

### Requirement: R21 The engine always exits
The logger of the C++ engine MUST stop in every build when it is destroyed, whatever its thread does at
that moment.

#### Scenario: T67 The logger stops every time
- **GIVEN** a program that uses the C++ `Logger` of `gemrb_core`
- **WHEN** it creates a logger, logs one message and destroys the logger 50000 times
- **THEN** it ends within 60 seconds with 0
