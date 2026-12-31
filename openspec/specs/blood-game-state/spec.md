# blood-game-state Specification

## Purpose

Keep the party, time, journal, world map, spawns and weather of a game, and run its frames as C++ does.

## Requirements

### Requirement: R245 Party
The game SHALL keep the party, the other persistent characters and the selection.

#### Scenario: T590 Living members
- **GIVEN** `with_demo_game` and three members, of which the second is dead
- **WHEN** the ported test `GameTest.GetPCOnlyAliveSkipsDeadPCs` runs
- **THEN** all of its assertions hold

#### Scenario: T591 Joining and leaving
- **GIVEN** the demo game
- **WHEN** a Blood test lets actors join and leave, swaps and removes them, selects them with each flag, moves the party to `ar0110` and back, and fills the party beyond its size
- **THEN** slots, party ids, selection, areas, variables and events equal those of C++ after each step

### Requirement: R246 Time
The game SHALL advance time, rest and combat as in C++.

#### Scenario: T592 Timer of fades and shakes
- **GIVEN** `with_demo_game`, and milliseconds given by the test
- **WHEN** the ported tests run: `GlobalTimerTest.FadeToColorLastsItsLength`, `GlobalTimerTest.FadeFromColorLastsItsLength`, `GlobalTimerTest.FadeToThenFromColor`, `GlobalTimerTest.FadeFromColorSurvivesHitches`, `GlobalTimerTest.FadeToColorSurvivesHitches`, `GlobalTimerTest.FadeToColorFallback`, `GlobalTimerTest.ScreenShakeLastsItsLength`, `GlobalTimerTest.GameTimeStopsWhileFading`
- **THEN** all of their assertions hold, and a fade of 12 ticks ends exactly with the 12th tick

#### Scenario: T593 Days, rest and time stop
- **GIVEN** a party with wounds, spells and fatigue, by day and by night
- **WHEN** a Blood test advances the time across an hour and a day, rests with each check, is interrupted, stops time for one actor and starts weather
- **THEN** time, day or night, refusals to rest, healing, spells, weather, combat counter (150 ticks after the last attack) and events are those of C++

#### Scenario: T594 Calendar
- **GIVEN** a table of months with months of one day, the calendars of the vectors, and no table
- **WHEN** a Blood test asks for the day and month of each day of two years
- **THEN** the tokens and days are those of C++, and without a table the day is 0

### Requirement: R247 Journal, experience and variables
The game SHALL keep the journal, reputation, gold, familiars, places and variables, and share experience.

#### Scenario: T595 Journal and experience
- **GIVEN** the tables of each game
- **WHEN** a Blood test adds, moves and deletes entries, changes reputation and gold beyond their limits, and shares experience with each flag
- **THEN** the entries, values, members who get experience and events are those of C++

### Requirement: R248 World map
The world map SHALL find areas, distances and encounters as in C++.

#### Scenario: T596 Distances and encounters
- **GIVEN** the world maps of the demo game and of `gemrb/tests/resources/formats`, and random ones
- **WHEN** a Blood test calculates distances from each area in each direction, looks for links and encounters, and changes the status of areas
- **THEN** distances, ways, visible and reachable areas and the encounter area are those of C++, and an unknown area gives no distance

### Requirement: R249 Spawns
Areas SHALL spawn creatures from their spawn points, from INI files and when a rest is interrupted.

#### Scenario: T597 Spawns
- **GIVEN** spawn points with all methods and schedules, and the spawn files of the vectors
- **WHEN** a Blood test triggers them with several difficulties, party levels, times and variables
- **THEN** the creatures, places, scripts and variables, and the number of random draws, are those of C++, and a creature that does not exist is logged and left out

### Requirement: R327 Frames and pictures
`World.tick` SHALL do for each pass of the main loop what `Interface::GameLoop` does, and `begin_picture` SHALL do for each picture what `Map::DrawMap` changes in the world.

#### Scenario: T723 Frames of the game
- **GIVEN** a game that runs, is frozen, talks, fades or shakes, with members in two areas
- **WHEN** a Blood test calls `World.tick` with short and long times between two calls
- **THEN** the time of the game, the real time, the ticks, the current area, the view, the combat counter and the events are those of C++

#### Scenario: T724 Actors out of sight
- **GIVEN** actors in view, in the fog, dead, and with something to do, and an area with a file of spawns
- **WHEN** a Blood test begins a picture
- **THEN** those that C++ lets rest are idle and can cause a pause again, all others stay as they are, and the creatures of the file appear

### Requirement: R328 Weather
The weather SHALL follow the chances of the area, and be asked for once in each hour.

#### Scenario: T725 Rain, snow and lightning
- **GIVEN** areas outdoors and indoors with chances from 0 to 100, and the option for the weather on and off
- **WHEN** a Blood test advances the weather for each picture
- **THEN** the bits, the drops, the random draws and the sounds are those of C++
- **AND** rain that the roll of a new hour confirms goes on until the next hour
