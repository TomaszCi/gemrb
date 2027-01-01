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
- **AND** an effect without a name can be resisted too (D1148)

#### Scenario: T733 Saving throws
- **GIVEN** actors with bonuses, schools and evasion in four games
- **WHEN** a Blood test applies effects with each kind of saving throw
- **THEN** who is saved and what is halved are those of C++
- **AND** half of a negative amount is negative (D1005), and a school above 26 has no specialists (D1151)

#### Scenario: T745 Half damage without a saving throw
- **GIVEN** damage that is halved after a failed saving throw, and an actor with improved evasion in IWD2
- **WHEN** a Blood test applies it with and without a kind of saving throw
- **THEN** without one the damage is whole (D1145), and after a failed one it is halved as in C++

#### Scenario: T747 A sequencer that is resisted
- **GIVEN** a sequencer of BG2 that can be resisted, and an actor who resists all magic
- **WHEN** a Blood test applies it
- **THEN** it works with the random draws of C++, and no text says that the magic was resisted (D1147)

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
- **AND** without a caster, a target or an area nothing happens, and an actor that leaves the area, the party or the game meanwhile is passed over (D1016)

#### Scenario: T738 A block of effects
- **GIVEN** blocks of effects of which some abort
- **WHEN** a Blood test applies them to a target and to all in a range
- **THEN** the result, the random draws and the effects on each actor are those of C++

### Requirement: R336 Effects of spells
Plain functions SHALL do the work of the service `Effects` for spells, and take back their permanent changes.

#### Scenario: T739 A spell on a target and at a place
- **GIVEN** spells for others and for the caster, also without a caster and with a level below 0, and targets that resist or throw them back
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
- **AND** a spell that refreshes the actor again casts only once (D1150)

### Requirement: R339 Effects with a new timing
An effect whose handler gives it a new timing SHALL live as long as that timing says, unless something else has ended it.

#### Scenario: T748 A stun that begins when a delay is over
- **GIVEN** a stun of the kind that rolls its length, with a delay that ends in a refresh, on actors with few and many hit points
- **WHEN** a Blood test refreshes them until after the rolled end
- **THEN** the effect, its end, the state, the icon and the random draws are those of C++ in each refresh

#### Scenario: T749 An effect that ends while its handler works
- **GIVEN** an effect whose time is over and whose handler refreshes its own target, and a live effect that is ended while its handler works
- **WHEN** a Blood test refreshes the target
- **THEN** the handler runs once
- **AND** an effect that something else has ended stays ended, also if its handler gives it a new timing

### Requirement: R340 Opcodes that change numbers
The opcodes up to 0x70 for stats, abilities, armor, chances to hit, hit points, luck, morale, skills and protections SHALL change an actor as C++ does.

#### Scenario: T750 Plain numbers
- **GIVEN** effects of each opcode for resistances, saving throws, skills and spell failure, with each kind of change, permanent and not
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** each changed stat, the list of effects and the random draws are those of C++
- **AND** a permanent bonus of exceptional strength counts once (D1029)

#### Scenario: T751 Abilities
- **GIVEN** effects on the six abilities in four games, also with dice
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the abilities, their reactions and the random draws are those of C++
- **AND** the strength of a spell in Heart of Winter stops at 18 with its exceptional strength (D1021)
- **AND** in IWD2 only the highest bonus and the lowest malus count (D1022)
- **AND** in PST a charm removes the other effects of its spell only when it starts (D1034)

#### Scenario: T752 Armor class, attacks and chance to hit
- **GIVEN** effects with each kind of armor and each kind of change, on actors with shields and weapons for two hands
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the parts and sums, the attacks and the order in the list are those of C++
- **AND** a percentage of a base below 0 has a sign (D1031)
- **AND** the weapon in use decides about a bonus that needs a free hand (D1039)

#### Scenario: T753 Hit points, luck and morale
- **GIVEN** effects on the highest hit points, luck and morale, on the living, the dead and the frozen
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the stats, the hit points and the random draws are those of C++

