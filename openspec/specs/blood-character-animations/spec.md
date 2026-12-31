# blood-character-animations Specification

## Purpose

Choose the pictures of characters, creatures and scripted animations as C++ does.

## Requirements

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

### Requirement: R280 Drawn actors
An actor SHALL give the box, the parts, the places, the flags and the tint with which C++ draws it, without drawing pixels.

#### Scenario: T650 Parts and boxes of a drawn actor
- **GIVEN** actors with each combination of mirror images, blur, translucency, elevation and scripted animations before and behind them
- **WHEN** a Blood test advances their animations and asks for what is drawn
- **THEN** the parts come in the order of C++ with its places, flags and tint, and the box holds all of them
- **AND** an actor who is invisible, removed or outside of the viewport gives no parts
- **AND** a change of equipment leaves the old pictures until the next update
- **AND** the circle with its size and colors, the reticle, the warmth of the body in the dark and the pulsing colors are those of C++
- **AND** a step gives the sound of the avatar or of the ground, with the actor whose step it is

#### Scenario: T651 Ankhegs below the ground
- **GIVEN** an actor whose animation has two pieces
- **WHEN** it starts and ends a walk
- **THEN** it takes the stance that hides or emerges, waits 15 ticks, and has no circle while it walks below the ground

#### Scenario: T652 Paper dolls
- **GIVEN** colors and an animation with a paper doll
- **WHEN** a Blood test asks for its picture
- **THEN** it gives the two sprites and the palette of C++, and nothing if the file is missing
