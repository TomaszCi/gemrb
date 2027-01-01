# Review 1 of stage 4, `ws-12-effects`: part A (slices 1 to 4: numbers, contingencies, copies, effects)

State: the diff `f6bd37c0f..bc0c4f711` is read against `FXOpcodes.cpp` (6448 to 8686, without the handlers of slice 5) and the core functions that it calls.
Everything comes from reading. Nothing was built, and no test and no wrong version was run.

Blood files without a folder are below `blood/fx/`, tests below `blood/world/`. `FX` is `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`.
The names `g01` to `g32` are the wrong versions in `mutants-stage4-1a.txt`.

No finding is high, one is medium, six are low.

## Findings

### 1. `spec`, medium: a critical hit bonus for one kind of weapon ends for good when its owner changes the weapon

- `stats.blood:746`, `critical_bonus`: `NotApplied` if the weapon of the hand in use does not fit. C++ does the same (FX:7853).
- `NotApplied` ends the entry, it does not skip it. The next clean up removes it.
- Case: a ring gives 2 to critical hits with melee weapons (`is_variable` 1). The owner takes a bow, and one refresh happens. He takes the sword again. The bonus is 0 and stays 0 until he takes the ring off and puts it on. A permanent bonus that is not from a thing never comes back. The left hand with another kind of weapon does the same in a refresh during a fight.
- The port is faithful. But it is neither a D row nor an open point: 127 (`migration/blood/ws-12-effects.md:231`) speaks only of the two meanings of the second parameter.
- Smallest correction: an open point for the user, or a D row with `Applied` in the place of `NotApplied`. Then the vectors `critical hits by weapon` change.

### 2. `impl` and `test`, low: what stands behind a working entry works twice after a nested refresh (D1093, D1175)

- `queue.blood:171`, `apply_all`: a nested refresh passes over the entry that works, but it applies all entries behind it. The outer loop then goes on and applies these again, on top of the finished stats.
- Case: a list with two effects `CastSpellOnCondition` that stay (third parameter 0) and ask the condition 10 (each round). The spell of the first one refreshes the caster. The second one casts in the nested refresh and once more in the outer one, at the same tick. Conditions of a round have no marker, as `contingencies.blood:50` to 53 writes 0. So D1093 ("each spell once") does not hold for it.
- The same way a bonus to a stat behind the entry counts twice until the next refresh, and a poison behind it hurts twice in this second.
- C++ has the same order, so it is no loss against it. It happens only with a spell that refreshes its target, such as one with Item:Equip.
- T810 has one entry in the list, with two spells, so it cannot see this.
- Smallest correction: an open point and a more exact text of D1093. A real one: a nested refresh tells the outer `apply_all` to stop, as all entries have been applied.

### 3. `impl` and `test`, low: a second image that waits is made by the image too (D1094)

- `death.blood:286`, `copy_actor`: the image gets all entries that have not ended. `copies.blood:23` ends only the entry that works now.
- Case: two effects `ProjectImage` with the timing 4, for the seconds 1 and 2. At 1 the first image gets the second entry. At 2 the master and the image each make one. Result: 3 images and not 2. With n entries at different times there are 2^n - 1.
- That contradicts "One image" of D1094. T813 has only one entry.
- Smallest correction: leave entries of the opcode `ProjectImage` out of the list of the copy, and a second entry in T813.

### 4. `spec` and `test`, low: some kinds of poison are not weaker, and nothing says so (D1086)

- `harm.blood:443` to 453 slows the kinds 2, 3 and 4. Open point 122 names only the percentage (1) and the poison per turn (5) as left out.
- The kinds 0 (one point each second), 7 (the third parameter is the time) and 8 (constitution) also stay as they are. Kind 6 has no damage.
- Case: a poison of the kind 0 for 20 seconds takes 20 points, slowed or not. The user decided "weaker for all poison".
- T820 says "each kind of poison" and uses the kinds 1 to 5.
- Smallest correction: name these kinds in open point 122, or slow 0 and 7 with the fourth or the third parameter.

### 5. `test`, low: a wizard and a priest spell of different levels in RestoreSpells