#### Scenario: T754 Opcodes that only stay in the list
- **GIVEN** effects whose rule is asked by others, and protections from projectiles, opcodes and spell levels
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** they stay as in C++ and set the same bits
- **AND** a protection from a level below 0 does nothing (D1042)

### Requirement: R341 Opcodes for states and their cures
The opcodes up to 0x70 that set or cure a state SHALL do it with the icons, spell states, actions and numbers of C++, and a permanent state SHALL last until it is cured.

#### Scenario: T755 States
- **GIVEN** actors who are dead, protected or already in the state
- **WHEN** a Blood test applies berserk, invisibility, silence, blindness, feeblemind, deafness, blur and others, and refreshes the actors
- **THEN** the states, icons, numbers and lists are those of C++
- **AND** the length of a blindness in the enhanced editions is rolled once with the right die (D1024)
- **AND** a permanent invisibility or blindness changes no base stat (D1029, D1037)
- **AND** a blur in PST removes the other effects of its spell only when it starts (D1034)

#### Scenario: T756 Charms
- **GIVEN** up to three charms of all kinds by friends, enemies and nobody
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the allegiance, the texts and the list are those of C++
- **AND** a newer charm also works in the refresh in which an older one ends (D1036)

#### Scenario: T757 Haste and slowness
- **GIVEN** effects of haste and slowness on one actor, in any order
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the speed, the attacks, the icons and the list are those of C++
- **AND** permanent ones last until they are cured (D1035, D1038)

#### Scenario: T758 Sleep and panic
- **GIVEN** actors of several races, with and without a caster
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the states, the actions, the sounds and the effects that lay them down are those of C++
- **AND** a sleeper stands up when the sleep ends, in PST too, and not after a sleep without an end (D1040)

#### Scenario: T759 Cures
- **GIVEN** actors with a state in the base, by an effect, and with its icon
- **WHEN** a Blood test applies each cure
- **THEN** the base, the list and the icons are those of C++, and other states stay
- **AND** a petrified one who can join is back in the party in IWD2

#### Scenario: T774 Somebody who joins the party during a loop
- **GIVEN** an effect for all outside of the party whose handler takes one of them into it
- **WHEN** a Blood test applies it
- **THEN** the new member is passed over, as in C++

### Requirement: R342 Opcodes that harm and heal
The opcodes up to 0x70 for damage, death, raising, healing, poison, disease, dispels and turning SHALL act as C++ does, without its defects.

#### Scenario: T760 Damage
- **GIVEN** effects of damage with each kind, by persons, doors and nobody
- **WHEN** a Blood test applies them
- **THEN** the hit points, triggers, draws and events are those of C++, and no effect stays

#### Scenario: T761 Death, healing and raising
- **GIVEN** each kind of death, creatures of a kind that shall die, and raising from another area
- **WHEN** a Blood test applies the effects
- **THEN** the states, the experience, the events and the place are those of C++
- **AND** a creature whose kind is killed after a delay dies in the next refresh
- **AND** raising without a caster leaves the actor in its place (D1153)

#### Scenario: T762 Poison
- **GIVEN** each kind of poison, alone and with others
- **WHEN** a Blood test applies them and refreshes the actor several times, tick by tick
- **THEN** the damage in each tick is that of C++
- **AND** the last second and a poison without an end do not divide by 0 (D1020)
- **AND** of equal poisons one works (D1026)
- **AND** the constitution is back after an envenomed blade (D1029)

#### Scenario: T763 Diseases
- **GIVEN** each kind of disease, alone and with others
- **WHEN** a Blood test applies them and refreshes the actor several times, tick by tick
- **THEN** the abilities and the damage are those of C++
- **AND** of equal diseases one works (D1025)
- **AND** the penalties to the armor class and to hit count (D1027)
- **AND** the icon and the state show in each refresh (D1028)

#### Scenario: T764 Regeneration
- **GIVEN** each kind of regeneration, also on somebody with haste
- **WHEN** a Blood test applies them and refreshes the actor several times, tick by tick
- **THEN** the hit points in each tick are those of C++
- **AND** the icon shows in each refresh (D1028)

