## ADDED Requirements

### Requirement: R329 Opcodes by name
The rules SHALL find the opcode, the flags and the text of each number by the name in `effects.ids` of the game.

#### Scenario: T726 Names, numbers and flags
- **GIVEN** the `effects.ids` and `efftext.2da` of eight games
- **WHEN** a Blood test loads the rules of each game
- **THEN** the opcode, the flags and the text of each number below 512 are those of C++
- **AND** a number of 512 or more has no opcode (D1016)

### Requirement: R330 Lists of effects
A list of effects SHALL answer, change and end its effects as the queue of C++, and each effect in it SHALL have a number of its own.

#### Scenario: T727 Counting and removing
- **GIVEN** random lists of effects
- **WHEN** a Blood test counts them, asks for their order and ends some of them
- **THEN** the answers and the lists are those of C++

#### Scenario: T728 Spells that are taken away
- **GIVEN** random lists with levels, schools and kinds, some of which can be dispelled
- **WHEN** a Blood test removes levels of effects and dispels
- **THEN** the effects that end, the texts and the random draws are those of C++
- **AND** removing the first spell twice removes two spells (D1012), and a dispel at the same level works in 50 of 100 cases (D1013)

#### Scenario: T729 Effects made from others
- **GIVEN** effects of each timing mode in BG2 and PST
- **WHEN** a Blood test makes effects, copies, effects that end a summoned creature, and asks what is saved
- **THEN** they are those of C++
- **AND** a summoned creature vanishes when its effect ends (D1010, D1011)
- **AND** the effects that the world makes itself have a target and always work

#### Scenario: T744 An effect that is changed during a walk
- **GIVEN** a list whose effects are walked by number
- **WHEN** a Blood test adds effects at both ends, ends one and writes an older copy back
- **THEN** no effect is visited twice, those at the end are reached, those in front are not, and the ended one stays ended

#### Scenario: T746 The first spell without a source
- **GIVEN** a list whose first effects have no source, with spells after them
- **WHEN** a Blood test removes only the first spell
- **THEN** only the first effect ends, and the spells after it stay (D1146)

### Requirement: R331 Lists of texts
A list of texts with weights SHALL be read from its SRC file, and one text SHALL be drawn by its weight.

#### Scenario: T730 Weighted texts
- **GIVEN** SRC files with equal and different weights, an empty one and one that is cut off
- **WHEN** a Blood test reads them and draws texts
- **THEN** the entries, and the draws for weights of 1, are those of C++
- **AND** with other weights each text comes as often as its weight says, and an empty list gives none (D1015)

### Requirement: R332 Resistance to an effect
A new effect SHALL be tested for its chance, the level of the target, immunity, magic resistance and saving throws, in the order of C++.

#### Scenario: T731 Chance, level and dice
- **GIVEN** effects with limits for the chance and the level, and effects with dice
- **WHEN** a Blood test applies them to an actor
- **THEN** who is affected, the amounts and the random draws are those of C++

#### Scenario: T732 Immunity and magic resistance
- **GIVEN** actors with immunities, antimagic and magic resistance in BG2, IWD2 and PST
- **WHEN** a Blood test applies effects of others and of their own
- **THEN** the results, texts and random draws are those of C++

#### Scenario: T733 Saving throws
- **GIVEN** actors with bonuses, schools and evasion in four games
- **WHEN** a Blood test applies effects with each kind of saving throw
- **THEN** who is saved and what is halved are those of C++
- **AND** half of a negative amount is negative (D1005)

#### Scenario: T745 Half damage without a saving throw
- **GIVEN** damage that is halved after a failed saving throw, and an actor with improved evasion in IWD2
- **WHEN** a Blood test applies it with and without a kind of saving throw
- **THEN** without one the damage is whole (D1145), and after a failed one it is halved as in C++

#### Scenario: T747 A sequencer that is resisted
- **GIVEN** a sequencer of BG2 that can be resisted, and an actor who resists all magic
- **WHEN** a Blood test applies it
- **THEN** it works with the random draws of C++, and no text says that the magic was resisted (D1147)

