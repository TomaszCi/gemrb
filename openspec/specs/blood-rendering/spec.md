# blood-rendering Specification

## Purpose

Draw sprites, shapes, fog and lights in memory with the pixels of the C++ renderer, independent of a window.

## Requirements

### Requirement: R133 Blits
A `Surface` SHALL draw sprites and other surfaces with each blit flag as the C++ driver does, within 2 per channel.

#### Scenario: T408 Flags equal C++
- **GIVEN** the vectors of an indexed sprite with a color key and an RGBA sprite with all kinds of alpha, on a background of random colors: no flag, `BLENDED`, `HALFTRANS`, `ADD`, `MOD`, `MUL`, `COLOR_MOD`, `ALPHA_MOD`, and for the indexed sprite `GREY` and `SEPIA`, alone and in the pairs that the engine uses
- **WHEN** a Blood test draws the same sprites
- **THEN** no channel differs by more than 2

#### Scenario: T409 Clipping and mirroring equal C++
- **GIVEN** the vectors of sprites with an origin, mirrored in x, y and both, by the flag and by the sprite, at all edges and outside of a surface, with a clip region
- **WHEN** a Blood test draws them
- **THEN** no channel differs by more than 2, and nothing outside of the clip changes

#### Scenario: T410 Glowing blend modes
- **GIVEN** `SRC`, `DST` and `ONE_MINUS_DST` with an indexed sprite whose first color is not black
- **WHEN** a Blood test draws it
- **THEN** each pixel is the result of `blend_src`, `blend_dst` or `blend_one_minus_dst`, the first color counts as black, and the palette of the sprite is unchanged

#### Scenario: T411 Stencils
- **GIVEN** a stencil surface with its own origin, whose channels have the values 0, 128 and 255
- **WHEN** a Blood test draws a sprite with the stencil flag of each channel, with and without `STENCIL_DITHER`
- **THEN** 0 shows the sprite, 255 hides it, 128 shows it half transparent, or every other pixel with dithering (D137), also with `MOD`, `SRC`, `DST` and `ONE_MINUS_DST`, and pixels outside of the stencil show the sprite

#### Scenario: T412 Surfaces on surfaces
- **GIVEN** a surface with transparent, half transparent and opaque pixels
- **WHEN** a Blood test draws it on another one at a place, scaled to the whole target, and takes a part of the result as a sprite
- **THEN** the pixels are blended at their place, scaling takes the nearest pixel, and the sprite has the same colors

#### Scenario: T413 Unusual blits
- **GIVEN** an empty sprite, an empty surface, a clip outside of the surface, and places near the limits of `i32`
- **WHEN** a Blood test draws them
- **THEN** nothing is drawn, and nothing traps

### Requirement: R134 Shapes
A `Surface` SHALL draw rectangles, points, lines, polygons, circles, ellipses and shaded triangles as the C++ driver does.

#### Scenario: T414 Shapes equal C++
- **GIVEN** the vectors of filled and empty rectangles, points, lines in all directions, polygons with and without filling, circles and ellipses, opaque, `BLENDED`, `HALFTRANS` and `MOD`, partly outside of the clip
- **WHEN** a Blood test draws them
- **THEN** the same pixels change, and no channel differs by more than 2

#### Scenario: T415 Shaded triangles
- **GIVEN** the vectors of triangles as the fog uses them, with a different alpha at each corner
- **WHEN** a Blood test draws them
- **THEN** no channel differs by more than 4, and two triangles that share an edge leave no gap and draw no pixel twice

### Requirement: R135 Fog of war
The fog SHALL cover the cells that C++ covers.

#### Scenario: T416 Fog equals C++
- **GIVEN** the vectors of random masks of explored and visible cells, with small and large fog, and views inside of the map and beyond each edge
- **WHEN** a Blood test asks for the shapes of the fog
- **THEN** the rectangles and triangles, their colors and their order are equal

#### Scenario: T417 Fog on a surface
- **GIVEN** a white surface and a map with one unexplored, one explored and one visible cell far from each other
- **WHEN** a Blood test draws the fog
- **THEN** the middle of the cells is black, half dark and white, and without masks nothing is covered
- **AND** fog with all kinds of edges looks like the same shapes drawn one by one

### Requirement: R136 Lights and frames
Lights, small sprites, the brightness and the frame rate SHALL follow C++.

#### Scenario: T418 Lights equal C++
- **GIVEN** the vectors of lights with sizes from 7 by 5 to 500 by 400, without equal sides and the intensities 0, 128 and 255
- **WHEN** a Blood test makes them
- **THEN** all pixels and origins are equal, and a light of 1200 by 900 never gets brighter from its middle to its edge (D134), nor does one of 200 by 200 (D139), and a light of 1 by 1 has one pixel (D133)

#### Scenario: T419 Scaling down equals C++
- **GIVEN** the vectors of an indexed and an RGBA sprite, scaled down by 1, 2, 3 and 5
- **WHEN** a Blood test scales them
- **THEN** all pixels, sizes and origins are equal, except negative origins (D136), and a ratio above the size gives an empty sprite

#### Scenario: T420 Brightness and contrast
- **GIVEN** a surface with all 256 grey values
- **WHEN** a Blood test sets the brightness and contrast to 0, to 40 and 5, and to -40 and 0
- **THEN** each value is `(v + brightness * 0.0015) * (1 + contrast * 0.05)` of the full range, limited to it, within 1, and 0 changes nothing

#### Scenario: T421 Frame rate
- **GIVEN** limits of 30 frames per second and none, a refresh rate of 60, 20 and unknown, and frames that take 0, 10 and 100 ms
- **WHEN** a Blood test asks how long to wait
- **THEN** the lower limit counts, the wait fills the frame up to it, and a slow frame does not wait
