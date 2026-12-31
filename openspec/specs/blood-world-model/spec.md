# blood-world-model Specification

## Purpose

Own all objects of a game in one world with ids, events and services that later workstreams fill in.

## Requirements

### Requirement: R228 Ids and ownership
`gemrb.world.World` SHALL own the game, the loaded areas and all actors, and address everything else by id. An id SHALL never be given twice.

#### Scenario: T560 Ids of new objects
- **GIVEN** a new world
- **WHEN** a Blood test creates the game, an area, a door, a container, a region and two actors
- **THEN** their global ids are 10001 to 10007 in the order of creation, as in C++, where every scriptable takes the next number
- **AND** each `ScriptableRef` gives back the object it was made from

#### Scenario: T561 Objects that are gone
- **GIVEN** an actor that is the leader, target and last attacker of others, and stands in an area
- **WHEN** a Blood test removes the actor, or the whole area
- **THEN** every lookup with its id gives `.None`, the areas no longer list it, and a tick of the others does not trap
- **AND** an actor created afterwards has a new id, and does not become the target of anyone

#### Scenario: T562 Actors without an area
- **GIVEN** a party member and a creature in one area
- **WHEN** the area is removed
- **THEN** the party member still exists with its values and without an area, and the creature does not exist

### Requirement: R229 Events
The world SHALL report messages, sounds, songs, windows and changes for the GUI as a list of events in the order in which C++ makes the calls.

#### Scenario: T563 Events of a tick
- **GIVEN** a world with an empty list
- **WHEN** a Blood test opens a locked door, unlocks it with its key and opens it again
- **THEN** the list has the message about the lock and the sound of a door that does not open, with its place, then for the key the sounds of the lock and of the door, both with the place of the door, and the refresh of the target, but no message about the key, and taking the events leaves the list empty
- **AND** the world works without audio, window and GUI scripts

### Requirement: R230 Services for effects and scripts
The world SHALL reach effects, scripts and rules of the GUI scripts only through the services `Effects`, `Scripts` and `GuiRules`.

#### Scenario: T564 Services that are off and that record
- **GIVEN** the layers `Effects.Off`, `Scripts.Off` and `GuiRules.Off`, and layers of the test that write their calls down
- **WHEN** a Blood test runs the same 100 ticks of the demo area with both
- **THEN** no call traps, and the recorded calls are, for each actor and tick, those that `Actor::Update`, `RefreshEffects` and `ProcessActions` make, in this order

### Requirement: R231 List of effects
An actor SHALL keep its effects as a list that answers the questions of the rules without knowing opcodes.

#### Scenario: T565 Questions to the list
- **GIVEN** lists of random effects from the vectors
- **WHEN** a Blood test asks for an effect by opcode, parameters, resource, source and power, sums bonuses and damage reduction, checks weapon immunity, lowers parameters, and removes effects by opcode, source, slot and projectile
- **THEN** the answers and the remaining lists are those of `EffectQueue`

### Requirement: R232 Rules of a game
The world SHALL take the differences between games from the feature flags and tables of the game.

#### Scenario: T566 Features and time
- **GIVEN** the tables of all games in `gemrb/unhardcoded`
- **WHEN** a Blood test loads the rules of each of them
- **THEN** the feature flags, the lengths of a round, turn, hour and day, the start time, the slots, the class, race and kit tables and the skills are those of C++
- **AND** a missing table gives the defaults of C++