#### Scenario: T765 Dispels and turning undead
- **GIVEN** magic weapons, effects of several levels, and undead
- **WHEN** a Blood test dispels and turns them
- **THEN** what ends, the random draws and the events are those of C++
- **AND** a stronger dispeller removes a magic weapon more often (D1023)

### Requirement: R343 Opcodes for looks and persons
The opcodes up to 0x70 for colors, looks, identity, scripts, experience, gold and reputation SHALL change what C++ changes.

#### Scenario: T766 Colors
- **GIVEN** effects of each opcode with a color, with a thing in each hand and none
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the colors and the changes of the figure are those of C++
- **AND** a worn weapon with a glow makes its wearer glow

#### Scenario: T767 Looks and identity
- **GIVEN** effects for transparency, animations, sex, allegiance, alignment, names, portraits, scripts and sparkles
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the actor, the list and the area are those of C++
- **AND** an alignment without its part for law stays (D1041)
- **AND** a script for a slot that does not exist changes nothing (D1044)

#### Scenario: T768 Experience, gold and reputation
- **GIVEN** members and strangers, and changes of each kind
- **WHEN** a Blood test applies them
- **THEN** the stats, the gold and the reputation are those of C++
- **AND** a loss of more reputation than there is gives the lowest one (D1043)

### Requirement: R344 Opcodes for slots, things and summons
The opcodes up to 0x70 for spell slots, things and summoned creatures SHALL act as C++ does, without its defects.

#### Scenario: T769 Spell slots
- **GIVEN** bonus slots by level, by mask and doubled, for both books
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the slots and the memorized spells are those of C++
- **AND** the doubling of one level doubles this level and nothing else (D1032, D1033)
- **AND** if one of two things is taken off, the slots are those that the other one gives

#### Scenario: T770 Things that are made, removed and freed from a curse
- **GIVEN** actors with shields, full backpacks and cursed things
- **WHEN** a Blood test applies the effects and lets their time end
- **THEN** the inventory, the weapon in use, the list and the sounds are those of C++
- **AND** the curse of a named thing goes also with empty slots (D1030)

#### Scenario: T771 Summoned creatures
- **GIVEN** summoners of each side, doors and nobody, with and without an animation and an end
- **WHEN** a Blood test summons creatures and lets them vanish
- **THEN** the creatures, their allegiance, the limit and the events are those of C++

### Requirement: R345 What waited for the first opcodes
Modal states and things that are put on SHALL use the real effects.

#### Scenario: T772 A modal state that ends
- **GIVEN** an actor whose modal spell has changed a stat for good
- **WHEN** a Blood test ends the modal state
- **THEN** the effects of the spell end and the permanent change is taken back exactly (D1004)

#### Scenario: T773 A thing that is put on
- **GIVEN** a thing that changes the constitution, on somebody with a spell state of an effect that has ended
- **WHEN** a Blood test puts it on
- **THEN** the hit points react to the difference from the stats before the thing
- **AND** the old spell state does not count

### Requirement: R346 Opcodes from 0x71 on for numbers, holds and icons
The opcodes 0x71 to 0xe6 for stats, holding, blessings, buttons, icons and level drain SHALL change what C++ changes, without its defects.

#### Scenario: T775 More plain numbers
- **GIVEN** effects that set or change resistances, the casting level, speeds and the least hit points, of each timing
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the stats, the result and the list are those of C++

#### Scenario: T776 Holding, confusion and their cures
- **GIVEN** targets that fit and do not fit, with free action, in a cutscene and dead
- **WHEN** a Blood test holds, confuses, pauses and cures them
- **THEN** the states, icons and the list are those of C++
- **AND** a permanent confusion stays until it is cured (D1045)

#### Scenario: T777 Blessings
- **GIVEN** aid, bless, chants, holy power and luck, up to two of the same kind
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the stats, icons, colors and rolls are those of C++
- **AND** a permanent aid or bless changes the stats once and not in each refresh (D1055)

