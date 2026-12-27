# blood-animations Specification

## Purpose

Decode BAM frames and cycles and reproduce engine playback timing and mirroring in Blood.

## Requirements

### Requirement: R61 Reading BAM
The `gemrb.image` package SHALL read BAM V1, compressed or not, and BAM V2, which takes its pixels from PVRZ files.

#### Scenario: T168 BAM files equal C++
- **GIVEN** the vectors of every BAM in `demo/` and of the fixtures: V1 with frames with and without RLE, a transparent run that ends behind the frame, a color key that is not 0 and alpha values in the palette, and V2 with frames of two blocks from two pages
- **WHEN** a Blood test reads the same files, with the pages from a layer of `Resources`
- **THEN** the number of frames and cycles, all sprites with their origins, and the frame numbers of all cycles are equal

#### Scenario: T169 Damaged BAM files
- **GIVEN** a fixture of each version, and the files of `gemrb/tests/minimal/data`
- **WHEN** a Blood test cuts them at every length, lets a frame number point outside of the frames, moves a block of V2 out of its frame, and removes a page
- **THEN** a file whose header, tables or palette are cut off, and one with a block outside, are refused with `BadImage`; frames whose own data is cut off are missing and the others are right; without the page the block is transparent and it is logged; nothing traps

### Requirement: R62 Cycles
Frames SHALL be found by their number and by their position in a cycle.

#### Scenario: T170 Frames of cycles
- **GIVEN** a BAM with 3 frames and the cycles `2 0 2`, one that is empty, and one with the frame number 9
- **WHEN** a Blood test asks for each position, one past each end, cycles that do not exist, and an animation of each cycle
- **THEN** the results are the frames of the lookup table or nothing, the empty and the missing cycles give no animation, and the animation of the last one has a missing frame (D51)

### Requirement: R63 Playing animations
Animations SHALL choose the frames that C++ chooses for the same clock and random numbers.

#### Scenario: T171 Playback equals C++
- **GIVEN** the vectors of random animations: 1 to 12 frames, rates of 5, 15 and 30, with and without `once`, `reversed` and `pausable`, and 100 steps with clocks that advance by 0 to 500 ms, frozen for some of them, with calls of `next_frame`, `last_frame` and `set_frame`
- **WHEN** a Blood test plays the same steps, with a generator of the same seed
- **THEN** the first frame, the frame of each step, `end_reached` and `is_active` are equal

#### Scenario: T172 Areas and mirroring equal C++
- **GIVEN** the vectors of animations with random bounds, some of them without a frame, mirrored in x, in y, in both and twice, and joined with the area of another
- **WHEN** a Blood test does the same
- **THEN** the areas, the bounds and the directions of all frames are equal, and mirroring does not change the sprites of the `Bam`, also for true color sprites (D55)

#### Scenario: T173 Synchronized animations
- **GIVEN** a master with 7 frames, a second animation with 3, and an inactive one
- **WHEN** a Blood test advances the master by 5 frames, and asks the others for their synchronized frame twice
- **THEN** the second one first gives its old frame and then frame 2, takes over the end and the pause of the master, and the inactive one gives nothing and logs it, also for `next_frame` and `last_frame`

#### Scenario: T174 Unusual rates and long pauses
- **GIVEN** animations with the rates 0 and 5000, and one with 7 frames that is not drawn for 70000 frames (D53, D54)
- **WHEN** a Blood test plays them
- **THEN** the first stays at its frame, the second advances one frame per millisecond, and the third continues at the frame for that time; an animation at its end whose `once` is switched off clears `end_reached` when it starts again; an animation without frames cannot be made

### Requirement: R64 Images equal the C++ code
For every valid input outside of D42 to D59, the package SHALL give the results of the C++ importers.

#### Scenario: T175 Vectors of images come from the C++ code
- **GIVEN** a build without `USE_BLOOD`
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `images.txt`, `animations.txt` and `known_differences_images.txt` are identical to the committed files

#### Scenario: T176 Known differences are confirmed
- **GIVEN** `known_differences_images.txt`, which holds the C++ results for the fixtures of D43, D44, D48, the crash of D49 and the jump of D54
- **WHEN** a Blood test reads the same fixtures
- **THEN** each result of Blood differs from the one of C++ and is the one that `make.py` or the scenario above expects
- **AND** D42, D45 to D47 and D50 to D53 and D55 have no row, because C++ has no defined result, and neither have D56 to D59, because Blood refuses these files on purpose