- `opcode_copies_tests.blood:664`, `spell_reader`: both books have a used spell on each level, so the book never decides against the level.
- A version that first goes down all levels of the wizards and then those of the priests gives the same answers in T817, also for the short rests.
- Case: a used wizard spell of the level 1 and a used priest spell of the level 3, level 3, kind 2. Right is the priest spell.
- The code is right (`world/spellbook.blood:326`: the levels are the outer loop, as in `Actor::RestoreSpellLevel`).

### 6. `test`, low: three branches that no test reaches

- `protections.blood:323`, `has_long_name`: the kind 10 with real texts. The tests have `world.texts` without a value, so only the first line runs. Case to add: two numbers with the same text, and a name of its own.
- `SevenEyes` with a number from 28 on (open point 128): Blood sets nothing. The vectors stop at 6.
- `basics.blood:146`, `apply_list`: a list for a place without an owner. Nothing is cast. D1176 names only the missing area.

### 7. `test`, low: critical casts that ask nothing of the weapon

- `world/attack.blood:224`: `is_about_weapon` now answers before it looks for the file. This also changes `weapon_effect` (line 243), and through it `CastSpellOnCriticalHit` and `CastSpellOnCriticalMiss`.
- Case: somebody without a file for his fists and such an effect with all numbers 0 now casts at a critical hit. Before this stage he did not. C++ casts too, so the change is right.
- T805 (D1176) asks only the bonus, and no test the casts.

## The handlers that refresh

Each row of the table in `design.md` (1100 to 1142) was compared with the code. SetTrap belongs to slice 5 and is not there yet.

| Handler | Verdict | Wrong version |
|---|---|---|
| CastSpellOnCondition | right for its own entry, for an entry behind it see finding 2 | `g01`, `g02` |
| Sequencer:Activate | right, both entries end before the casts | `g03` |
| ApplyEffect, ApplyEffectCurse, ApplyEffectRepeat | right, `hold_entry` comes before the inner effect | `g04`, `g05`, `g06` |
| StaticCharge | right, the new time is ahead and is written first | `g07` |
| GenerateWish, ApplyEffectsList | right, `end_entry` comes before the spell | `g08`, `g09` |
| DropWeapon | right | `g10` |
| ProjectImage | right for one entry, see finding 3 | `g11`, `g12` |
| all others | nothing is missing. No handler of slices 1 to 4 refreshes without a row | |

`is_working` does not stay set: `apply_effect` clears it after the handler on every way out, also after an early return. `add`, `add_first` and `copy_actor` clear it too. `hold_entry` does nothing with an effect that is in no list (number 0).
With the value 0: a wish without rows, a charge of 0, a spell trap of the level 0 and a repetition each 0 seconds end or do nothing, and do not divide by 0.

## The corrected differences

| Numbers | Verdict |
|---|---|
| D1071, D1072, D1091, D1173, D1174 | right |
| D1076, D1087, D1088, D1089, D1090, D1178 | right. The short rest goes on until the hours are used up, as in `Actor::Rest` |
| D1077, D1079, D1080 | right in their own handlers and in the attack, see below |
| D1078, D1082, D1177 | right |
| D1081, D1083, D1084, D1092 | right |
| D1086 | right for the kinds 2, 3 and 4, see finding 4 |
| D1093, D1094 | see findings 2 and 3 |
| D1172, D1175, D1176 | right. Finding 6 has a case that the text of D1176 does not name |
| D1070, D1073 to D1075, D1085 | not looked at, they belong to slice 5 |

The stats 202 and 125 have no limit only in `conceal` and `uncanny_dodge`. `Stat:SetStat` and `Proficiency` with these numbers would still cut them to 255 (`world/stat_changes.blood:42`), which takes the malus and the bits away.
That is no finding, as no game has both: only `iwd2/effects.ids` has `SetConcealment` and `UncannyDodge`, and it has neither of the two others. A mod that adds its own `effects.ids` could meet it.

The six new lines in `BLOOD_ONLY` (D1083, D1084, D1087, D1093, D1172, D1176) name the files that have their tests.

## Unsure, not followed to the end

