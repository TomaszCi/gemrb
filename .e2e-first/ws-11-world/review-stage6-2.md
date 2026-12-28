# Review 2 of stage 6, `ws-11-world`

Verdict: the stage can be committed. No critical and no important finding, 4 minor ones. Finding 1 is a wrong statement about C++ in the list of differences, so it should be corrected before or right after the commit.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`, unless a longer path is given.
"Run" means that I ran the Blood code with this input. The C++ side always comes from reading, as C++ builds were not allowed.

## Findings

### Minor

1. **spec, impl and test, minor: D850 is wrong, C++ has a defined result.**
   - `proposal.md` (D850) and `design.md` (`skill table`) say that a name in `skillsta.2da` that is no stat gives an undefined bonus. `TranslateStat` (`Interface.cpp`) gives 0xffffffff for it, `GetAbilityBonus` (`Scriptable/Actor.cpp:10425`)
     calls `GetStat`, and `GetStat` (`Actor.cpp:441`) checks the limit: it logs an error and gives 0. So the bonus is 0 / 2 - 5 = -5.
   - Input (run): `iwd2`, the row `[IE_TRAPS, -1, 0]`, skill 12. Blood has 12, C++ has 7.
   - Blood `lock.blood` (`skill_of`) has `?? 10`. The test "T587 a broken table of skills in IWD2" (`door_tests.blood`) expects 10 in the roll and says "C++ rolls". By the C++ code it is 5.
   - Fix: `?? 0`, 5 instead of 10 in the two rows of the test that have no valid ability, and take out D850. Or keep the behaviour and write "-5" in D850.

2. **impl, minor: `first_entry` does not know the quick slots of characters.**
   - Blood `party.blood:558` uses the number itself for everybody. That is right without PCStats. With PCStats, `SetEquippedQuickSlot` (`Actor.cpp:9408`) takes the slot from `PCStats->QuickWeaponSlots[number]`,
     and the entries 4 to 7 are the second slots of the sets, so the number becomes 0 to 3 (`GetWeaponQuickSlot`, `Inventory.cpp`).
   - Inputs (run), `iwd2`, a character with the usual quick slots (`start + 0, 2, 4, 6`, then `start + 1, 3, 5, 7`) and one item:

     | number | item at | Blood | C++ |
     |---|---|---|---|
     | 7 | start + 6 | 1000 (fists) | 3 |
     | 7 | start + 7 | 7 | 1000 (fists) |
     | 4 | start + 4 | 4 | 1000 (fists) |

   - From reading: the numbers 0 to 3 are the same with the usual quick slots. If the quick slot of the number is empty (0xffff), C++ takes the fists, in all games, and Blood keeps the weapon. From 8 on C++ stops at an assert.
   - Only a file with a number from 7 on, or with quick slots that do not fit the number, shows this. I found no real file that does. No comment and no line of the design names the gap.
   - Fix: a `shortcut:` at `first_entry` for stage 8, which has the quick slots, and a line in the wanted vector `first area` (with and without PCStats).

3. **impl, minor: a number from 4 on, and an item in the first set that cannot be equipped.**
   - Blood `party.blood:561` asks only if the first slot is filled. `EquipItem` (`Inventory.cpp`) also returns false if the item has no file or no ability. Then the number stays, and `SetEquippedSlot` uses the slot `start + number`.
   - Input (run): `iwd2`, no PCStats, number 7, an item without a file in the first slot and `wdagger` in `start + 7`. Blood has 0 and leaves without a refresh, C++ has 7.
   - It needs two errors in one file. Fix: ask for `find_item` as well, or name it in the same `shortcut:`.

4. **test, minor: the second mark of an NPC is tested only for one who blocks.** Wrong version M4 (mark also NPCs who do not block, for example dead ones) passes `party_tests.blood`.
   - Blood `area_loader.blood:82`, C++ `Actor.cpp`, end of `SetMap` (`BlocksSearchMap`). The code is right.
   - Fix: one row with a dead NPC in "T591 marks of those whose area is loaded later".

## `first_entry` against C++ without PCStats

Right for all numbers, apart from finding 3:

- 0 to 3: `GetEquippedSlot` and `GetWeaponSlot` both give start + 2 * number.
- From 4 on with a usable melee weapon in the first slot: `EquipItem` sets 0, and `SetEquippedQuickSlot(0)` keeps it.
- From 4 on with an empty first slot: `EquipItem` does nothing. `GetWeaponSlot` does not double the number, so the slot is start + number, and an empty one gives the fists.
- Only 7 and more can come from a file, as `CREImporter.cpp:1110` halves 1 to 6.
- Bows without arrows and arrows are left to stage 9, which the comment says.

## Findings of round 1

| Finding | State |
|---|---|
| 1 portrait | solved: bytes instead of `str`. The test has both names |
| 2 weapon sets | solved for all numbers from a sound file. The test has the numbers 0 to 7 with six places. See findings 2 and 3 for the rest |
| 3 survivors | solved: all 12 are caught, by tests that name the rule |
| 4 armor bonuses | solved: plain assignment, `with_bonus` is gone, the expected values are those of C++, also for bg2 |
| 5 mark of the NPC | solved: `load_area` marks him again in the order of `InitActors`, with no draw and no second first entry. Members are left out, which is right, as C++ has no `SetMap` for them before |
| 6 negative ability | solved: D849, and the numbers are right |
| 7 items without a file | solved: named in the comment |
| 8 pages of spells | solved: `Rules.has_spell_page` has the limits of `Spellbook.cpp` (3, 4 or the books of IWD2, level 16). `learn` uses it too. C++ stops at an assert there, Blood logs and goes on |
| 9 names for numbers | solved |
| 10 needless code | solved |
| 11 comment at `fall_dead` | solved |

Test changes: no assertion became weaker. "T597 areas with a spawn file" is now six tests, one for each game, with the same cases and assertions. The armor test changed its expected values, as finding 4 asked.
"T600 attacks of a monk" has a table of its own for the thief, so that it can tell him from the monk.

## Wrong versions

| Version | Result |
|---|---|
| S2, S5, S7, S13, A2, A3, A5, A6, A7, P1, P2, P3 (survivors of round 1) | all caught |
| N1 members get the second mark too | caught |
| N2 a number behind the sets is not set to 0, N3 its place is not added | caught |
| M2 sets are one slot apart, M3 4 counts as a set | caught |
| N4 no level 16, N5 no songs in the Icewind Dale games | caught |
| N6 a malus for a name that is no stat | caught, but this is what C++ does, see finding 1 |
| N7 short rows of `skillsta.2da` | caught |
| N8 no `Refresh(EF_ACTION)` when joining, N9 no wisdom in the armor class, N10 half the penalty for levels | caught |
| M4 mark for NPCs who do not block | **survived**, see finding 4 |
| M1 no `clear_mark_of` before the second mark | survived. Almost the same result, as the same tiles are painted again. No finding |

M1 to M4 and N1 to N3 ran only against `party_tests.blood`.

## Design and proposal

- `### Stage 6` fits the code in what I compared: loader, order of `load_area`, armor bonuses, books, limits, draws. The exception is `skill table` (finding 1).
- D848 and D849 fit C++ (`Actor.cpp:1936`, `:8228`, `:10425`) and Blood. D850 does not, see finding 1.

## Checks

- `blood check` passes. `blood lint` ends with 0 and gives only advice.
- `blood/world`: 498 of 498. `blood/testkit-world` and `creature_tests.blood`: 7 of 7.
- The probes of round 1 again: 2300 broken files of creatures and characters of five games without a trap, the portrait does not stop the program, the weapon sets and the mark of the NPC are now as in C++.

## Wanted vectors

- `first area`: also with PCStats, with the usual quick slots and with empty ones, and with an item without a file in the first slot
- `skill table`: a name that is no stat, to confirm -5

## Not checked

- No C++ was built or run.
- The rule for the magic weapon slot (`MagicSlotEquipped` in `SetEquippedSlot`) is not in `first_entry`. I did not check whether an actor can have such an item before the first area.
- Saved games with quick slots that do not fit the equipped number: there is no real game file here to look at.
- Of `blood/formats` I ran only `creature_tests.blood`, and no other package.
