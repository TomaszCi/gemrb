# Review of the connection of stages 6 and 11, `ws-11-world`

Reviewed: commit ee867678b (the merge) against f37542fd5 (stage 6) and e13caef40 (stage 11).
Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`, unless a longer path is given.
"Run" means that I ran the Blood code with this input. The C++ side always comes from reading, as C++ builds were not allowed.

Verdict: no critical finding. The rules that were asked for are the same as in C++, but almost no test holds them. One finding is important (tests), six are minor.

## Findings

### Important

1. **test, important: 14 of 16 wrong versions in the new connection pass all tests** (table below). No test looks at the colors, the lock, the change of sex, the speed from the INI or the chances of attacks after the merge.
   The numbers under "Checked and right" can be the expected values. Without files in the repository the tests need:
   - colors: `world.animation_files` set by hand with 256 different rows in `Gradients.short`, in `bg2` with the animation 0x6000 (its files `CHMB1G11` and `CHMB1G17` are in `demo/override`)
   - sex: a layer of `Effects` that sets the modified `IE_SEX`
   - speed: a `resdata.ini` in a temporary directory in front of the files of `pst`

### Minor

2. **impl, minor: the ability that a creature has chosen changes the number of draws, and Blood ignores it.**
   - Blood `party.blood`, `first_entry`, never reads `equipped_header`. In C++ `EquipItem` (`Inventory.cpp:1255`) leaves only if `Equipped` and `EquippedHeader` are both the same already.
     Without PCStats the new header is 0. So with another header in the file, `EquipItem` calls `SetEquippedSlot`, and then `SetMap` does it again. Each call makes the pictures of the stance again.
   - Input (run): `bg2`, animation 0x6000, `wdagger` in the first weapon slot, equipped 0, header 1. Blood has 2 draws and keeps the header 1. C++ has 3 draws and the header 0. The same with the fists (1000, header 1).
     With the header 0 both have 2 draws.
   - The same second call comes for a number from 4 on in IWD2 with a usable weapon in the first set (from reading).
   - The gap is older than the merge, from stage 6. No test of the draws sets the header.
   - Fix: in `first_entry`, set the header to 0 and call `show_weapon` twice in these cases. Or name it in the `shortcut:` for stage 9, which has `EquipItem`.

3. **impl, minor: a change of sex reads `stats.ids` again in every refresh.**
   - Blood `actor_loader.blood`, `update_animation`, calls `load_symbols("stats")`, which has no cache, each time a member has another sex than his base. C++ reads the tables and their stats once (`Scriptable/Actor.cpp:2251-2270`).
   - Run: 3000 refreshes take 1.2 s with the same sex and 12.2 s with another one, so about 3.7 ms more for each refresh of each such member. It goes on as long as the effect does, also when the animation is right already.
   - Fix: keep the first number and the tables with their stats in `Rules`, or return before `load_symbols` if nothing can change.

4. **impl, minor: `use_weapon` gives the time 0 to `advance_stance`.**
   - Blood `actor_drawing.blood`, `use_weapon`. That is right for new pictures, whose clock has not started. The shadow stays when the weapon changes, and so does `last_change` of the pulses. Both then have a time in the future.
   - Input (run): the avatar `DRESSED` of `actor_drawing_tests.blood`, 2 steps, `use_weapon`, 1 step. The shadow shows frame 0. Without the change of the weapon it shows frame 1, and in C++ it goes on too, as the test "T650 pictures stay until the next update when equipment changes" says.
   - Today only the first area calls it, before anything is drawn. Stage 9 will call it for actors who are on the screen.
   - Fix: a parameter `now`, or a `shortcut:` that names stage 9.

5. **impl, minor: two stores of pictures.** `World.animation_files` and the parameter of `update_drawing` each decode and keep the same files. `design.md` names it and leaves it to WS-16. Nothing is ever dropped from either store.
   - Fix: let `update_drawing` use `take_files` too. Then the parameter goes, and nobody can choose wrong.

6. **impl, minor: the same steps written three times.** `use_weapon` and `update_drawing` take the animation out by hand, although `take_animation` and `put_animation` exist. `color_figure`, `walk_pictures` and `use_weapon` each repeat taking and giving back the files. One function that hands over animation, files and random numbers would do for all.

7. **test, minor: "T593 sober after a part of a rest" is close to the limit of 30 seconds.** It took 22 s alone at HEAD and 29 s on stage 6 beside another run, so the merge did not make it slower. With two runs on the machine it ran out of time in 14 of 16 runs.
   - Fix: fewer than 39 seeds, or one world for all of them.

## Wrong versions

Each alone, against 13 test files (stats, stat_changes, actor_loader, party, fog, game, levels, area_loader, area_queries, movement, actor_drawing, character_animation, rest).

| Version | Result |
|---|---|
| R1 `set_animation` does not hand over a locked palette | **survived** |
| R2 stone and ice exchanged | **survived** |
| R3 colors stay locked when the state ends | **survived** |
| R4 no lock at the start of `refresh_effects` | **survived** |
| R5 the change of sex also counts outside of the party | **survived** |
| R6 the disguise of PST (`APPEARANCE`) does not stop the change of sex | **survived** |
| R7 the INI always gives the speed of running | **survived** |
| R8 too much load does not slow down in the INI | **survived** |
| R9 the chances of the three attacks are not set | **survived** |
| R10 the armor level is always 0 in the reaction | **survived** |
| R11 a weapon for two hands counts as one for one hand | **survived** |
| R12 an ability to shoot gives the chances of attacks | **survived** |
| R13 a change of sex changes no animation | **survived** |
| R14 a new animation without `update_circle` | caught by "T598 animations that are not in the table" and "T598 creatures and characters of all games" |
| R15 new colors of the creature are not shown | **survived** |
| R16 twice the highest load does not stop | caught by three tests of T600, for the rate and not for the INI |

R1 to R12 and R15 together also passed all 594 tests of `blood/world`. R13 passed the 13 files, but three heavy tests ran out of time there. Two of them passed when run again without the limit, with the rest of their files.
The third is T593, see finding 7.

## Checked and right

- **`SetAnimationID`** (`Scriptable/Actor.cpp:347`): order, equipment, number of colors in PST, `IE_DONOTJUMP`, circle, colors from the base, no draw with RESDATA_INI, one set of pictures for the walk otherwise. Without files the animation goes and the size of the circle stays.
- **State of the old animation**: `parts` and `shadow` are cleared, changes of colors and pulses go with the old object, as in C++. Only a locked palette goes on.
- **Colors** (run, `bg2`, 0x6000; the numbers are the rows of the seven colors in the palette of the body):

  | Step | Rows | Locked |
  |---|---|---|
  | start | 2 4 5 0 3 1 1 | no |
  | base state petrified, and after a refresh | seven times 93 | yes |
  | base color 1 becomes 40 while petrified | 2 40 5 0 3 1 1 | yes |
  | refresh | seven times 93 | yes |
  | new animation 0x6100 while petrified | 2 40 5 0 3 1 1 | yes |
  | refresh | seven times 93 | yes |
  | frozen in place of petrified | seven times 93 | yes |
  | refresh | seven times 71 | yes |
  | state 0, and after a refresh | 2 40 5 0 3 1 1 | no |

  The odd steps are those of C++: `SetColors` also writes to a locked palette, and `LockPalette` does nothing if it is locked already.
- **Change of sex** (run, class 2, race 1, base sex 1, modified sex 2): a member of `bg2` goes from 0x6100 to 0x6110, a creature outside of the party stays at 0x6100. In `pst` with `IE_SPECIFIC` 3 it is 0x6032 to 0x6047, and with `APPEARANCE` 1 it stays.
- **Speed from the INI** (run, `pst`, row 3 with `walkscale=100` and `runscale=200`, strength 10):

  | Weight | Walking | Running |
  |---|---|---|
  | 0 and 120 | 10 | 5 |
  | 160 and 220 | 20 | 10 |
  | 300 | 0 | 0 |
  | 160, an enemy | 10 | 5 |

  Without a scale for running, running is as fast as walking. `figure.walk_scale` itself changes only in `set_animation` until stage 8 sets the speed in each tick. The design names this, so running has no effect on it yet.
- **`SetUsedWeapon`**: order, chances of attacks from the first melee ability (run: `wdagger` 34, 33, 33 and the fists 20, 20, 60), `100, 0, 0` without one, the event only for members, nothing for actors without an animation.
- **`UpdateFog`** and **`SetCircleSize`**: conditions, colors and all callers in the reactions (allegiance, berserk, morale) and at the end of the time in which nobody can select the actor.
- **Draws**: walk and stance, each with all its parts and then the shadow. A lock draws only if the picture to the south is not there yet.
- **Cost of loading** (run, `bg2`): 300 creatures take 0.5 s more than one, so under 2 ms each. On stage 6 it was 0.8 s. The files are read once and not for each creature.
  3000 refreshes take 0.4 s more than one, and 0.1 s on stage 6.
- `area_loader.blood` has no change between f37542fd5 and HEAD.

## Not findings

- `avprefix.2da` with only its first row: C++ would set the base animation to that number, Blood does nothing. All tables in the repository have more rows.
- With RESDATA_INI and an animation above the number of rows C++ stops at an assert, Blood gives 0.
- C++ keeps a pointer to the colors and Blood a copy. I found no path in the present code where the two differ.

## Not checked

- No C++ was built or run.
- `actor_drawing.blood`, `character_animation.blood` and `avatars.blood` of stage 11 were read only where stage 6 calls them.
- Avatars with several parts and palettes (dragons, wyverns, ankhegs) and special palettes such as `MBER_BL` were not run with a lock. The repository has no files for them.
- The files that changed in the repository after ee867678b (tests, a comment in `party.blood`, `WorldVectors.h`) are not part of this review.