#### Scenario: T778 Buttons, icons and speed
- **GIVEN** effects that turn off buttons, casting and icons, show icons, set a stance or change the speed
- **WHEN** a Blood test applies them to members and strangers
- **THEN** the stats, icons and events are those of C++
- **AND** in IWD2 disabled casting of mages stops mages and that of clerics stops clerics (D1050)
- **AND** a button from 16 on does nothing (D1163)

#### Scenario: T779 Level drain
- **GIVEN** targets with few and many hit points and skills, and a drain of several levels
- **WHEN** a Blood test drains and cures them
- **THEN** hit points, saving throws and lore are those of C++
- **AND** hitting becomes harder in all games (D1056)
- **AND** no skill falls below 0 (D1066), and a permanent drain counts once (D1055)

### Requirement: R347 Opcodes for protections and pictures on a person
The opcodes 0x71 to 0xe6 for immunities, bounces, overlays, images, skins and the dispelling of schools SHALL protect as in C++, without its defects.

#### Scenario: T780 Bounces, immunities and weapons
- **GIVEN** each bounce and protection, with and without a counter, and weapons with different flags
- **WHEN** a Blood test sends spells and weapons at their target
- **THEN** what gets through, the counters and the sounds are those of C++
- **AND** several bounces work beside each other (D1049), and a protection that counts sets only its own bit (D1164)
- **AND** the protections from weapons with and without chosen flags work in each refresh (D1047, D1057)

#### Scenario: T781 Overlays
- **GIVEN** sanctuary, entanglement, globes, web and grease on targets with and without free action
- **WHEN** a Blood test applies them, refreshes the actor and cures the sanctuary
- **THEN** the stats, spell states, colors and pictures are those of C++
- **AND** a sanctuary and its cure leave the overlays of other effects (D1064)

#### Scenario: T782 Mirror images and stone skins
- **GIVEN** mages of different levels, a second spell of the same kind, and hits in between
- **WHEN** a Blood test applies the effects and refreshes the actor several times
- **THEN** the images, skins, the sound at the end and the list are those of C++
- **AND** the dice of a stone skin are rolled once (D1048)

#### Scenario: T783 Dispelling by school and revealing
- **GIVEN** a list with effects of several spells, schools, types and levels, and persons of each alignment
- **WHEN** a Blood test dispels by school or type, one spell or all, and reveals magic, alignments and the map
- **THEN** the list, texts, colors and the explored map are those of C++
- **AND** an unknown kind of detecting an alignment does nothing (D1051)

### Requirement: R348 Opcodes for things and bodies
The opcodes 0x71 to 0xe6 that make, put on or take a thing, change a shape, remove somebody or apply another effect SHALL act once as C++ does, also if they refresh their own target.

#### Scenario: T784 Things that are put on, made and removed
- **GIVEN** worn and carried things, full backpacks, familiars, and effects with and without a delay
- **WHEN** a Blood test applies the effects and lets their time end
- **THEN** the inventory, the weapon in use, the list and the texts are those of C++
- **AND** only a name that exists is chosen (D1052)
- **AND** an effect with a delay puts a thing on once (D1058) and removes things once (D1059)
- **AND** a familiar without a first member gets nothing, and nothing fails (D1068)

#### Scenario: T785 Polymorph
- **GIVEN** creatures whose shape a target takes, as a whole or only their look
- **WHEN** a Blood test applies the effects, one after the other and with a delay
- **THEN** the stats, buttons and the list are those of C++
- **AND** a polymorph with a delay stays (D1060)
- **AND** the look alone works in IWD2 (D1054)

#### Scenario: T786 Power words, stone, prison and maze
- **GIVEN** targets above and below the limit of each power word, members, strangers and familiars
- **WHEN** a Blood test applies the effects and refreshes the actor several times
- **THEN** who dies, sleeps, is stunned or leaves the party, and until when, is as in C++
- **AND** an imprisonment tells of a death once (D1063)
- **AND** the stun of a power word keeps its rolled end (D1162), and the maze rolls the dice of its table (D1166)