- The hit points of an image whose master has more than his own maximum through an effect: the copy is refreshed when it enters the area (`area_loader.blood:162`), before it gets the list. The lower maximum could cut its hit points there. C++ has a similar order.
- The draws of `DICE_ROLL` in a static charge: whether the luck of anybody counts there was not compared.
- `activate_sequencer` ends the stored entry by its number. An entry gets its number in the first refresh of its owner. No way was found to cast before that, but not all ways were looked at.
- Whether a list that is copied for a polymorph or a replaced creature can be copied while an entry works was not followed for every caller.

## Wrong versions

`mutants-stage4-1a.txt` has 32 versions. Each old text occurs exactly once in `bc0c4f711`, and `problems()` of `blood/e2e/mutants.py` has no complaint. They were not run, and not compiled either.

Rules without a version:

- D1080 (the bits go with their effect), D1083, D1087, D1176 and the count of draws of a wish with one row
- the amount of a poison per round in the enhanced editions, and the wound in D1086
- the last charge of a static charge, its delay, and its level in the enhanced editions
- "the last one counts" of two at the same distance, and that nobody dead finds somebody near (`modal.blood:370`, 379)
- the half second of a trigger (open point 106), the hours of a day, the last hitter who is the owner
- the number of levels that a short rest gives back
- the halves of Mislead and Simulacrum, the projected image that goes when its master is disturbed, and the marker of an image whose master is dead
- `is_working = false` in the copy of a list (`death.blood:287`): no test copies a list inside of a held effect, so a version would probably survive
- the effects that remove others (T818), songs, stats by number, skins and eyes: they have vectors, but no version

## Decisions of the orchestrator on part A

| Finding | Decision |
|---|---|
| 1 | a defect, D1180: a bonus that is lost for good when its owner changes the weapon is plainly wrong. The effect stays in the list and adds nothing while the weapon does not fit. The committed lines stay, and the test undoes the difference |
| 2 | stays as in C++, as an open point. To stop the outer loop would change every nested refresh of the stages 2 to 4. The text of D1093 says that it holds for the entry itself |
| 3 | corrected: the image does not get entries of ProjectImage. A second entry that waits goes into T813 |
| 4 | corrected in the sense of the user's decision, weaker for all poison: every kind whose handler reads the fourth parameter as its frequency gets slower in the same way. Open point 122 names exactly those that are left |
| 5, 6, 7 | tests |

The 32 wrong versions ran on bc0c4f711 in four parts: all 32 caught, none survived.

Added by the orchestrator: the coder of slice 5 found that a projectile whose own effect removes its number while it explodes is not ended, as `update_in_list` (`world/projectile.blood:197`) writes the old state back. C++ ends it. It is a mistake of the port and no defect of C++, and is corrected with this round.

# Part B, slice 5 (area)

State: the diff `c3e9c5473..e263763bf` is read against `FXOpcodes.cpp`, `Map.cpp`, `Projectile.cpp`, `GSUtils.cpp`, `Matching.cpp` and `Targets.cpp`. Everything comes from reading. Nothing was built, and no test and no wrong version was run.
Paths as in part A. The names `h01` to `h08` are the wrong versions in `mutants-stage4-1b.txt`.

No finding is high or medium, seven are low.

## Findings of part B

### 8. `impl` and `test`, low: FloatText of the kind 3 sounds or shows its line in another way than C++

`world/speech.blood:134` to 150, `say_over_head`, against `GSUtils.cpp:436` to 540. It is used only if there is no text, or the creature is exportable. Three cases:

- An enemy without a sound set, whose animation has a sound for this number: C++ uses the channel `Monster`. Blood uses `DIALOG`, as `voice_channel` knows only members and others. `play_voice` has the rule for enemies, this function does not.
- A member without a sound set: C++ plays with the voice of the party, without a place. Blood always gives `.SpatialVoice` and a place. C++ does this also for others during a cutscene or a dialog.
- An exportable member with the sound set `main`, no sound folder, a text, and a number that is not in `MAIN_FILES`: C++ has an empty sound and shows the text over the head. Blood calls `play_voice`, which writes it with `show_line` into the window of messages.

The vectors of T826 give `protagon` two texts and one without, and never set the exportable flag or a sound set, so they see none of it.
Smallest correction: in `say_over_head` the channel and the preset as in `play_voice`, and for an empty `voice_name` without a folder `show_over_head`.

