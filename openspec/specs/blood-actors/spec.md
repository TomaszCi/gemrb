# blood-actors Specification

## Purpose

Give actors their stats, combat, death, speech, modal states, reputation and update of each tick as C++ does.

## Requirements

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

### Requirement: R304 Attacks with special rules
An attack SHALL count bonuses against kinds of creatures, feats, states and effects as C++ does, but for the differences in the list.

#### Scenario: T680 Bonuses of an attack
- **GIVEN** pairs of actors with effects against kinds of creatures and for the enchantment, with each feat of a fight, with expertise and power attack, with Tenser's transformation, a magic weapon, and in Planescape with Dead Truce and the token
- **WHEN** a Blood test asks for the attack bonus, damage and armor class, with each rule alone and with some together
- **THEN** every part of the results is that of C++, but for D915, D916, D917 and D927

#### Scenario: T681 Attacks with special results
- **GIVEN** an attacker who is a puppet, removed, berserk or smites evil, luck that never helps against the concealment, a target that is concealed, helpless, invulnerable, large, wears a helmet or has the eye of the sword, effects on critical hits and misses, and weapons that break
- **WHEN** a Blood test runs attacks of members of the party and of others with fixed seeds
- **THEN** hits, misses, critical hits, damage, spells, broken weapons, shaking, removed effects, events and random draws are those of C++, and nobody attacks a target that is dead or cannot be seen (D925)

#### Scenario: T682 Sneak attacks
- **GIVEN** thieves of several levels, visible and invisible, in front of and behind the target, with and without the option for sneak attacks and its tables
- **WHEN** a Blood test runs hits in each game, also with hamstring, arterial strike, crippling strike and a spell of the backstab
- **THEN** damage, factor, spells, effects, messages and random draws are those of C++, but for D834, D918, D919 and D920

### Requirement: R305 Bonuses of saving throws
A saving throw SHALL count schools, races, feats, classes, allies, traps and the difficulty as C++ does.

#### Scenario: T683 Saving throws with bonuses
- **GIVEN** actors with each race, feat and class that counts, with a bonus against a school, with a paladin nearby, and effects of each school from spells, traps and animal taming
- **WHEN** a Blood test asks for each saving throw, also twice with the same roll and for a dead actor
- **THEN** the results and messages are those of C++, but for D924 and D926, and the same result is told only once in a row

### Requirement: R306 Protection from damage and its results
Damage SHALL be stopped, reduced and followed by its results in the order of C++.

#### Scenario: T684 Protections
- **GIVEN** targets with luck and mirror images, a tortoise shell, the eye of the mage, stone, golem and iron skins, the cloak, armor and mantle of Planescape, damage reduction and resistances above 100, and targets that are removed or cannot be reached
- **WHEN** a Blood test heals, and deals damage of each type, with weapons of several enchantments, until each protection is used up
- **THEN** the damage, what is left of the protection, the messages and the random draws are those of C++, but for D912, D913 and D914, a healing leaves the points of a protection, and the attacker says that his weapon has no effect

#### Scenario: T685 Results of damage
- **GIVEN** targets that sleep, cast, are innocent, or are above half of their hit points, and damage that stuns, does not wake, is limited or drains
- **WHEN** a Blood test deals the damage in games with each rule for disrupted spells
- **THEN** hit points of both, sleep, interrupted spells, reputation, cleave, pauses, pictures and sounds of the hit are those of C++, but for D910, D911, D923, D926 and D928

### Requirement: R307 Death and its results
A death SHALL reach the killer, the party, those nearby, the variables and the body as in C++.

#### Scenario: T686 Killers and pieces
- **GIVEN** killers who are members, summoned creatures, familiars, dead or nobody, and victims who are innocent, guards, evil, members, frozen or petrified
- **WHEN** the victims die in a Blood test, with Gore on and off
- **THEN** experience, kill statistics, reputation, morale, triggers, variables, pieces of the body with their time, and random draws are those of C++, but for D923 and D925

#### Scenario: T687 Reactions to a death
- **GIVEN** a party of six and creatures nearby that are friends, enemies and of the same kind, with and without `death.2da`
- **WHEN** members and others die in a Blood test
- **THEN** who reacts, the line or sound, the morale of each and the random draws are those of C++

#### Scenario: T688 What stays of the dead
- **GIVEN** dead actors that were disintegrated, chunked, belong to the party, are in a dialog or could not begin one, keep or lose their body, are of an extra sex, have names for the variables, or are the protagonist
- **WHEN** a Blood test checks them until nothing changes any more
- **THEN** dropped and destroyed things, variables and counters of each game, the state, the time of removal and whether the body goes are those of C++, and each variable counts a death once