#### Scenario: T748 Dice of a damage effect with flags
- **GIVEN** effects with dice and a value in the field for flags, some of them damage
- **WHEN** a Blood test applies them
- **THEN** the caster level adds no dice to damage (D1148), and to the other opcodes it does as in C++

### Requirement: R333 Targets by table
The rows of `splprot.2da` SHALL decide which creatures a spell can affect.

#### Scenario: T734 Rows of the table
- **GIVEN** actors, owners, areas and hours in four games
- **WHEN** a Blood test asks each row of the table
- **THEN** the answers are those of C++
- **AND** evasion asks for the saving throw of reflex (D1014), an effect without a person as owner counts as neutral (D1019), and a target without an area does not end the program (D1016)

### Requirement: R334 Time of an effect
An effect SHALL start, wait, work and end by its timing mode and the time of the game.

#### Scenario: T735 First application
- **GIVEN** effects of each timing mode in BG2 and PST
- **WHEN** a Blood test applies each one
- **THEN** the result, the timing, the duration and the texts are those of C++
- **AND** an effect that must not stack waits without a text (D1006 to D1008)
- **AND** an unknown timing or opcode ends the effect (D1016), and a very long duration does not wrap (D1017)

#### Scenario: T736 Refreshes
- **GIVEN** an actor with a list of effects
- **WHEN** a Blood test refreshes the effects several times while the time goes on, and cleans up
- **THEN** the list and the stats after each refresh are those of C++
- **AND** effects that start again after loading keep their time (D1009)

### Requirement: R335 Kinds of targets
An effect SHALL reach the actors that its kind of target means, and the effects of one block SHALL share one random number.

#### Scenario: T737 Who is reached
- **GIVEN** an area with a party, others and a familiar, and owners that are actors, doors, containers or nobody
- **WHEN** a Blood test applies an effect with each kind of target
- **THEN** who has the effect, its caster, source, place and level are those of C++
- **AND** without a caster, a target or an area nothing happens, and an actor that leaves meanwhile is passed over (D1016)

#### Scenario: T738 A block of effects
- **GIVEN** blocks of effects of which some abort
- **WHEN** a Blood test applies them to a target and to all in a range
- **THEN** the result, the random draws and the effects on each actor are those of C++

### Requirement: R336 Effects of spells
Plain functions SHALL do the work of the service `Effects` for spells, and take back their permanent changes.

#### Scenario: T739 A spell on a target and at a place
- **GIVEN** spells for others and for the caster, and targets that resist or throw them back
- **WHEN** a Blood test applies them through the service
- **THEN** the effects on both, the random draws and the projectiles are those of C++

#### Scenario: T740 Permanent changes are taken back
- **GIVEN** an actor whose fatigue a spell has changed for good
- **WHEN** a Blood test undoes the spell
- **THEN** the change is taken back exactly, also for 0 and for negative numbers (D1004)
- **AND** the effects of the spell in the list end

### Requirement: R337 Effects of things and files
Worn things SHALL give their effects until they are taken off, and an effect SHALL be read from an EFF file.

#### Scenario: T741 Things put on and off
- **GIVEN** an actor and things with effects
- **WHEN** a Blood test puts them on and takes off one of them, then all
- **THEN** the lists and stats are those of C++

#### Scenario: T742 Effects from files and copies
- **GIVEN** EFF files, and an actor who resists everything
- **WHEN** a Blood test loads effects at several levels and applies copies
- **THEN** the effects are those of C++, and a copy always works

### Requirement: R338 Opcodes that call others
The handler of an opcode SHALL be able to cast a spell through the service while the effects of the same actor are refreshed.

#### Scenario: T743 A spell inside of a refresh
- **GIVEN** an actor with an effect that casts a spell as soon as he has a thing
- **WHEN** a Blood test refreshes him without the thing, then with it
- **THEN** the effect waits, then casts once and ends, and the list and the stats after each refresh are those of C++
- **AND** the effects of the spell work in the same refresh