### 9. `spec`, `impl` and `test`, low: a short name gets the next resource behind it (D1073)

- `area.blood:242`, `change_variable`, and `design.md`, "Slice 5": "the three resources one after the other, each without its zeros".
- C++ moves the second resource to the byte 8 and the third to the byte 16 (`FX:7309`, 7948). So a part with fewer than 8 letters ends the name, as the zero stays. Apart from the cut after 9 bytes the name of C++ is right.
- Case: `Resource` is `EVAR`, `Resource2` is `JUNK`. C++ sets `EVAR`. Blood sets `EVARJUNK`, so a script that asks for `EVAR` finds nothing. The same with 8 letters, an empty second and a filled third resource: C++ means the 8 letters, Blood adds the third.
- Here Blood is wrong where C++ is right. It needs an effect file with something in a field that it does not use, so it is rare.
- Smallest correction: stop behind the first part that has fewer than 8 letters. The comment in line 241 then holds for each part. T826 has only full parts before the last one, so one case more.

### 10. `test`, low: nothing tests whom a jump sees

- `movement.blood:226` and 228, `jump_to_enemy`. Compared with `DoObjectChecks` (`Matching.cpp:96`) the code is right: invisibility, range, line of sight and Protection:Creature with the kinds 2 to 8.
- No input of `opcodes that push and jump` and of the test for D1179 makes an enemy invisible, changes a visual range or gives somebody Protection:Creature.
- Case: without the whole line 228, or with the two persons exchanged (`h08`), each of the vectors stays the same. In the game the jump would go to an enemy who is protected.
- Two enemies at the same distance are only ever at the same spot, so `reverse()` in line 233 has no test either.
- Smallest correction: one Blood test with an invisible enemy, one with a protected one and one out of sight, each alone, and two at the same distance on both sides.

### 11. `spec`, low: who tracks once tracks for good, and nothing says so

- `SetTracker` (`GameControl.cpp:94`) has one caller, and only the drawing takes the tracker back, when he is not in the area any more (572). The end of the effect does not. Blood does the same: `control.tracker` is set in `area.blood:170` and nothing ever clears it.
- Case: Reveal:Tracks for 5 seconds. The marks of all creatures in reach stay after the 5 seconds, until the tracker leaves the area.
- This is state that is left behind, which the plan looks for, but it is neither a D row nor an open point (104 to 136).
- Smallest correction: an open point for the user. The port stays.

### 12. `spec`, low: the rows of D1176 and D1091 say more than the code does

- D1176 in `blood/AGENTS.md:791`: notes, projectiles and animations "without an owner or an area" use a null pointer. Without an area C++ uses none: it asks for it (`FX:7132`, 7143, 7479, 8580). A note then stays in the list and waits, in Blood too (`area.blood:123`, 133), and does not "end" as the row says.
- The first three need a missing owner **and** a missing target. Only AlterAnimation needs the owner alone.
- The line 8594 is the projectile of AlterAnimation. The null pointer is in 8579. The number is wrong in `AGENTS.md`, `proposal.md:147` and the comment in `opcode_area_tests.blood:426`.
- D1091 in `AGENTS.md`: "the sight of the origin counts". For a trap both must see each other, as `spec.md` and `design.md` say.

### 13. `spec`, low: one row of "What waited for stage 4" is not done

- `design.md:1434`: slices 1 and 3 correct the comments `WorldVectorsOpcodes.h:1701` and 2827. They are now in 1703 and 2829, and `git log -L` shows no change since stage 3. They still say that the handler "belongs to stage 4" and "(CheckPuppet, stage 4)".
- Smallest correction: correct the two comments. No vector changes.

### 14. `test`, low: no trap comes from a spell

- All tests of T823 give the effect to the queue by hand (`added_from`, `added_by`). `make.py` has no spell with `SetTrap`.
- In the game it is an effect of a spell of the thief: a projectile brings it, and the place comes from there. This is the caller that the game uses, and no test goes through it.
- From reading, the way is right: `apply_effect` fills a missing place with that of the target, and a trap that is launched during a step comes into the list beside its stand-in.
- Smallest correction: one Blood test that casts a spell with SetTrap and another effect behind it, and finds one trap at the thief, the other effect, and the name of the spell.

