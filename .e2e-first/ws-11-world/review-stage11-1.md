# Review 1 of WS-11 stage 11

Two independent reviewers. Of the characters, findings 2 and 3 were closed by the tests against the new vectors before this round of fixes.

# Part A: characters

## Review of T612 to T614 (characters)

Counts: 12 findings, 0 critical, 3 important, 9 minor. 4 are impl (4 to 7), 5 test (1, 8, 9, 11, 12), 1 spec (3), and 2 are both test and spec (2, 10).

No C++ was run, so the C++ side comes from reading. The functions named here start at these lines of `gemrb/core/CharAnimations.cpp`:
MaybeUpdateMainPalette 281, SetArmourLevel 359, SetRangedType 371, SetWeaponType 388, SetHelmetRef and the other equipment 407, LockPalette 439, SetupColors 515, GetPartPalette 604, DropAnims 664, GetAnimation 832, GetShadowAnimation 1171, AddPSTSuffix 1425, AddFFSuffix 1659.
Lines of `character_animation.blood`: set_armor 317, set_ranged_type 324, set_weapon_type 328, drop_sets 354, part_palette 411, keep_set 533, shadow 584, four frames 682, pst_file 746, setup_colors 840 and 844.

### Important

1. **test** `blood/world/character_animation_tests.blood`: no test changes the equipment or armor of an animation that already has pictures.
   Each test sets the equipment once, before the first picture. These wrong versions pass all tests of the four files (avatars, colors, character_animation, actor_drawing):
   - m17: `set_armor` keeps the old pictures (C++ `SetArmourLevel` -> `DropAnims`)
   - m18: `set_weapon`, `set_offhand` and `set_helmet` keep the old pictures
   - m15: they keep the palette of the old equipment (C++ `PartPalettes[WEAPON] = nullptr`)
   - m01: the shadows are dropped with the pictures (C++ keeps `shadowAnimations`). This is the known gap of the coder.
   - m08: each new shadow replaces the palette of the first one (C++ `if (!shadowPalette)`)
   Fix: one test with a kind 6 avatar, a shadow, and two weapons with different palettes. Ask for body and shadow, change the weapon, the weapon type and the armor, ask again after each.

2. **test, spec** D867, D868 and D869 have no Blood test and are not in design.md or proposal.md. `WorldVectors.h` already has sections for them. Survivors: m03, m04, m05b, m06, m07.
   Values from a run of the Blood code as it is:
   - D867: kind 56, `stances[READY] = 6`, only `cstcxb.bam` there: turning the head gives `cstcxb:0o` and takes 3 numbers (two choices and one frame), as many as the normal way back to ready.
   - D868: armor 4 and 255 give the files of armor 3. A weapon type above 2 must leave the type as it is (m05b makes it one hand and passes). A ranged type above 2 is 2: that is no difference (`SetRangedType` clamps), but it is untested too (m07).
   - D869: kind 11 with the prefix `SIXSIX` asks for `SIXSIXg2` for all four parts, because the digit is cut off. C++ writes the digit over the end of the text.
   Fix: three small tests with these inputs, and three lines in design.md and proposal.md.

3. **spec** design.md:838 says "D863 is free", but `WorldVectors.h` has a section "an avatar whose first picture is missing (D863)": `GetFrame(0)->GetPalette()` of a missing picture.
   Blood shows the animation without a palette (run: kind 1, first frame number behind the last picture: `x:0`, no palette, no trap). No Blood test covers it.
   Also, proposal.md has no row for any of D860 to D869, although its table is the list of differences.
   Fix: describe D863, add the rows, and add a test with a BAM whose first frame number is too high, for the body and for a weapon.

### Minor

4. **impl** `character_animation.blood`, `drop_sets`: old positions can point to another picture. The shadows move to the front of `sets`, so a position of the body then names a shadow.
   Run: kind 6 with a shadow, stance awake: body at 0 is `xg1:16`. After `set_weapon("S1")`, `sets[0]` is `shadg1:16`.
   The design allows this ("holds until one of the `set_*` functions"), but `ActorDrawing.shown` relies on the opposite ("equipment that changes drops the sets"): its `get_view` finds the shadow and would draw it as the body, with the palette of the body, until the next `update_drawing`. C++ holds the old pictures (`currentStance`) or clears them (`ClearCurrentStanceAnims`).
   I did not run a drawn actor through this. Fix: keep the shadows in a list of their own, which also removes the loop in `drop_sets`, or have the callers clear `drawing.parts` and `drawing.shadow`.

