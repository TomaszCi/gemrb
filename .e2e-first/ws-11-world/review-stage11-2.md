# Review 2 of WS-11 stage 11 (last round)

Counts: 0 critical, 0 important, 6 minor (1 impl, 1 test with 5 gaps, 4 spec). Nothing holds back the commit.
No C++ was built or run. Paths are in `blood/world/` unless they say otherwise.

## Findings

1. **impl, minor** `area_animation.blood:51`. The pictures of area animations always have `DEFAULT_FPS`, C++ takes the rate of animfps.2da.
   `AreaAnimation::InitAnimation` (AreaAnimation.cpp:53, 67) uses `af->GetCycle`, and `AnimationFactory` has its rate from `GetAnimationFPS` (AnimationFactory.cpp:23, 40).
   Input: an area animation whose BAM has the row `NAME 5` in animfps.2da. C++ shows a frame for 200 ms, Blood for 66 ms. By reading, not run.
   It is older than stage 11, but not on the list of differences, and this file is now the only user of BAM files here, besides the paper doll (which does not play), that ignores `animation_rates`. The only table in the repository names no area animation, so a mod is needed.
   Fix: `add_animation` passes `animation_rates(mut world.tables).get_cloned(name) ?? DEFAULT_FPS` to `parts_of`. Or a line in the design with the stage that does it.

2. **test, minor** Gaps in the code that round 1 changed. The code is right in all of them.
   - `lock_palette` with `animation` instead of `find_set` passes: the pictures that are shown move or vanish if a palette is locked between a change of equipment and the next update.
     Fix, tried: a sixth change in "T613 old pictures stay until the next ones": `set_weapon("w1")`, then `lock_palette`. It passes, and notices the wrong version.
   - Without `forget_sets` all tests pass, but each change of equipment keeps all old pictures for good.
     Fix, tried: in the same test, ask for `animation` after the change, then `sets.len() == 2` (not for the sixth change, which has 3 or more until the next one). It notices the wrong version.
   - The sizes of the light without `limited` pass. Fix, tried: `(LIGHT_WIDTH, x), (LIGHT_HEIGHT, y)` in "T615 offsets of a VVC file near the ends of i32". It passes, and the wrong version ends with `integer_overflow`.
   - A row of animfps.2da with more than 8 letters: without the line that skips it, its first 8 letters count. C++ compares the lengths, so the code is right. Fix: a row `CYCLES05X 5` in the table of `made_files`, and the rate of CYCLES05.
   - Which missing file is logged: equipment without a file is silent in C++, the BAM of an area animation is not. Both can be turned around. Fix: a weapon without a file in "T613 the log of files that exist", and one line of log in the tests of area_animation.

3. **spec, minor** `design.md`, `character_animation.blood`: "A position holds until one of the `set_*` functions above changes the files" is the rule before round 1.
   Now it holds until the first `animation` after such a change, and `lock_palette` and `shadow` leave it alone. `set_colors` and `set_ranged_type` never end it.
   Fix: that sentence.

4. **spec, minor** D863 in `design.md` and `proposal.md` names only the first part. The run shows equipment too (`OLD S2 crash`), and Blood has a test for it. `GetShadowAnimation` reads the same way (not in the run).
   Fix: "a body or equipment whose first picture is missing".

5. **spec, minor** D874. The row in `proposal.md` lacks the limits of the offsets and of the light, which `design.md` has. No run shows this part, and proposal.md wants "to confirm" for that.
   Fix: add "offsets and sizes near the ends of `i32` are limited (to confirm)" to the row.

6. **spec, minor** `design.md`: `AnimationFiles.bam` has the parameter `silent: bool = true` now. Fix: add it to the signature.

## Round 1

Part A (characters):

| Finding | State |
|---|---|
| 1 changes of equipment | settled, m01 m08 m15 m17 m18 are caught now |
| 2 D867 to D869 | settled, tests and documents |
| 3 D863 and the rows | settled, but see finding 4 above |
| 4 old positions | settled: `drop_sets` only clears `known`, `forget_sets` runs in `animation` |
| 5 areas of the parts | settled, deleted |
| 6 logs | settled: table, id and shadow. The debug message of `AddPSTSuffix` is accepted and in design.md |
| 7 copies of palettes | settled in `setup_colors`. One copy for each part and frame in `advance_stance` is accepted: the drawn state keeps its palette when the animation changes |
| 8 demogorgon, 9 dragons, 10 locked bear, 11 logs, 12 small gaps | settled, m14 m16 m19 m20 m22 m23 m27 m28 m30 m33 m34 are caught now |

Part B (drawing):

| Finding | State |
|---|---|
| 1 pictures after a change | settled, with a test for the weapon, the armor and the helmet |
| 2 pulse | settled |
| 3 contract for equipment | settled, "For later stages" agrees with Actor.cpp and Inventory.cpp |
| 4 mirrored directions | settled |
| 5 table of ten gaps | settled. I ran `stop_twin` again, which the coder's log has only as refused: T650 catches it. The others are caught by the coder's log and by a look at the tests |
| 6 copies in `push_pictures` | settled, one copy for each picture |
| 7 offsets | settled, but see 2 and 5 above |
| 8 `load_bam`, 9 rates | settled, one function each |
| 10, 11 documents | settled |
| 12 clock | settled, the comment is there |
| 13 vectors | settled, six tests "as C++" |

## The code of round 1 against C++

- `animation`, `find_set`, `forget_sets`, `lock_palette`: read for two changes in a row, a change before the first picture, `shadow` between a change and the next picture, a lock between them, and a body without a file (then `forget_sets` runs each time, and `advance_stance` has emptied its lists before). No position in `drawing` points to another picture. After a change and a lock the old pictures stay until the change after that, which only costs memory.
- `limited`: the span is at most 5 times 2^28 for one animation and for all of an actor, so nothing overflows with places that a map can have.
- `load_bam`: the log of a damaged avatar file now comes from "World", which has no counterpart in C++. An area animation with an empty name is no longer looked up, C++ logs one error for it.
- `animation_rates`: the first row counts, and names that are too long do not, as in C++.

## The vector tests

Read beside the generators in WorldVectors.h: the inputs are drawn in the same order, and `assert_equal` compares all lines, the later ones by hashes of 100. Nothing is left out on the Blood side alone.
- "-" for a box in a phase without a table is the same rule on both sides (D871), and "same" for a doll is computed from the numbers in C++ and from the result in Blood.
- The vectors of drawn actors have only the alpha of the color 1 of each palette. The colors are in T614 and in "T650 colors of a drawn actor pulse".
- The stand-in in T651 is the known one, and it is described in the test and in design.md.

## Wrong versions

28 new ones, 21 caught, 7 survived. They are in `rev-2-tools/mut.py` beside this copy.
- Survived: never_forget, lock_forgets, rates_long_name, body_loud, light_not_limited, area_missing_quiet (finding 2), and max_length_double (a limit three times as high, which still does not overflow in the test; no harm).
- The 15 in actor_drawing: 14 are caught by the vector tests alone, stencil_blue only by "T650 flags and tint of a drawn actor", as no flags of the vectors have both bits.
- Also run again: 21 survivors of round 1 of part A and `stop_twin` of part B, all caught.

## Documents

The numbers are right: D860 to D874, T650 to T652, R280. Those of stage 6 appear only in the note that reserves them. Apart from findings 3 to 6, the sections of stage 11 agree with the code, with C++ and with known_differences_world.txt.

Not checked: the slow tests of T613, `--guard`, lint, all of blood/world in one run, and times. The copy is back to its first state.
