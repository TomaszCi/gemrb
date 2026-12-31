## MODIFIED Requirements

### Requirement: R252 State and skills
Actors SHALL keep modal states, skills, levels and stances as in C++.

#### Scenario: T604 Modal states and skills
- **GIVEN** actors with all skills, in light and shadow, seen and unseen
- **WHEN** a Blood test starts and stops each modal state, hides, turns undead, uses magic devices and checks the skills for several rounds
- **THEN** the states, results, events and random draws are those of C++

#### Scenario: T605 Learning and levels
- **GIVEN** characters below and above the experience for a level
- **WHEN** a Blood test adds experience, changes levels, kits, feats and class abilities, and learns spells with each flag
- **THEN** levels, stats, abilities, reasons for a refusal and experience are those of C++, but a specialist learns the spells of his own school better and all others worse (D1152)

#### Scenario: T606 Stances, sounds and size
- **GIVEN** actors with several animations, sound sets as folder, table and INI, and armor
- **WHEN** a Blood test changes stances, walks, is hit, is selected and speaks
- **THEN** the stance, frames, region for drawing, name of each sound and its channel, and time until the next one are those of C++

### Requirement: R313 Learning and quick slots
Learning SHALL give the spells, reasons, messages and experience of C++, and quick slots and buttons SHALL follow the inventory and the class.

#### Scenario: T696 Learning with experience
- **GIVEN** characters who know a spell, are specialists, have a low intelligence or gain class abilities, and locks, traps and dreams
- **WHEN** a Blood test teaches spells with each flag, adds and removes abilities, opens locks, disarms traps and lets the protagonist dream
- **THEN** the result, the book, the messages, the experience of each member and the random draws are those of C++, but for D934
- **AND** a specialist learns the spells of his own school better and all others worse (D1152), and a school above 26 has no specialists (D1151)

#### Scenario: T697 Quick slots, buttons and feats
- **GIVEN** members of each class with two to four weapons and quick items
- **WHEN** a Blood test puts things into the slots and takes them out, changes the class and sets feats below and above their limits
- **THEN** quick slots with their abilities, buttons, feats, stats and the number of refreshes are those of C++, but for D930
