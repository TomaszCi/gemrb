# blood-projectiles Specification

## Purpose

Launch, move and explode projectiles, cast spells, use items, and give the parts of particles, overlays and animations as C++ does.

## Requirements

### Requirement: R258 Projectiles
Projectiles SHALL travel, hit, explode and spread as in C++.

#### Scenario: T616 Numbers of projectiles
- **GIVEN** `projectl.ids` and the projectiles of the demo game and of `gemrb/tests/resources/formats`
- **WHEN** a Blood test asks for each number and name, and for numbers above the highest
- **THEN** the values are those of C++, and an unknown one gives the default projectile

#### Scenario: T617 Travel
- **GIVEN** projectiles with each travel flag, at a point, at an actor that moves and at one that is gone, in an area with walls
- **WHEN** a Blood test advances them until they end
- **THEN** state, place, orientation, bounces, trails, targets hit and events are those of C++ in every tick

#### Scenario: T618 Explosions
- **GIVEN** projectiles with an area: circles, cones, lines, walls, traps and fragments
- **WHEN** a Blood test triggers them among friends, enemies and doors
- **THEN** the number and time of explosions, children, targets with their effects and random draws are those of C++, and a trap waits for its trigger

### Requirement: R259 Casting
Scriptables SHALL cast spells as in C++, up to the projectile with its list of effects.

#### Scenario: T619 Casting a spell
- **GIVEN** casters with and without the spell, silenced, polluted aura, disturbed, in wild and dead magic
- **WHEN** a Blood test casts at a point, an actor and itself, at once and with casting time
- **THEN** refusals, casting time, used spell, projectile, wild surge, triggers, events and random draws are those of C++

### Requirement: R260 Particles
Sparks and weather SHALL be plain numbers that advance as in C++.

#### Scenario: T620 Particles
- **GIVEN** particles of each type, path and way to spawn
- **WHEN** a Blood test updates them in steps of 34 ms until they fade
- **THEN** the state, place and color of every particle, and the end, are those of C++

### Requirement: R320 Launch and hit
A projectile SHALL start, and hit, resist or bounce, as in C++.

#### Scenario: T710 Projectiles from files
- **GIVEN** files of a magic missile, an arrow, a lightning, a scorcher, a dimension door and a comet, and casters of each size and direction
- **WHEN** a Blood test launches them at a point, at an actor and at one that is not followed
- **THEN** place, height, copies, trails, sounds and random draws are those of C++ in every tick

#### Scenario: T711 Immunity, bounce and touch
- **GIVEN** targets with each kind of immunity and bounce, also those that are used up, and projectiles that need a touch or a kind of creature
- **WHEN** a Blood test lets them hit
- **THEN** who is hit, the counters that are left, the effects and the random draws are those of C++

#### Scenario: T712 Stopped time and attacks
- **GIVEN** a frozen game, a stop of the time, a shaking screen, and attackers with short, long and missing animations
- **WHEN** a Blood test advances the time and the actors
- **THEN** only the projectiles that may move do so, and that of an attack flies at the frame of C++

### Requirement: R321 Areas of effect
The area of each projectile SHALL be its own, and traps SHALL come from the file of an area.

#### Scenario: T713 Explosions of files
- **GIVEN** files with each kind of explosion of `areapro.2da`, walls whose victims come back, and targets that are counted
- **WHEN** a Blood test lets two of the same kind explode one after the other
- **THEN** each has the children, targets, effects and random draws that the first one has in C++

#### Scenario: T714 Traps of an area
- **GIVEN** an area file with traps, also with a number or an owner that is not there and with a wrong size
- **WHEN** a Blood test loads it and somebody walks into them
- **THEN** the traps are those of C++, and they wait, explode and hit as there

### Requirement: R322 Wild surges and special casts
A cast SHALL change, fail and be seen as in C++.

#### Scenario: T715 Wild surges
- **GIVEN** a wild mage and a table with each kind of surge, at an actor, a place and the caster
- **WHEN** a Blood test casts
- **THEN** the spell, the projectiles, their targets and speed, messages and random draws are those of C++, and one that rolls again at a place fires there

#### Scenario: T716 Casts in special places
- **GIVEN** casters indoors, in dead magic, in armor, hidden, in a sanctuary, doors and regions, and a party that rests with healing spells
- **WHEN** a Blood test casts with and without waiting, and rests
- **THEN** refusals, projectiles, used spells, healed members, events and random draws are those of C++, and an area with dead magic stops the cast

### Requirement: R323 Use of items
Items SHALL be used as in C++, up to the projectile with its list of effects.

#### Scenario: T717 Using an item
- **GIVEN** potions, wands and scrolls, also used up, without a file or without an ability, and users who are stunned, polluted or without the skill
- **WHEN** a Blood test uses them at an actor and at a place, with each flag
- **THEN** result, charges, projectile, aura, events and random draws are those of C++

### Requirement: R324 Animations of an area
Sparks and animations of an area SHALL be in the order of C++ and end when they do there, apart from the differences in `blood/AGENTS.md` (D991, D998).

#### Scenario: T718 Sparks, animations made of others and portals
- **GIVEN** an area with sparks of each kind, VEF files, their form as a table, and a portal of PST
- **WHEN** a Blood test advances the pictures
- **THEN** order, frames, ends and new animations are those of C++

### Requirement: R325 Overlays and drawn projectiles
The world SHALL say which overlays an actor has, and what to draw for a projectile.

#### Scenario: T719 Overlays and drawn projectiles
- **GIVEN** actors with each overlay and each number of seven eyes, and projectiles with each flag for drawing
- **WHEN** a Blood test changes the stats and draws the projectiles
- **THEN** animations, phases, frames, places, flags and tints are those of C++, and sparks appear at the projectile
