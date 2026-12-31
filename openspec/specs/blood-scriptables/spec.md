# blood-scriptables Specification

## Purpose

Give everything that runs scripts its queue of actions and triggers, its movement and its texts, without the scripts themselves.

## Requirements

### Requirement: R241 Scripts, actions and triggers
Every scriptable SHALL keep its scripts, queue of actions, triggers and timers, and run them at the ticks of C++.

#### Scenario: T582 Queue of actions
- **GIVEN** a layer of `Scripts` whose actions end at once, block, wait, move or start a fade
- **WHEN** a Blood test adds actions behind, in front and while one runs, clears the queue with each flag, and processes it
- **THEN** the action that runs, its ticks, the wait and the rest of the queue equal those of C++ after each tick, and an action that cannot be interrupted stays

#### Scenario: T583 Ticks of scripts
- **GIVEN** actors, doors and an area with other ids
- **WHEN** a Blood test runs 64 ticks
- **THEN** a script runs only at ticks where the tick and the global id have the same remainder modulo 16, an area also in its first tick, and a dead actor runs once
- **AND** charmed, idle, hidden and forced actors run at the ticks of C++

#### Scenario: T584 Triggers and timers
- **GIVEN** a scriptable with triggers and timers
- **WHEN** a Blood test adds, matches and clears triggers, sends one to all others, and lets timers run out
- **THEN** the matches, the last objects and the timers are those of C++

### Requirement: R242 Movement
Actors SHALL walk, step aside and give up as in C++, with the same position in every tick.

#### Scenario: T585 Movement tests
- **GIVEN** `with_demo_game` and the areas of `TestGameMap.h` drawn as text
- **WHEN** the ported tests run: `MovementTest.DrawnMapCarriesARealActor`, `MovementTest.GlyphsDecideSizeAndParty`, `MovementTest.EveryDrawnSizeHasACreature`, `MovementTest.WalksToItsDestination`, `MovementTest.StopsShortOfADestinationItDoesNotFitInto`, `MovementTest.LeavesNoStaleFootprintWhereItStarted`, `MovementTest.WalksAroundABarrierWithoutCrossingIt`, `MovementTest.StopsAgainstAWallFaceRatherThanWalkingIntoIt`, `MovementTest.WalksADiagonalThatHugsAStaircaseOfWallFaces`, `TraversabilityLiveTest.CacheFollowsTheActorAsItWalks`, `TraversabilityLiveTest.MovingActorIsMarkedNonTraversable`, `TraversabilityLiveTest.CacheCountsAndClearsOverlappingActors`, `TraversabilityLiveTest.LiveCachePicksUpAnActorAddedAfterTheCacheSettled`, `TraversabilityLiveTest.LiveCacheForgetsAnActorRemovedFromTheMap`, `TraversabilityLiveTest.LiveCacheRoutesAroundABlockingActor`, `TraversabilityLiveTest.LiveCacheTreatsAMovingActorAsAlwaysBlocking`, `TraversabilityLiveTest.LiveCacheLetsAnActorIgnoreItsOwnTile`, `TraversabilityLiveTest.IsOverConsistentFromEveryPixelOfItsTiles`, `BumpTest.NoBumpingIfSpaceAvailable`, `BumpTest.ABumpableCrowdInAChokepointIsBumped`, `BumpTest.CanBumpSequentialActors`, `BumpTest.CantBumpIfNoSpace`, `BumpTest.DISABLED_ABumpableCrowdIsPushedAsideAndComesBack`, `BumpTest.ASolidCrowdIsWalkedAroundWithoutMoving`
- **THEN** all of their assertions hold, those with parameters for each parameter, and the disabled one is an expected failure
- **AND** five of them also hold with creatures from the files of the demo, whose animations, sounds, speed and modal states are updated in each tick

#### Scenario: T586 Walks compared with C++
- **GIVEN** drawn maps with up to 12 actors of different sizes and speeds, a seed, and orders at given ticks: walk, add a waypoint, run away, walk at random, follow a line, stop
- **WHEN** a Blood test runs 600 ticks
- **THEN** position, orientation, stance, state of movement and number of random draws equal those of C++ in every tick, in both modes of requests

### Requirement: R243 Doors, containers and regions
Doors, containers, regions and traps SHALL react to actors as in C++.

#### Scenario: T587 Doors
- **GIVEN** doors that are open, closed, locked, secret, trapped or blocked by an actor
- **WHEN** a Blood test opens, closes, locks, picks, bashes and unlocks them, and finds the secret ones, with actors of several skills
- **THEN** flags, search map, tiles, outline, cursor, triggers and events are those of C++, and a door does not close on an actor

#### Scenario: T588 Containers and regions
- **GIVEN** containers and piles with items, and regions of all three kinds, with and without traps
- **WHEN** a Blood test adds and takes items, picks locks, finds and disarms traps, and lets actors enter
- **THEN** contents, icons on the ground, empty piles that go away, flags, travel and triggers are those of C++

### Requirement: R244 Text over heads
A scriptable SHALL keep the text over its head with its time and place.

#### Scenario: T589 Text over a head
- **GIVEN** a scriptable
- **WHEN** a Blood test sets, appends and fixes texts and advances the time
- **THEN** the texts, their places, their fading and their end are those of C++