#### Scenario: T689 Resurrection
- **GIVEN** dead and living actors, with variables of their death, in Planescape and in other games
- **WHEN** a Blood test resurrects them where they are and at a point that is taken
- **THEN** place, stats, flags, stance, actions, morale and variables are those of C++, and nothing changes for the living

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

### Requirement: R310 Speech
Actors SHALL be heard with the lines, sound sets, tables and files of C++, in the same order and with the same random draws.

#### Scenario: T690 Sounds of creatures
- **GIVEN** creatures without lines, with a sound table, another table for their animation, an INI file, blanks in it, and nothing
- **WHEN** a Blood test asks for each kind of sound, and lets them attack, get hit, die and be selected
- **THEN** the name of the sound, its channel, whether there is an answer at all and the random draws are those of C++
- **AND** the sound of dying comes without a line (D921), and that of an attack only without a line (D922)

#### Scenario: T691 Voices
- **GIVEN** characters with the sound sets of each kind of game, in folders and not, with files for all, some and none of the lines, and a table that renumbers them
- **WHEN** they speak in a Blood test, also silenced and dying
- **THEN** the chosen line, its file and folder, the answer and the random draws are those of C++

#### Scenario: T692 Words between members and armor
- **GIVEN** members with a table of what they think of each other, actors with each kind of armor, and a party before the start of the expansion
- **WHEN** a Blood test lets members comment on each other, changes stances and directions in and out of a fight, and brings the party to the start of the expansion
- **THEN** insults, compliments, answers, the result, places, directions, the sounds of the armor in their order and the random draws are those of C++

### Requirement: R311 Modal states and hiding
Modal states SHALL begin, act in each round and end as in C++, and hiding, turning undead and magic devices SHALL succeed and fail as there.

#### Scenario: T693 Rounds of modal states
- **GIVEN** actors with each modal state, with neighbours, haste, slowness, a lingering song, and states that hold them
- **WHEN** a Blood test runs several rounds, moves them, repeats a state and lets them rest and die
- **THEN** the state, the spells with their targets, the messages, the lingering rounds and the time of the last round are those of C++

#### Scenario: T694 Hiding, turning undead and magic devices
- **GIVEN** thieves in light and shadow with and without armor and observers, undead and paladins before good and evil clerics, and thieves with wands and scrolls, also with a huge level
- **WHEN** a Blood test lets them hide, turns the undead and uses the devices
- **THEN** results, messages, effects, damage and random draws are those of C++, but for D931 and D933

### Requirement: R312 Panic and forced actions
Panic, charm, confusion, berserk and boredom SHALL give the actions of C++ at the same ticks.

#### Scenario: T695 Panic, forced and idle actions
- **GIVEN** actors in each of these states, with and without a target, an action, an attacker and an area on the screen
- **WHEN** a Blood test makes them panic and runs their scripts for several rounds
- **THEN** states, actions with their objects, lines, turned heads, the time of the next comment and random draws are those of C++, but for D932

### Requirement: R313 Learning and quick slots
Learning SHALL give the spells, reasons, messages and experience of C++, and quick slots and buttons SHALL follow the inventory and the class.

#### Scenario: T696 Learning with experience
- **GIVEN** characters who know a spell, are specialists, have a low intelligence or gain class abilities, and locks, traps and dreams
- **WHEN** a Blood test teaches spells with each flag, adds and removes abilities, opens locks, disarms traps and lets the protagonist dream
- **THEN** the result, the book, the messages, the experience of each member and the random draws are those of C++, but for D934

#### Scenario: T697 Quick slots, buttons and feats
- **GIVEN** members of each class with two to four weapons and quick items
- **WHEN** a Blood test puts things into the slots and takes them out, changes the class and sets feats below and above their limits
- **THEN** quick slots with their abilities, buttons, feats, stats and the number of refreshes are those of C++, but for D930

### Requirement: R314 Reputation and happiness
The reputation SHALL change the happiness of the members and the class abilities of paladins and rangers as in C++.

#### Scenario: T698 Happiness and the fallen
- **GIVEN** members of each alignment, paladins, rangers, a kit that is an exception, and the protagonist
- **WHEN** the reputation or the alignment changes in a Blood test, and paladins and rangers die and are raised with a low reputation
- **THEN** happiness, lines, who leaves the party, who falls, and their effects are those of C++, but for D935

### Requirement: R315 Update of an actor
In each tick an actor SHALL change stance, selection, talking, speed and modal state as in C++.

#### Scenario: T699 Ticks of an actor
- **GIVEN** actors in each stance, with and without pictures, in a trap, held, talking, in a dialog, running and hasted
- **WHEN** a Blood test updates them for 60 ticks
- **THEN** stance, frame, selection, speed, sounds of steps, messages and random draws of each tick are those of C++
