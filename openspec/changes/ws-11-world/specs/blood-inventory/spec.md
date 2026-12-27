## ADDED Requirements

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

### Requirement: R255 Spells
Spell books SHALL learn, memorize and use spells by the rules of the game.

#### Scenario: T610 Spell books
- **GIVEN** books of all types of each game
- **WHEN** a Blood test learns, memorizes, casts, removes and recharges spells, and gives bonus spells, in 2000 random steps
- **THEN** the pages, numbers, order, memorized spells and the list for the action bar are those of C++ after each step

#### Scenario: T611 Spells
- **GIVEN** the spells of `gemrb/tests/resources/formats` with the tables of each game
- **WHEN** a Blood test asks for the header of each caster level, casting time and distance, projectile, block of effects, casting glow and sounds, `splspec.2da` and names of IWD2 spells
- **THEN** the answers are those of C++
