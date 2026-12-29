## ADDED Requirements

### Requirement: R237 Loading an area
An area SHALL be built from its ARE, WED and maps with the rules that `AREImporter` applies.

#### Scenario: T574 Sight in the demo area
- **GIVEN** the area `ar0100` of the demo game
- **WHEN** the ported tests run: `MapTest.GetBlockedInLineTest1`, `MapTest.GetBlockedInLineTileTest1`, `MapTest.GetBlockedInLineTestDouble`
- **THEN** all of their assertions hold

#### Scenario: T575 Path in the demo area
- **GIVEN** the area `ar0100` and an actor of size 2
- **WHEN** the ported test `MapTest.FindPathTest` finds the path from 1270,640 to 1071,699
- **THEN** its points are 1224,690, 1208,702, 1160,714 and 1064,702, the path from 1126,601 to 685,655 has one point, and all other assertions of the test hold

#### Scenario: T576 Areas of the demo game
- **GIVEN** the areas `ar0100` and `ar0110`
- **WHEN** a Blood test loads them, by day and by night
- **THEN** the hash of the search map, material, height and light, and the values of all actors, doors, containers, regions, entrances, spawns, ambients, notes, animations and walls equal those of C++

#### Scenario: T577 Rules of other games
- **GIVEN** the area files of `gemrb/tests/resources/formats` with the features of each game
- **WHEN** a Blood test loads them
- **THEN** the difficulty, scripts, default sounds of doors, door flags of IWD2, notes of `autonote.ini`, tracking and reverb are those of C++
- **AND** an area without WED or search map gives an error that names the file, and no area

### Requirement: R238 Fog and sight
An area SHALL know which parts were explored and which are visible now.

#### Scenario: T578 Exploring
- **GIVEN** the demo area with actors that have different visual ranges, walls and opaque doors
- **WHEN** a Blood test explores from several places, opens a door and updates the fog
- **THEN** the hashes of both bitmaps and the actors that become visible equal those of C++ after each step

### Requirement: R239 Questions to an area
An area SHALL answer questions about its objects in the order of C++.

#### Scenario: T579 Looking up objects
- **GIVEN** an area with actors in all states, overlapping doors, containers and regions
- **WHEN** a Blood test asks for objects at points, in circles and rectangles, by name, dialog, resource and id with all combinations of the flags `GA_*`, and for the edge, entrance, cursor, terrain sound, light and height of points
- **THEN** the answers and their order are those of C++, and a point outside of the area gives nothing

### Requirement: R240 What an area shows
An area SHALL give the objects to draw in the order of C++, without drawing.

#### Scenario: T580 Animations of an area
- **GIVEN** animations with all flags and schedules
- **WHEN** a Blood test advances the time over a day
- **THEN** the animations that show, their frames, heights and regions are those of C++

#### Scenario: T581 Order of drawing
- **GIVEN** the demo area with actors, piles, animations, projectiles and sparks at the same and at neighbouring heights
- **WHEN** a Blood test asks for the list to draw in a viewport
- **THEN** the kinds and ids are in the order in which `Map::DrawMap` takes them, and each has the walls that cover it