5. **impl** `keep_set`: joining the areas of the parts is dead code. For characters nothing reads `Animation.area`, in Blood or in C++ (`animArea` is read only in AreaAnimation, ScriptedAnimation and Projectile). m11 removes it and passes. Fix: delete the first block of `keep_set`.

6. **impl** Logs that differ from C++:
   - `avatars.blood`, `range_of`: "Invalid range of b: ..." names a row, but not the table. C++ says bloodclr or walksnd.
   - a missing file of a body is logged as "Couldn't load animation: NAME, cycle N". C++ has a text of its own for it ("Couldn't create animationfactory"), with the id of the animation.
   - a missing shadow file is silent. C++ asks for it without `silent` and logs an error.
   - `AddPSTSuffix` logs an unhandled stance (shooting) at DEBUG, Blood does not.
   Fix: pass the name of the table, and add the id. The other two can stay if design.md says so.

7. **impl** `setup_colors`: `files.palette(..)` already returns a copy, and `own.clone()` copies the 256 colors again. It runs for each palette in each step of a pulse (40 ms) with palettes from files. Fix: move the first copy.
   Outside of my part: `advance_stance` in `actor_drawing.blood` also copies a palette for each part, and the one of the shadow, in every frame. C++ shares a pointer.

8. **test** m20: the demogorgon (kind 20) has no palette for its parts (`GetPartPalette` returns null). No test asks for it. Fix: one line with kind 20 in "T614 palettes of the stances".

9. **test** m34: dragons take each palette from the first part that needs it. Taking it from the last of the nine parts passes, because all test files have the same colors. Fix: give `mdr1` files with two palettes.

10. **test** m30 and **spec** design.md, "With a lock, colors still come through and changes do not": this is true only for avatars without a palette from a file. `SetupColors` returns for `lockPalette` only in the last branch, so with `MBER_BL` or type `1` changes come through a lock. The code is right, the sentence is not, and no test locks such an avatar. Fix: correct the sentence, and lock an avatar with palette `1`.

11. **test** Logs are untested: m23 (missing body), m27 (wrong range), m28 (wrong stance) and m33 (damaged BAM) remove them and pass. Fix: capture the log in the tests that already have these inputs.

12. **test** Small gaps: m14 (`lock_palette` looks at S), m16 (the changed palette of old equipment, which shows only if the new one has no palette), m19 (a PST color count above 2^31 is negative and changes nothing), m22 (a missing body does not count as the previous stance).

### Wrong versions

34 were run, 11 were noticed, 23 passed. Of these 23, m32 (drop the sets also if only shadows are known) changes nothing that can be seen, and m11 is the dead code of finding 5.

- Noticed: m02 m09 m10 m12 m13 m21 m24 m25 m26 m29 m31
- Passed: m01 m03 m04 m05b m06 m07 m08 m11 m14 m15 m16 m17 m18 m19 m20 m22 m23 m27 m28 m30 m32 m33 m34

m02 removes the second draw when a head turn of PST falls back to ready. The coder listed it as a gap, but the test "files of all animations of pst" notices it.
The versions are in `rev-a-tools/mut.py` beside this copy. Most ran against the four test files above; those with an obvious test ran only against that one.

### What was checked

- Read beside C++: all of CharAnimations, `SetColorMod`, `RGBModifier`, `FixedSizeString`, `strtounsigned`, the rows of palettes, and `Animation` as far as characters use it. The tables of files and cycles were compared by reading; the vectors also hash them for all rows, armors, weapon types, stances and directions of the 8 games.
- D832, D835 and D860 to D862 are true by reading, and have Blood tests.
- Baseline: the 32 tests of the three files pass, and the 20 of actor_drawing. The copy is restored.
- Not checked: the new C++ runs of D860 to D869, `--guard`, lint, the times of frames, and whether later stages call `set_colors` wherever C++ reads the colors through its pointer into the stats (`Colors` is a pointer there and a copy here; design.md does not say this).

# Part B: scripted animations and drawn actors

## Review of the drawing part of stage 11 (T615, T650 to T652, T581)

0 critical, 4 important, 9 minor. 48 wrong versions: 33 caught, 15 survived (12 gaps, see findings 2, 4 and 5).
Paths are in `blood/world/` unless they say otherwise.

### Important

