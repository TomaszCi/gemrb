## ADDED Requirements

### Requirement: R360 Saving an actor
`gemrb.world` SHALL turn an actor into the values of a CRE file or, for a character, of a CHR file, so that the written file equals that of C++ byte for byte, except for the known differences D62 to D73.

#### Scenario: T840 Creatures of all games
- **GIVEN** the creatures and characters of the fixtures of BG1, BG2, IWD, IWD2 and PST, loaded into a world with the rules of their game
- **WHEN** a Blood test saves each at once
- **THEN** the bytes are those of C++ for the same actor

#### Scenario: T841 A creature that has changed
- **GIVEN** creatures with other stats, hit points, things, spells, effects with each timing, and a local variable
- **WHEN** a Blood test saves them
- **THEN** the bytes are those of C++
- **AND** only the effects that last are saved, with the bits of the saving throw as the file has them
- **AND** a variable beside an effect that stores another one and has not run yet is counted, and the creature can be read back with both (D1203)
- **AND** the recovery of morale of IWD2 comes back as it was (D1205)

#### Scenario: T842 What the game adds is taken away
- **GIVEN** members with a bonus to hit points by constitution, two weapons and stars in a style
- **WHEN** a Blood test saves, loads and saves them again
- **THEN** the hit points and attacks in both files are those without the bonus, and the bytes are those of C++

#### Scenario: T843 Exported characters
- **GIVEN** the exported characters of the five games, with changed buttons for weapons, things, spells and songs
- **WHEN** a Blood test saves them
- **THEN** the bytes are those of `WriteChrHeader` and of the creature
- **AND** a character of BG1 or PST with a local variable has the creature of a saved game, and can be read back with it (D1204)

### Requirement: R361 Saving an area
`gemrb.world` SHALL turn a loaded area into the values of an ARE file, so that the written file equals that of C++ byte for byte, except for the known differences.

#### Scenario: T844 Areas of all games
- **GIVEN** the areas of the fixtures of BG, IWD, IWD2 and PST, and both areas of the demo
- **WHEN** a Blood test loads and saves each at once
- **THEN** the bytes are those of C++

#### Scenario: T845 An area that has changed
- **GIVEN** `ar0100` with opened, unlocked and damaged doors, disarmed regions, emptied containers, things on the ground, notes, explored cells, spawns that were used and variables
- **WHEN** a Blood test saves it
- **THEN** the bytes are those of C++, and empty piles are not in the file

#### Scenario: T846 Traps in a saved area
- **GIVEN** traps of members and of somebody outside of the party, with effects
- **WHEN** a Blood test saves the area, drops it and loads it again
- **THEN** the bytes are those of C++, and the traps lie in their places with their effects and owners
- **AND** an area that is saved right after loading still has its traps (D1206)

#### Scenario: T847 Actors in a saved area
- **GIVEN** members, NPCs that the game keeps, summoned creatures, dead ones with and without a body that stays
- **WHEN** a Blood test saves the area
- **THEN** only those are in the file whom C++ writes, in its order, with the same flags, schedules and places
- **AND** somebody whom an area of IWD2 has enabled is there after loading it again (D1207)
- **AND** an area with the creature of D1203 can be read back

### Requirement: R362 Loading a saved game
`gemrb.world` SHALL replace its game by a saved one, with the party, the others, variables, journal, maps, changed files and custom strings, and SHALL leave the running game as it is if the saved one cannot be read. An area that cannot be unpacked SHALL only stop loading if it is the one that the game enters.

#### Scenario: T848 Saved games of all games
- **GIVEN** the GAM files of the fixtures for the demo, BG1, BG2, ToB, IWD, IWD2 and PST
- **WHEN** a Blood test loads each
- **THEN** the game, its members and the others have the values that C++ has after loading
- **AND** a game whose member or other one has no creature is loaded without him (D1194), and one with more saved places than members with all places (D1209)

#### Scenario: T849 Entering a loaded game
- **GIVEN** a saved game of the demo with a party that is not in the first slots
- **WHEN** a Blood test loads and enters it
- **THEN** the slots have no holes, the area of the first selected member is the current one, and time passes