#### Scenario: T787 Effects that apply a file or a spell
- **GIVEN** effects whose file has another effect, and effects that wait for a type of thing
- **WHEN** a Blood test applies them with each timing and refreshes the actor several times
- **THEN** the list, rolls and stats are those of C++
- **AND** an inner effect or a spell that refreshes the target works once (D1061, D1062)

#### Scenario: T788 Who is replaced, removed and made visible
- **GIVEN** creatures of a file that exists and of one that does not, and somebody who is invisible
- **WHEN** a Blood test replaces, removes and uncovers them
- **THEN** who is in the area and in the party is as in C++

### Requirement: R349 Opcodes for places, pictures and sounds
The opcodes 0x71 to 0xe6 that move somebody, open locks, find traps, or show and play something SHALL act as C++ does, without its defects.

#### Scenario: T789 Dimension doors and random teleports
- **GIVEN** an owner who is a person, a door or the target, and free and blocked places
- **WHEN** a Blood test moves the target by each kind
- **THEN** the places, directions and rolls are those of C++
- **AND** an unknown kind moves nobody (D1069), and without an area nothing happens (D1068)

#### Scenario: T790 Moving to another area
- **GIVEN** members, strangers and somebody outside of each area
- **WHEN** a Blood test moves them with each timing and refreshes them
- **THEN** the area, the place and the list are those of C++

#### Scenario: T791 Locks, traps and illusions
- **GIVEN** doors, containers and regions with locks and traps, and persons with illusions
- **WHEN** a Blood test opens and searches them
- **THEN** what is open and found, the rolls and texts are those of C++
- **AND** each illusion has one text, and those of the power 9 end too (D1065)
- **AND** without an area nothing is found (D1053)

#### Scenario: T792 Glows, hits and pictures
- **GIVEN** glows, spell hits, visual effects and damage pictures that exist and not, with and without an end
- **WHEN** a Blood test applies them and refreshes the actor several times
- **THEN** the pictures, their places and times, and the sounds are those of C++
- **AND** the picture of a hit does not stay for later glows (D1046)
- **AND** a damage picture that does not exist shows nothing (D1165)

#### Scenario: T793 Sounds, films and texts
- **GIVEN** sounds, films and texts by number and from lists, with and without a protection
- **WHEN** a Blood test applies them
- **THEN** the events and rolls are those of C++

### Requirement: R350 Opcodes that cast, teach and summon
The opcodes 0x71 to 0xe6 that cast, teach or take a spell, or bring monsters and familiars SHALL act as C++ does, without its defects.

#### Scenario: T794 Spells that an effect casts
- **GIVEN** living and dead owners, targets, doors and places, and a cast that is running
- **WHEN** a Blood test casts by each kind
- **THEN** the actions, projectiles and the running cast are those of C++
- **AND** an effect with a delay casts once (D1061)
- **AND** without an owner or a target nothing happens (D1068)

#### Scenario: T795 Spells that are learned and forgotten
- **GIVEN** books with known and memorized spells
- **WHEN** a Blood test teaches, adds and removes spells
- **THEN** the books, texts and the experience are those of C++, except for specialists (D1152)

#### Scenario: T796 Lists of spells, identifying and variables
- **GIVEN** a list of spells, a member and a stranger, and the name of a variable
- **WHEN** a Blood test applies the effects
- **THEN** the offered spells, the events and the variables are those of C++

#### Scenario: T797 Summoned monsters
- **GIVEN** each kind of monster summoning, and creatures with more and less experience than its level
- **WHEN** a Blood test summons them
- **THEN** the creatures, their side, number and end are those of C++

#### Scenario: T798 Familiars
- **GIVEN** a protagonist of each alignment, both expansions, and a familiar that dies
- **WHEN** a Blood test finds a familiar, refreshes it, upgrades it and lets it die
- **THEN** the familiar, its effects and the harm to the first member are those of C++
- **AND** the game knows whose familiar it is (D1067)
- **AND** an owner that is no person ends nothing (D1068), and without an area there is no familiar, as in C++

### Requirement: R351 What earlier stages left to the opcodes from 0x71 on
What the reviews of earlier stages left without a test SHALL have one.

