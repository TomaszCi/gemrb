## ADDED Requirements

### Requirement: R250 Stats
An actor SHALL have base and modified stats under the numbers of `ie_stats.h`, with the limits and reactions of C++.

#### Scenario: T598 Creatures
- **GIVEN** the creatures of the demo game and of `gemrb/tests/resources/formats`, with the tables of each game
- **WHEN** a Blood test makes actors from them
- **THEN** all 256 base stats, names, scripts, colors, hit points, items, spells, circle size and speed are those of C++ after `CREImporter` and `InitStatsOnLoad`, without effects

#### Scenario: T599 Changing stats
- **GIVEN** an actor
- **WHEN** a Blood test sets each stat to values below, at and above its limits, directly and with each kind of modifier
- **THEN** the stored value and everything that the reaction to the change does equal those of C++

#### Scenario: T600 Refreshing
- **GIVEN** characters of all classes, kits, dual and multi classes and races at levels 1, 9, 20 and 40, with abilities from 1 to 25
- **WHEN** a Blood test refreshes them
- **THEN** all modified stats, hit points, saving throws, attacks, spell bonuses and fatigue are those of C++

### Requirement: R251 Combat
Attacks and saving throws SHALL follow the formulas of C++ and draw the same random numbers.

#### Scenario: T601 Armor, attack and saving throws
- **GIVEN** pairs of actors with random stats, armor, weapons and styles, in rules of the second and third edition
- **WHEN** a Blood test asks for the armor class, attack bonus, proficiency, dual wielding, critical range, sneak attack, backstab and all saving throws
- **THEN** every part of the results is that of C++

#### Scenario: T602 Rounds
- **GIVEN** the same pairs and a seed
- **WHEN** a Blood test runs 10 rounds of attacks
- **THEN** the ticks of the attacks, hits, misses and critical ones, projectiles with their effects, triggers, events and random draws are those of C++
- **AND** the effects of a hit are only listed, as opcodes come with WS-12

#### Scenario: T603 Damage and death
- **GIVEN** actors with resistances, damage reduction, stone skin values and different difficulties
- **WHEN** a Blood test deals damage of each type until they die, and resurrects them
- **THEN** hit points, interrupted spells, morale, chunks, dropped items, experience, variables, triggers and events are those of C++, and an actor dies only once

### Requirement: R252 State and skills
Actors SHALL keep modal states, skills, levels and stances as in C++.

#### Scenario: T604 Modal states and skills
- **GIVEN** actors with all skills, in light and shadow, seen and unseen
- **WHEN** a Blood test starts and stops each modal state, hides, turns undead, uses magic devices and checks the skills for several rounds
- **THEN** the states, results, events and random draws are those of C++

#### Scenario: T605 Learning and levels
- **GIVEN** characters below and above the experience for a level
- **WHEN** a Blood test adds experience, changes levels, kits, feats and class abilities, and learns spells with each flag
- **THEN** levels, stats, abilities, reasons for a refusal and experience are those of C++

#### Scenario: T606 Stances, sounds and size
- **GIVEN** actors with several animations, sound sets as folder, table and INI, and armor
- **WHEN** a Blood test changes stances, walks, is hit, is selected and speaks
- **THEN** the stance, frames, region for drawing, name of each sound and its channel, and time until the next one are those of C++
