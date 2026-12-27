# blood-images Specification

## Purpose

Provide palettes, sprites and pixel blending in Blood so the engine can process images without a video driver.

## Requirements

### Requirement: R49 Palettes
The `gemrb.image` package SHALL have palettes of 256 colors with a version that depends only on the colors and equals the one of C++.

#### Scenario: T144 The tests of the C++ palette
- **GIVEN** the 5 tests of `gemrb/tests/core/Test_Palette.cpp`
- **WHEN** they run in Blood under their names
- **THEN** all pass

#### Scenario: T145 Colors and versions equal C++
- **GIVEN** the vectors of palettes: gradients between random colors, copies at random places, and the translucent shadow switched on and off
- **WHEN** a Blood test makes the same palettes
- **THEN** all colors and versions are equal
- **AND** two palettes with equal colors are equal, also if only one is named, and copying colors past the end traps

### Requirement: R50 Sprites
Sprites SHALL hold either indexes with a palette and an optional color key, or RGBA pixels.

#### Scenario: T146 Reading pixels
- **GIVEN** an indexed sprite of 3 by 2 pixels with a color key and an origin that is not 0, and an RGBA sprite with the same colors
- **WHEN** a Blood test reads all pixels and one outside at each side, without mirroring and mirrored in x, in y and in both
- **THEN** the colors are at their mirrored place, the key has alpha 0 and keeps its color, outside is `Color` with all zeros, and `to_rgba` gives the same colors row by row

#### Scenario: T147 Changing the palette and the color key
- **GIVEN** an indexed sprite without a color key, whose palette has a color with alpha 0
- **WHEN** a Blood test sets another palette, then a color key, then removes it
- **THEN** each change shows in the pixels and in `palette().version()`; `has_transparency` is true only with a key; without it `is_transparent` is false, also for the color with alpha 0
- **AND** an RGBA sprite always has transparency, and has no palette, key or indexes

### Requirement: R51 Blending
Tints and blend functions SHALL give the results of C++ for all colors.

#### Scenario: T148 Blend functions equal C++
- **GIVEN** the vectors of the 8 functions for random colors, and for all pairs of the channel values 0, 1, 127, 128, 254 and 255
- **WHEN** a Blood test calls the functions with the same colors
- **THEN** all results are equal, including additions that wrap around

### Requirement: R52 Sprite sheets
A sprite sheet SHALL give parts of one sprite by a key.

#### Scenario: T149 Parts of a sheet
- **GIVEN** a sheet with a sprite of 10 by 10 pixels
- **WHEN** a Blood test adds a part inside, one that sticks out, one outside, and one with a key that is used, and does the same with a sheet whose origin is not 0
- **THEN** the results are the part, the part cut off at the edge, nothing, and nothing with the first part kept