#### Scenario: T799 What the second review of stage 2 left
- **GIVEN** two waiting effects that do not stack and refresh their target, a worn thing with a delayed end, a shield beside a delayed weapon for two hands, and two equal poisons and diseases
- **WHEN** a Blood test refreshes the actor until all have worked
- **THEN** each of the two effects works once, one after the other
- **AND** one thing goes, and the number of attacks is that of the weapon in use (D1161)
- **AND** the shield refuses the weapon, and nothing is left of the effect
- **AND** of two equal poisons or diseases the last one works (D1025, D1026)

#### Scenario: T800 Casts of wild mages, overlays and figures of several parts
- **GIVEN** the cases of D989, D991 and D994 that no test reached
- **WHEN** a Blood test runs them
- **THEN** each difference from C++ shows as it is described

### Requirement: R352 Effects that depend on the one before them
An effect SHALL find the world as the effects before it have left it.

#### Scenario: T801 The place of a target that was moved
- **GIVEN** a spell that moves its target and then shows a picture at its place
- **WHEN** a Blood test applies it in each way that effects are applied
- **THEN** the picture is at the new place for an effect on all in range, of a worn thing and of a list without a place
- **AND** it is at the old place for a spell that is applied, a projectile that hits and a list with a place, as in C++
- **AND** an effect with a place of its own keeps it

#### Scenario: T802 A creature whose effects teach it a spell
- **GIVEN** a creature file with an effect that teaches a spell and with a book of its own
- **WHEN** a Blood test loads it
- **THEN** the creature knows the spells of its book and the one of the effect, as in C++
- **AND** in IWD2 a spell that the book has already is not known twice, and a new innate spell keeps its slot

#### Scenario: T803 A member who loses a worn critical thing on leaving the party
- **GIVEN** a game that makes critical things sellable, and a member who wears one with an effect
- **WHEN** a Blood test petrifies, imprisons or replaces the member by an effect with a delay, and refreshes them after it
- **THEN** the effect works once (D1171): one death is told, and one creature comes

### Requirement: R353 What the second review of stage 3 left
What the second review of stage 3 left without a test SHALL have one.

#### Scenario: T804 Ammunition of before, markers of members, protections at 0 and a move without an area
- **GIVEN** somebody who puts on arrows and then a dagger, a familiar that one member marks and another has summoned, a bounce and a protection that count a spell down to 0, and somebody without an area
- **WHEN** a Blood test applies the effect for each of them
- **THEN** in BG2 the type of the arrows does not count (D1170)
- **AND** the owner of the familiar is the caster (D1067)
- **AND** the bounce and the protection end with their sound, and the spell that gives one stops at its own protection
- **AND** a dimension door leaves the place of somebody without an area as it is (D1068)

### Requirement: R354 Numbers, states and things of the last opcodes
The opcodes from 0xe7 on SHALL change stats, states and the use of things as in C++, except for the listed differences.

#### Scenario: T805 The last plain numbers
- **GIVEN** each opcode that changes a stat, sets a stat or names a song or a spell for a backstab, and critical hits for a kind of weapon
- **WHEN** a Blood test applies them with each kind of change, with and without a delay, and refreshes the target
- **THEN** the stats, the song, the list and the results are those of C++
- **AND** a bonus for a kind of weapon stays while another one is in use, adds nothing then, and works again from the next refresh on when its weapon is back (D1180)

#### Scenario: T806 Concealment, a bonus to hit and a dodge
- **GIVEN** concealments of 0 to 100 percent on both sides of a blow, a bonus to hit that lasts for good, and dodges with their special bits
- **WHEN** a Blood test applies them, refreshes the actors and lets one attack
- **THEN** the chance to miss is the percentage itself, at most 100, in the opcode and in the attack (D1077)
- **AND** the bonus to hit stays in each refresh (D1078)
- **AND** the special bits of a dodge stay when its number changes (D1079), and go when their effect ends (D1080)

#### Scenario: T807 Skins, states, eyes and stats by their number
- **GIVEN** the stone skin of a golem, states by their number, the seven eyes, the check of a modal state, and stats from 0 to 401
- **WHEN** a Blood test applies them to the living and the dead
- **THEN** stats, states, icons, spells, sounds and the opcode that takes over are those of C++

