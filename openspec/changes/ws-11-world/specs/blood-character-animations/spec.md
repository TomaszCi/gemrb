## ADDED Requirements

### Requirement: R256 Animations of characters
An animation of a character SHALL give the same files, cycles, parts and palettes as C++.

#### Scenario: T612 Ported tests
- **GIVEN** `with_demo_game`
- **WHEN** the ported tests run: `CharAnimationsTest.GearPartsUseTheirOwnColorBytes`, `CharAnimationsTest.GearColorModsChangeTheirOwnPart`, `CharAnimationsTest.GearColorModPulseUpdatesItsOwnPart`
- **THEN** all of their assertions hold

#### Scenario: T613 Files of all animations
- **GIVEN** `avatars.2da` of each game
- **WHEN** a Blood test asks for each animation id, stance, orientation, armor level and weapon type
- **THEN** the file names, cycles, mirrored directions, order of the parts, shadow, circle size, flags, blood color and walking sounds have the hashes of C++
- **AND** an unknown id is logged and gives no animation

#### Scenario: T614 Palettes
- **GIVEN** colors and color changes of each type, place and speed
- **WHEN** a Blood test sets up the palettes and advances the time
- **THEN** every color is that of C++

### Requirement: R257 Scripted animations
Scripted animations SHALL run through their phases with the frames, places and sounds of C++.

#### Scenario: T615 Phases of a scripted animation
- **GIVEN** scripted animations made from BAM and VVC files with all flags, delays, durations and twins
- **WHEN** a Blood test advances them until they end
- **THEN** the phase, frame, place, fading, palette and events are those of C++ in every step