## The projectile that removes its own number (known, for its correction)

Three things that the correction has to keep:

- To look at the state of the stand-in after the step is not enough. `show_stand_in` (`projectile.blood:213`) puts a new one there before each further target (`explosion.blood:202`), for a fragment (300) and before a spell or a payload (726, 750). So a mark from the first target is gone at the second one.
- C++ empties the effects at once, so the targets that come after it in the same explosion get none. Blood gives them those of `p`, which is not in the list.
- C++ does not always end it. `GetNextExplosionState` reads the state after `SecondaryTarget` (`Projectile.cpp:1781`), plays the sound of the area and not the first picture, and after the last explosion it still gives `BURNING_DOWN` (1802). With explosions left it is `EXPIRED`.

`end_projectiles` itself is safe for whoever walks the list: it only marks, and `update_projectiles` takes them out. Children are in no list in both engines.

## What was compared and is right

| What | Verdict |
|---|---|
| SetTrap | `end_entry` comes after the numbers and before both casts, so D1175 holds after a delay too. An effect that is in no list has no number, and nothing happens to it. The draws are those of C++, also for SPCL9 |
| SetTrap with 0 | a door as the owner has the limit 6, and sets the trap with skill 0 and roll 0. A limit of 0 refuses each trap. Both as in C++ |
| D1070, D1074, D1075, D1085, D1179 | right, and no other place in the C++ code has the same mistake. D1075 covers 1, 2, 8 and 9, which are all timings without an end that reach the handler |
| D1073 | right for full parts, see finding 9. `FXOpcodes.cpp:5549` reads the whole name already |
| D1176 | right in the code, see finding 12 for the text |
| RemoveProjectile, hits, animations | as in C++, also the list of the kind 1 and the range of the enhanced editions |
| `restart_animation` | the same order as C++: the projectile first, then the sequence, the frame 0 and the parts with their draws |
| WingBuffet, time stop, weather, notes, Farsee, cutscene | as in C++. The script of the cutscene waits as an action, as planned |
| `not_ported` | its 138 names were compared with the tables of C++: none is in `FXOpcodes.cpp`, and all are in `IWDOpcodes.cpp` or `PSTOpcodes.cpp` |
| `shortcut:` | none for stage 4 is left. The one at `not_ported` names stage 6 |
| "What waited for stage 4" and `next-stage.md` | done, but for finding 13 and what task 2.4.11 (documents) still has to do |

## Unsure, not followed to the end

- A cutscene in a game whose `action.ids` has no `StartCutScene`: the mode begins, and no script is there to end it. C++ runs the script without the name. Whether such a game exists was not looked up.
- A blind thief sets a trap in front of an enemy who sees him, by D1091. It follows from the decision, but may surprise.

## Wrong versions of part B

`mutants-stage4-1b.txt` has 8 versions. `problems()` of `blood/e2e/mutants.py` has no complaint, so each old text occurs exactly once. They were not run and not compiled. `h08` will probably survive (finding 10).

Rules without a version:

- D1073, D1074, D1176 and D1179
- the spell of a failed trap, its chance of 25, the name with seven letters and an F, SPCL9 and the level of the thief
- notes that cannot be changed, the bits of Farsee, tracks in IWD2, and who tracks
- the lists and kinds of RemoveProjectile, the effects of the target that go with it, and the reach of a projectile in each state
- the number of a hit, the range and the kinds of change of AlterAnimation
- the kinds, the size and the remainder of WingBuffet, and the order, the 20 pixels and the color of a jump
- time stop, weather, the halves of a shaking, the saved places of a cutscene, and the kinds of a float text

## Decisions of the orchestrator on part B

| Finding | Decision |
|---|---|
| 8 | corrected: channel and preset as in `play_voice`, and the text over the head if the sound set has no file |
| 9 | corrected: a name ends behind the first part with fewer than 8 letters. D1073 stays for the cut after 9 bytes |
| 10, 14 | tests |
| 11 | an open point, as in C++ |
| 12, 13 | the texts and the two comments are corrected |
| the projectile that removes its own number | corrected with the three points of the reviewer, test first |