#### Scenario: T850 Damaged saved games
- **GIVEN** a running game, and saved games with a cut GAM, WMP, SAV or TOH file, with a damaged store, with a damaged area in which the first selected member is, with another damaged area, and with a member whose creature is damaged
- **WHEN** a Blood test loads each
- **THEN** all but the last two fail and the running game is unchanged (D1193)
- **AND** the one with another damaged area loads with a line in the log if that area cannot be unpacked, the visit of the area is an error after which the party is where it was, and the next saved game has the area with its bytes unchanged (D1195)
- **AND** the last loads without that member, with a line in the log (D1194)

### Requirement: R363 Saving the game
`gemrb.world` SHALL collect the game, its stores and its world maps into the values of GAM, STO and WMP files that are equal to those of C++ byte for byte, except for the known differences.

#### Scenario: T851 The game and its maps
- **GIVEN** the saved games of T848, each loaded, and the one of the demo with a changed party, journal, variables and time
- **WHEN** a Blood test saves them
- **THEN** the GAM and WMP files have the bytes of C++ for the same clock and the same screen
- **AND** the mode Heart of Fury of IWD2 (D1208), the variable of PST with a space in its name (D1210) and the real time of PST (D1212) come back after loading
- **AND** a game of IWD2 that somebody left has him among the others and can be loaded, and he is there once, with his name, his sounds, his statistics, his levels and his hit points, also in the mode Heart of Fury (D1213)
- **AND** a name or a folder of sounds with a letter that the encoding of the game does not have is saved as an empty text, as in C++, with a line in the log, and saving does not fail

#### Scenario: T852 Stores and bags
- **GIVEN** stores of each version in which things were bought, sold and stolen, and a bag
- **WHEN** a Blood test saves them
- **THEN** the bytes are those of C++ (D1211), and loading them again gives the same store, but at least one piece of each thing and without the number of pieces that somebody wanted

### Requirement: R364 Changed files
The world SHALL keep its changed areas and stores as members of an archive in memory, and SHALL save and drop an area that nobody needs, as `Game::DelMap` and `Interface::SwapoutArea` do.

#### Scenario: T853 Areas that go and come back
- **GIVEN** a party that leaves `ar0100`, in which a door is open and things lie on the ground
- **WHEN** the next ticks run and the party comes back
- **THEN** only the current area is loaded in between, and the area that comes back has the open door and the things
- **AND** a file in the saved members is taken before the one of the game
- **AND** in IWD2 somebody who left the party there is in the area that comes back, once and as he was (D1213)

#### Scenario: T854 Areas that stay
- **GIVEN** areas with a member, with somebody who takes an exit, with an enemy who follows a member, with the actor of a cutscene, and with a creature in limbo
- **WHEN** the ticks run
- **THEN** the areas stay as long as in C++

#### Scenario: T855 What happens when an area goes
- **GIVEN** three areas, a file of spawns for leaving, a familiar beside its master's old place, and selected summoned creatures
- **WHEN** the party moves on
- **THEN** each area goes in the first tick that allows it, the spawns for leaving run once, and nobody who has gone is selected (D1190, D1191)
- **AND** a companion who was selected when his area went is saved as not selected, and can be selected when the area is back (D1214)
- **AND** without a party the familiar stays in its place (D1192)

#### Scenario: T856 Areas that are not saved
- **GIVEN** an area with the flag that it is not saved, which was saved before
- **WHEN** it goes
- **THEN** its saved member goes too, and the next visit begins with the file of the game

#### Scenario: T857 The archive of a saved game
- **GIVEN** a loaded game with areas that were never visited, changed ones and stores
- **WHEN** a Blood test makes the archive
- **THEN** the members that were not visited have the packed bytes that were loaded, all members are in the order of their names, and the custom strings are last
- **AND** unpacked, the changed members have the bytes of C++

### Requirement: R365 Round trip
The world SHALL give the same saved game after it was saved and loaded.

#### Scenario: T858 Load, save and load the demo game
- **GIVEN** the demo game with a party, a changed area, an opened store and a custom string
- **WHEN** a Blood test saves it in memory, loads that, enters it and saves it again without a tick between
- **THEN** each unpacked file is equal in both saves
- **AND** the test needs no installed game and is never skipped