1. **impl** `character_animation.blood:354` (`drop_sets`), `actor_drawing.blood:250` (`ActorDrawing.shown`). C++: `currentStance` holds its `Animation`s, so `DropAnims` does not touch what is shown.
   `drop_sets` moves the sets of the shadows to the front, so `drawing.parts` then points to other pictures or to none.
   - Run: the avatar DRESSED of the tests, `step(2)`, `set_weapon("S1")`, then draw without an update.
     Before: `shadg1:0 oldg1:1 wplh1g1:2 wpls1g1:2`. After: only `shadg1:0`. That one is the entry of the body, which now shows the picture of the shadow. The body, the helmet and the weapon are gone.
   - The comment in line 250 ("drops the sets, and the next update makes them again") is true only for an avatar without a shadow.
   - C++ keeps the old pictures in `pcf_armorlevel` (Actor.cpp:1500, `SetArmourLevel` alone) and in the second `SetWeaponType` of `SetUsedWeapon` (Actor.cpp:10107). Between two updates of the drawing, stages 7 and 8 ask `parts[0]` for `endReached`, the frame count and the frame (Actor.cpp:7941 to 7990). They would get those of the shadow, or nothing.
   - Fix, tried: `drop_sets` only clears `known`. The rest of it moves to `forget_sets`, which `animation()` calls after `set_stance` if `known` is empty. Then the drawing stays the same, and the 67 tests of the five files that I ran pass (actor_drawing, character_animation, area_animation, scripted_animation, draw_list).
   - Add the run above as a test.

2. **test** `actor_drawing.blood:170`. Without `animation.pulse(now, ...)` in `advance_stance`, or with it 40 ms late, all tests of T65x pass. So nothing checks that the colors of an actor pulse at all.
   C++: `PulseRGBModifiers` at the start of `AdvanceAnimations`. Fix: in T650 set a `change_color` with a speed, advance, and compare the palette of the part that is drawn.

3. **spec** `openspec/changes/ws-11-world/design.md:904`, "For later stages". The contract for a change of equipment is missing.
   - C++ clears `currentStance` in `SetUsedShield`, `SetUsedHelmet` (Actor.cpp:10120, 10134), `UnEquipItem` and the change of armor in `EquipItem` (Inventory.cpp:1084, 1047), not only in `SetAnimationID`.
   - `SetUsedWeapon` calls `AdvanceAnimations` at once (Actor.cpp:10090), which also moves the animation on. `World.advance_stance` is `priv`, so no other file can do that.
   - An empty `currentStance` matters: `UpdateActorState` then sets the stance AWAKE, or switches to the next one.
   - Fix: write these into the design. Make `advance_stance` visible in the package when stage 6 or 7 needs it.

4. **test** `scripted_animation.blood:287`. `direction > faces` instead of `>=` survives. In a BAM file with 5, 10 or 15 cycles the direction 5 is then not mirrored, and with 9 cycles the direction 9. C++: `(i & 15) >= 5` and `>= 9`.
   The vectors never show these directions. Fix: in "directions of scripted animations" check `mirror_x` for all 16 directions of CYCLES05, CYCLES09 and CYCLES15.

### Minor

5. **test** More wrong versions that survive:
   | Place | Wrong version | What would catch it |
   |---|---|---|
   | `scripted_animation.blood:423` | `stop_sound` does not stop the second part of a pair. A second one: `update_scripted` drops the twin first | a pair in `drawing.scripted` whose first part ends while the sound of the second one plays. C++: the destructor of the twin |
   | `scripted_animation.blood:569` | the light is as high as it is wide | the test at line 332 of the tests hides it, as 600,900 is in the box. Use an `y_offset` of -30 |
   | `scripted_animation.blood:530` | `set_effect_owned` leaves out the twin | a pair, owned, both parts not active |
   | `scripted_animation.blood:405` | no check of the delay before a sound | `set_delay` after the start |
   | `scripted_animation.blood:384` | `>` instead of `>=` | a rate of 10 and a step of exactly 100 ms |
   | `actor_drawing.blood:291` | height 0 for the animations behind the actor | IE_VVC_HEIGHT with a negative `y_offset` |
   | `actor_drawing.blood:178` | only IE_HELD holds the frames, not the whole of `is_immobile` | a time that somebody else has stopped |
   | `actor_drawing.blood:132` | the box becomes empty when the pictures go | `box()` after `bare` loses its animation in "frames of the parts" |
   | `actor_drawing.blood:358` | the sanctuary also hides the actor | an enemy with the spell state SANCTUARY, who stays visible in C++ |
   | `actor_drawing.blood:428` | any flag of the avatar means no body heat | an avatar with the flag 0x1000, AV_BUFFET_IMMUNITY |
   The 15th survivor, a mirror image checked one pixel lower, stays in the same tile in these tests. It is not worth a test.

