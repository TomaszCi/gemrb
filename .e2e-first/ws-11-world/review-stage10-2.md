# Review round 2 of the slice `spells.blood` (WS-11 stage 10), at ec83ae7

No critical and no major finding. Two minor ones, both in the plan. All findings of round 1 are settled as decided.

## Findings

### 1. `spec`, minor: the plan tells stage 12 to ask once for a level, but C++ asks more than once for each cast
`openspec/changes/ws-11-world/design.md:1051` and `1064`; comment of `World.casting_time` in `blood/world/spells.blood`. Read, not run.

The design says "whoever casts asks `World.caster_level` once and uses that level for the time and the effects", and "a cast must not ask twice".
This is right for `Scriptable::SpellCast` alone (time and effects of the spell itself). It is not right for the whole cast:

- `SpellCore` hands the same level 0 to `CastSpell` and later to `CastSpellEnd` (`GSUtils.cpp:2381` and `2408`).
- `SpellCast` sets `WMLevelMod` back to 0 at its end (`Scriptable.cpp:1402`).
- `CastSpellEnd` and `CastSpellPointEnd` then ask `GetCasterLevel` again for level 0 (`Scriptable.cpp:956`, `1036`). `CreateProjectile` gets that second level.
- `SpellCore` also asks for the distance on each call (`GSUtils.cpp:2302`, `2316`), which rolls too. If that roll is not 0, `CastSpellEnd` gets the level without a modifier.

Input: a wild mage of level 5, whose rolls are 0 for the distances before the cast, +2 in `SpellCast` and -1 at the next question for the distance.
C++: the time and the own effects have level 7, the projectile has level 5. With the sentence of the design: 7 for all.

No code of stage 10 is wrong: `caster_level`, `casting_distance` and `casting_time` each answer as C++ does. But stage 12 would get other levels and other random draws than C++ for the projectile.
Either the section "For T619" says that the projectile asks again, or this is a C++ defect and needs a D number.
The comment "as each question there rolls again for a wild mage" is also too broad. A question rolls only while the modifier is 0, as the design says.

### 2. `spec`, minor: the scenarios of the slice promise the answers of C++ without their exceptions
`openspec/changes/ws-11-world/specs/blood-inventory/spec.md:36`, `52`, `57`, `62`. Read.

T611, T672, T673 and R301 say "those of C++" with no exception. Code, tests and `proposal.md` differ from C++ on purpose:

| Scenario | Differences that it does not name |
|---|---|
| T611 | D953 |
| R301 and T672 | D950, D951, D956, D957 |
| T673 | D951, D952, D954 |

T670 and T671 in the same file name theirs ("but for D900, D901, ..."). Input: a song (kind 5) with a duration of 100, whose caster has `SpellDurationModifier` with 200 percent for songs.
T672 as written asks for 100, as in C++. The test "T672 the modifier for the duration of songs" asks for 200, which is right.

## Findings of round 1

| No. | State | How checked |
|---|---|---|
| 1 | settled: `casting_time` gets the level and never asks | read; "T673 casts of wild mages" compares time, level and draws of one cast with `SpellCast` |
| 2 | settled: a level below 0 counts as 0, only a spell without abilities has no time, D951 says so | ran `level_neg_time` (last ability for a level below 0): fails |
| 3 | settled | ran `dist_no_roll` and `no_wild_iwd2`: each fails 2 tests. `time_always_rolls` is no longer possible |
| 4 | settled: `[other casts]` has the numbers, 5 and 9 for KIND1 | ran `no_projectile_number`: fails |
| 5 | settled | ran mage bonus, kit and sight from the base stats, `hostile_any_bit`, `facing_fixed`: each fails. `simple_below_zero` only read: `ability_index` is asserted for SIMPLE at -5, -1 and 0 |
| 6 | settled: the comment names D60 and says what C++ does | read |
| 7 | settled: both cases are in the row of D953 and in the test; the run of C++ has them for lists with names only | ran `list_needs_no_spll`: fails. The missing file is marked as read from the source, in the row and in the test |
| 8 | settled: one rule in `World.visual_range` | ran a constant sight in `travel.blood` and in `fog.blood`, the stat instead of the fixed sight of pst in `fog.blood`, and no rule for pst in `travel.blood`: each fails |

`hearing_distance` lost nothing. The order of the features is the same as before. The new answer 28 for a missing actor cannot be reached, as `World.shout` returns before it.

## Checked and found right

- **Tests as they are:** `spells_tests` 28 of 28, `bmp_tests` 7 of 7, `fog_tests` 4 of 4, `travel_tests` 17 of 17. `blood lint` on `spells.blood` and `spells_tests.blood`: no findings.
- **More wrong versions, all run, all fail:** friendly abilities of pst with SIMPLE, another bit for the feedback, names with stars in `listdomn`, the first of double rows, a limit of exactly 10 for the time of a cast, a glow without the time of the game, mental speed and duration from the base stats, only the first ability for the taming opcodes.
  One wrong version passes in `fog_tests` only: a sight of 33 for 34 in pst. That is no gap, as the fog limits it to 30, and `travel_tests` fails with it.
- **Code against C++, branch by branch:** `Spell.cpp` (index of the ability, glow, `AdjustPSTDurations`, `AddSpellFocusBonus`, `GetEffectBlock`, `GetCastingDistance`, damage and taming opcodes), `SPLImporter.cpp` with `Spell.normalize`, `SpellCast` as far as its time and own effects, `GetVisualRange` and its uses in `Core.cpp` and `Map.cpp`, `GetBaseCasterLevel`, `GetWildMod`, `CastingLevelBonus`, the boons, `CheckSpecialSpell`, `CheckSilenced`, and `FindSpellType` with the loading of its lists.
- **Fixed texts and exceptions hide nothing else:**
  - `pro -`: the numbers are in `[other casts]`.
  - `draws 176` and `flags 8` belong to the cast, and the design leaves them to T619.
  - The token LEVELDIF is taken from the expected line only if there is no message. The design names this.
  - D954 leaves out only the classes 19 and 20 of bg1, in the generator and in the test, and the test asserts all their values.
  - The modifier 2 for kinds 3 and 5 is left out only in the lines of D956, whose test asks for all six kinds in three games.
- **D950 to D958:** each has a row, a run in `known_differences_world.txt` and a Blood test. D958: the test asserts black for the colors 40 to 255, and the run shows that C++ takes pixels for 40 to 69. The generator of D870 now uses a file with all colors.

## Notes, not findings

- `blood/world/rest.blood:422` points to "Open points" in `migration/blood/ws-11-world.md`. The section is not in the reviewed commit. It is in the working folder of the repository, not committed. It must go in with this change.

## Not checked

- The C++ generator was read and not run. The vectors are taken as given.
- Finding 1 was read in C++ and not shown by a run.
- The books slice and the fixes of its review. Of `rest.blood` and `stats.blood` only the changes were read, and their tests were not run.
- The whole suite, `actor_loader_tests` and the speed.

## Decisions after this round

This was the last round. Both findings are about the plan and are settled there: "For T619" says when C++ asks for the level again, and T611, T672, T673 and R301 name their differences.
The section "Open points" in `migration/blood/ws-11-world.md` goes into the commit of the stage.