#### Scenario: T808 Things that only some may use
- **GIVEN** effects that permit or forbid a thing by allegiance, race, class, name or script name
- **WHEN** a Blood test applies them, changes the actor and refreshes
- **THEN** who may use the thing is as in C++
- **AND** it follows the actor in each refresh (D1082)

### Requirement: R355 Contingencies and sequencers
Spells that wait for a condition or an order SHALL be cast once for each time that it holds.

#### Scenario: T809 Casts on a condition
- **GIVEN** an effect with each condition and each aim, hit points, enemies and friends at several distances
- **WHEN** a Blood test refreshes the target at the beginning of a round and at other ticks
- **THEN** the casts, icons, used spells and messages are those of C++
- **AND** the conditions for a death and a turning hold too, with the same limit of half a second (D1071)
- **AND** the distance of an enemy is that of the nearest one whom the target sees (D1072, D1091)
- **AND** the range of an answer to a hit is in feet (D1173), and hit points below 0 count as low ones (D1174)

#### Scenario: T810 A cast that refreshes its target
- **GIVEN** a contingency and a fire shield whose spell refreshes the one who casts it
- **WHEN** a Blood test lets their condition hold
- **THEN** each spell of the effect itself is cast once, the contingency ends and the shield stays (D1093)

#### Scenario: T811 Sequencers
- **GIVEN** a member and a stranger, and a sequencer with one to three spells
- **WHEN** a Blood test asks for a sequencer, stores it and activates it
- **THEN** the events, messages, used spells and casts are those of C++
- **AND** a spell that refreshes its caster does not start the sequencer again (D1172)

#### Scenario: T812 An inner effect that ends the outer one
- **GIVEN** an ApplyEffect in the list whose file removes all effects of this opcode, and one whose file refreshes the target
- **WHEN** a Blood test refreshes the target
- **THEN** the first one has ended, as in C++
- **AND** the second one works once in each refresh and stays in the list (D1062)

### Requirement: R356 Copies, life, lost things and spells given back
Images SHALL follow their master, and things, hit points and used spells SHALL change as in C++, except for the listed differences.

#### Scenario: T813 Projected images
- **GIVEN** a caster with things, a book and effects, and each kind of image
- **WHEN** a Blood test makes the image
- **THEN** its stats, things, book, script, spell and end are those of C++
- **AND** its effects are those of the caster with the same numbers and times, they do not reach the party, and an image with a delay is made once, also if another one waits or if it comes from an inner effect, and a repetition makes one each time (D1094)

#### Scenario: T814 Images and their masters
- **GIVEN** a master with an image of each kind
- **WHEN** a Blood test refreshes both, interrupts a cast of the master, or lets one of them die
- **THEN** the master is invisible or held, and the image vanishes, as in C++

#### Scenario: T815 Things that fall, last for days or lose their charges
- **GIVEN** worn and carried things, cursed ones, and things with charges
- **WHEN** a Blood test lets them fall, makes things for some days and drains charges
- **THEN** what is carried and what lies there is as in C++
- **AND** an effect with a delay lets one weapon fall (D1175)
- **AND** a thing for some days breaks at its hour (D1076), and a familiar without a first member gets nothing (D1087)

#### Scenario: T816 Raising all, swapping hit points and disintegrating
- **GIVEN** a party in two areas with living and dead members, and two actors with other hit points
- **WHEN** a Blood test raises the party, swaps the hit points and disintegrates who fits and who does not
- **THEN** places, states, hit points and the death in the next refresh are those of C++
- **AND** without an owner the members are raised where they are, and nothing ends (D1176)

#### Scenario: T817 Spells used up and given back
- **GIVEN** books with used spells of several levels
- **WHEN** a Blood test uses up spells, gives them back by an effect, by a spell trap and by a rest of less than 8 hours
- **THEN** an effect gives back one spell, of the highest used level up to its own (D1089), of the books that its kind names (D1088, D1090)
- **AND** a short rest gives back spells of 10 levels for each hour, the lowest level first and wizard before priest
- **AND** a magical rest gives back all, as in C++

