## ADDED Requirements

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