6. **impl** `actor_drawing.blood:187, 380, 382`. Needless copies of palettes, each with 256 colors in its own memory, for each actor and frame.
   Line 380 copies the palette, and line 382 copies the copy. Dressed, with 8 mirror images, that is 28 pictures (9 times 3 parts and the shadow) and 56 copies, of which 28 are of no use. Not measured.
   Fix: `let palette: Option<Palette> = if entry.palette is .Some(own) { ... }` with the one copy that gets the shadow.

7. **impl** `scripted_animation.blood:199, 556, 562`. Offsets of a VVC file near the ends of `i32` trap. Run: `x_offset` 0x7fffffff gives `integer_overflow` in `Region.expand_to_point` (geom.blood:132) from `drawing_region`. C++ wraps around in practice.
   Only a damaged file has them, but it stops the game. Fix: limit the three offsets in `parse_vvc`, and add that to D874.

8. **impl** `area_animation.blood:45` and `scripted_animation.blood:147`. `parts_of` has the lines of `load_bam` again, with the same message.
   Fix, tried: `let .Some(bam) = load_bam(data.image) else { return [] }`, and `load_bam` without `priv`. The tests of area_animation pass. An empty name is then not looked up, as in `GetFactoryResource`.

9. **impl** `scripted_animation.blood:309`. `animation_rate` and `AnimationFiles.rates` (character_animation.blood:190) are two versions of `GetAnimationFPS`. Fix: let `AnimationFiles.load` stay the only reader once the files are at hand here, or share one function.

10. **spec** `design.md:906`. C++ calls `Actor::Draw` only if `UpdateDrawingState` was true (Map.cpp:1028). `draw_list` has the exploration and the fog, but not this condition, and the design does not name it.
    A caller who only follows the design draws the circle and the animations behind an actor without pictures, which C++ does not. The oddity in line 875 cannot happen in C++ for the same reason. Fix: one sentence in "For later stages", and correct the oddity.

11. **spec** `specs/blood-character-animations/spec.md`, R280. The circle and its colors, the reticle, body heat, infravision, the sounds of steps and `SetColorMod` have tests in T650, but no scenario names them. Fix: a THEN line for each, or a scenario.

12. **impl** `scripted_animation.blood:382`. `now - cell.start` traps if the clock runs backwards (read, not run). See the known questions. No change needed; `CellClock.now` should say that it never goes back.

13. **test** D864 to D866 and the whole of T650 to T652 have expected values from reading C++ only. The generator has the sections (WorldVectors.h, from line 5391), but no test of this copy reads them. Until then, the comment at the top of `actor_drawing_tests.blood` is right and the risk stays.

### Known questions

- **`shown()` that always gives the south picture:** caught, by "directions of scripted animations" and by the vectors.
- **The 7 shared lines of `load_bam`:** merge them, finding 8.
- **`update` traps if the clock runs backwards:** `GetMilliseconds` is a `steady_clock` (globals.h:162), so neither a game nor a mod can reach it. Only a trace that sets its clock back could. `pulse` and `Animation` wrap around instead, but here that would only move the trap to `elapsed * rate`.
- **`parts[0]` without a picture after a change of equipment:** worse than known. With a shadow it has a wrong picture. Finding 1, with a fix.

### Checked, and not checked

- Read line by line against C++: ScriptedAnimation.cpp, GetScriptedAnimation, GetAnimationFPS, the listed functions of Actor.cpp, HandleAnkhegStance with its callers, GetPaperdollImage, applyMod's caller `changed_palette`, and the diffs of events, world, actor, movement and area_queries.
- D864 to D866 and D870 to D874 are true by reading, needed, and each has a test in Blood. No C++ run confirms them here.
- Not checked: the new vectors, speed by measurement, the whole of blood/world after the two fixes, and the inside of character_animation.blood beyond the sets. No wrong version of draw_list_tests (T581), colors.blood, events, world or actor.blood.
- My copy is back to its first state. The scripts for the wrong versions are in `../rev-b-tools`.