### Requirement: R357 Effects that end, change and cast others
Effects SHALL find, end and change other effects as in C++, and an effect that applies another one SHALL do so once in each refresh.

#### Scenario: T818 Effects that end others
- **GIVEN** somebody with effects that share an opcode, a parameter, a resource or a source
- **WHEN** a Blood test applies each cure and removal
- **THEN** the effects that end, and the states and icons that go, are those of C++

#### Scenario: T819 Effects that repeat and curse
- **GIVEN** files with an effect, and each kind of repetition
- **WHEN** a Blood test refreshes the target for some rounds
- **THEN** how often the inner effect works is as in C++
- **AND** an inner effect that refreshes the target is applied once (D1175)

#### Scenario: T820 Slow poison
- **GIVEN** each kind of poison, and a wound
- **WHEN** a Blood test slows it and runs its whole time
- **THEN** each kind that hurts by its frequency does less damage and ends when it would have ended (D1086)
- **AND** a percentage that is small still comes to its sum, only later, and a snake bite and an envenomed blade stay as they are

#### Scenario: T821 Static charge
- **GIVEN** a charge with and without a spell, with a neighbour and without
- **WHEN** a Blood test lets it strike until it is used up
- **THEN** the times, texts and damage are those of C++
- **AND** nobody in the area ends nothing (D1084), the flags of its saving throw reach the blow (D1092), and a victim that strikes back does not start the charge again (D1175)

#### Scenario: T822 Spells and creatures from lists
- **GIVEN** lists of effects, wishes, a protection from a spell with its text, and tables of monsters
- **WHEN** a Blood test applies them to targets that fit and that do not
- **THEN** spells, texts, creatures and results are those of C++
- **AND** a wish is a row that fits the wisdom, or none (D1081), and without the table no monster comes (D1083)

### Requirement: R358 The area and the game
Effects SHALL change the area, its projectiles and pictures, the map, the weather, the time and the variables as in C++, except for the listed differences.

#### Scenario: T823 Traps, notes, far sight and tracks
- **GIVEN** a thief with several skills, traps in the area, enemies, notes, and areas that are hard to track in
- **WHEN** a Blood test sets traps, writes and removes notes, looks far away and looks for tracks
- **THEN** texts, traps, notes, explored places, events and random draws are those of C++
- **AND** an enemy counts if each of the two sees the other (D1091), and a trap that waited is set once (D1175)
- **AND** a trap that comes from a spell of the thief is set where he stands, and the other effects of the spell reach him
- **AND** in the second edition more skill makes tracking better (D1085)

#### Scenario: T824 Projectiles and animations of an area
- **GIVEN** several projectiles in the air, and animations of the area
- **WHEN** a Blood test removes projectiles, shows hits and changes animations
- **THEN** projectiles, pictures and the list of the target are those of C++
- **AND** each projectile of the area that fits is removed (D1070), and a missing owner ends nothing (D1176)
- **AND** a projectile that removes its own number has no effects for its further targets, and is gone or burns down as in C++

#### Scenario: T825 Pushing and jumping
- **GIVEN** creatures of several sizes, a wind in each direction, and enemies near and far
- **WHEN** a Blood test refreshes them for some ticks, and lets one jump to an enemy
- **THEN** places, colors and random draws are those of C++
- **AND** without a living enemy whom he sees nobody jumps and nothing is drawn (D1179)

#### Scenario: T826 Time, weather, shaking, cutscenes, variables and texts
- **GIVEN** a game with variables, a party and a list of texts
- **WHEN** a Blood test stops the time, changes the weather, shakes the screen, begins a cutscene, sets and adds to variables and shows texts over a head
- **THEN** the state of the game, its events and the action of the cutscene are those of C++
- **AND** long names of variables are whole, and a part with fewer than 8 letters ends them (D1073, D1074)
- **AND** a spoken line over the head uses the channel and the place of any other one
- **AND** a shaking without an end lasts one round (D1075)
