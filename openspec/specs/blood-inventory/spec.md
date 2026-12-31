# blood-inventory Specification

## Purpose

Hold, equip, trade and use up items, and keep the spell books of actors as C++ does.

## Requirements

### Requirement: R253 Inventory
An inventory SHALL place, stack, equip and remove items by the rules of the game.

#### Scenario: T607 Slots
- **GIVEN** the slot tables of each game, and items of all types, stacked, cursed, two-handed, usable once or expired
- **WHEN** a Blood test adds, merges, splits, moves, equips, removes, breaks, drops, charges and depletes them in 2000 random steps
- **THEN** after each step the slots, counts, charges, flags, weight, equipped weapon with its header, reasons for a refusal and the list of effects to add or remove are those of C++
- **AND** no item is lost or doubled, except where C++ destroys it

### Requirement: R254 Items and stores
Items and stores SHALL give the values and choices of C++.

#### Scenario: T608 Items
- **GIVEN** the items of the demo game and of `gemrb/tests/resources/formats`
- **WHEN** a Blood test asks for headers, charges, damage, casting distance, projectile, block of effects, usability for all classes, kits, races and alignments, and what was missing in WS-06: proficiencies, `ZZ*` weapons, tooltips and exclusions
- **THEN** the answers are those of C++

#### Scenario: T609 Stores
- **GIVEN** the stores of `gemrb/tests/resources/formats`, and a layer of `Scripts` that answers their triggers
- **WHEN** a Blood test sells, buys, steals, recharges and identifies items, and fills a bag
- **THEN** the stock, its order, the accepted actions, numbers of items and capacity are those of C++, and an item without a name in a store of IWD2 is left out

### Requirement: R290 Equipment in the world
Creatures, areas, rests and the party SHALL treat items by the rules of the inventory.

#### Scenario: T660 Equipment of creatures
- **GIVEN** creature files with random treasure, gold, broken numbers of the equipped weapon, bows, arrows, two weapons and a magic weapon
- **WHEN** a Blood test loads them and lets them enter their first area
- **THEN** the items, the equipped slot with its header, the quick weapons, the figure, the listed effects and the random draws are those of C++

#### Scenario: T661 Equipment in the stats
- **GIVEN** actors with armor, a shield, one or two weapons, proficiencies and feats
- **WHEN** a Blood test refreshes them and asks for their attacks and their armor class
- **THEN** the number of attacks, the bonus of the attack with its step, and the limited bonuses to the armor class are those of C++

#### Scenario: T662 Items while the world goes on
- **GIVEN** a party with items that recharge, expire, are critical or lie in bags, containers with items in the file of their area, and piles on the ground
- **WHEN** a Blood test rests, lets time go by, sends a member away, opens locks with keys in bags, loads the area and gathers the piles
- **THEN** the items, charges, bags, piles and messages are those of C++

#### Scenario: T663 Charges and refusals
- **GIVEN** items with each kind of depletion, and effects that forbid an item or its type
- **WHEN** a Blood test charges them in an actor's hand, asks for the item of a quick slot, and asks why the actor cannot use an item
- **THEN** the charges, broken items, sounds, stances, texts and answers are those of C++

### Requirement: R255 Spells
Spell books SHALL learn, memorize and use spells by the rules of the game.

#### Scenario: T610 Spell books
- **GIVEN** books of all types of each game
- **WHEN** a Blood test learns, memorizes, casts, removes and recharges spells, and gives bonus spells, in 2000 random steps
- **THEN** the pages, numbers, order, memorized spells and the list for the action bar are those of C++ after each step

#### Scenario: T611 Spells
- **GIVEN** the spells of `gemrb/tests/resources/formats` with the tables of each game
- **WHEN** a Blood test asks for the header of each caster level, casting time and distance, projectile, block of effects, casting glow and sounds, `splspec.2da` and names of IWD2 spells
- **THEN** the answers are those of C++, but for D953 and D955

### Requirement: R302 Rules of spell books beyond the random steps
Spell books SHALL follow C++ also for sorcerers, copies, lookups by number, lists of the player's choice and bonus slots that end.

#### Scenario: T670 Sorcerers, copies and lists
- **GIVEN** books in bg2, how and iwd2, of which some need no memorizing
- **WHEN** a Blood test casts and recharges spells of such a book, copies a book with spells that `splspec.2da` does not let copy, removes spells by their number, charges, uses up and counts spells by name and book, and makes a list of chosen spells
- **THEN** the pages, the answers and the list for the action bar are those of C++, but for D900, D901, D903 to D906 and D908

#### Scenario: T671 Bonus slots that end
- **GIVEN** an actor with memorized spells in bonus slots that an item gives, with each kind of the effects for wizard and priest slots
- **WHEN** the effects of the item end, also because it is taken off, dropped or destroyed, breaks, cannot be used any more, or its time is over during a rest
- **THEN** the memorized spells that are left are those of C++, but for D902 and D907: a level without bonus slots loses nothing, and each other one keeps the spells that have a slot after the effects are undone from the last to the first, where doubled slots are halved without the bonus for the ability, and a book that needs no memorizing keeps so many copies of each spell

### Requirement: R303 Effects of a spell
The block of effects of a spell SHALL have the durations, targets, flags and bonuses of C++, but for the differences D950, D951, D956 and D957.

#### Scenario: T672 Block of effects
- **GIVEN** spells with a duration by level, with effects for the caster and with hostile ones, and casters with changed durations and spell focus, in bg2, pst and iwd2
- **WHEN** a Blood test asks for the block of a header and for the block of the spell itself
- **THEN** the effects for the projectile and those that go to the caster at once are those of C++, but for D950, D951, D956 and D957

#### Scenario: T673 Level and distance of a caster
- **GIVEN** casters of each class, a wild mage, and spells for the dead, in the games with their own rules of sight
- **WHEN** a Blood test asks for the level, the distance and the time of a cast
- **THEN** the answers, the random draws and the messages are those of C++, but for D951, D952 and D954
