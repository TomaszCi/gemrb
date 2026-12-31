# blood-world-comparison Specification

## Purpose

Show with vectors and traces of the C++ engine that the world of Blood gives the same results, except for the known differences.

## Requirements

### Requirement: R262 Vectors of the world
The committed vectors of the world SHALL come from the C++ code, and Blood SHALL be compared with all of them.

#### Scenario: T623 Vectors are current
- **GIVEN** a build of `blood_vectors` without `USE_BLOOD`
- **WHEN** `vectors_e2e.py` runs
- **THEN** `world.txt`, `world_ticks.txt` and `known_differences_world.txt` equal the committed files, and the files of the earlier workstreams did not change

#### Scenario: T624 Vectors do not depend on the clock
- **GIVEN** the same build
- **WHEN** it runs twice, the second time under load
- **THEN** both runs give the same files

#### Scenario: T625 Known differences
- **GIVEN** the list of differences from D830 on in `blood/AGENTS.md`
- **WHEN** a Blood test reads the sections of `known_differences_world.txt`
- **THEN** every difference of the list has a section with the result of C++, or is named in the test with the reason why it has none and the file of its own test, and a Blood test shows the other result
- **AND** no section is without a number of the list, or it is named in the test with the number that it belongs to

#### Scenario: T626 Every section is used
- **GIVEN** the sections of `world.txt`, `world_ticks.txt` and `known_differences_world.txt`
- **WHEN** the Blood tests run
- **THEN** each section is compared by at least one test, and a section without a test fails

### Requirement: R263 Tick of the world
`World.tick` SHALL advance game, areas and paths in the order of `Game::UpdateScripts` and `Map::UpdateScripts`.

#### Scenario: T627 Demo areas without orders
- **GIVEN** the demo game in both engines with the same seed, without scripts and effects, and a clock that advances 33 ms per frame
- **WHEN** both run 600 ticks in `ar0100` and 600 in `ar0110`
- **THEN** the lines of `world_ticks.txt` are equal: game time, random draws, and for each actor the id, place, stance, hash of the stats and queue of actions

#### Scenario: T628 Demo areas with orders
- **GIVEN** the same, with three members of the party
- **WHEN** both get the same orders at given ticks: walk through the crowd, open a door, attack until a rabbit dies, pick up an item, change the area, rest
- **THEN** the lines are equal in every tick, and the first one that differs is named with its tick
- **AND** where a corrected defect of C++ changes a tick, the test undoes the correction between two steps and names its number, and neither engine gets the defect back

#### Scenario: T629 Long run
- **GIVEN** the same game with random orders from a seed
- **WHEN** Blood runs 20000 ticks
- **THEN** no call traps, every id in the state is known or gives `.None`, and the memory in use at the end is not above that after the first 2000 ticks by more than a tenth
