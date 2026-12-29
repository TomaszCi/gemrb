# Review of the slice "spells" (WS-11, stage 10), round 1

Reviewed: the diff from the commit `base` (fff3c25) to cc60435. The 25 tests of `spells_tests.blood` pass, and `blood lint` has no findings.
"Ran" means a wrong version of the code or a small test in the copy, "read" means only the source.
Tools: `review-tmp/mut.py <name>` makes one wrong version and runs the tests, and `review-tmp/probe.blood` is the small test (append it to `spells_tests.blood`).

No crash, endless loop or wrong result for a file of a game was found in branches that C++ also survives. The findings are about one interface, one decision (D951) and gaps in the tests.

## Findings

### 1. `impl`, medium: nobody can learn the level that `casting_time` used, and passing it back gives a wrong time
`blood/world/spells.blood:446` to `452`

`casting_time` takes level 0 as "ask the caster". It then rolls for a wild mage, but gives only the ticks. `SpellCast` in C++ asks once and uses that one level for the ability, the time and `GetEffectBlock(..., -1, level)`. In Blood the caller has two ways, and both are wrong for a wild mage:

- **He passes 0 and asks for the level later.** The modifier is not 0 any more, so `caster_level` leaves it out.
- **He asks first and passes the answer.** An answer of 0 means "ask again", and the second question leaves the modifier out.

Input: wild mage of level 5, modifier -5, the spell `growing(1)` (times 9, 4, 12 for the levels 0, 5, 9), bg2.

| Way | Blood | C++ |
|---|---|---|
| `casting_time(.., 0)`, then `caster_level` | 81 ticks, level 5 | 81 ticks, level 0 |
| `caster_level` first, then `casting_time(.., 0)` | level 0, 36 ticks | 81 ticks, level 0 |

The Blood values were run. The C++ values follow from `Scriptable.cpp`, `SpellCast`, and were read. Nothing calls the function yet, but T619 will need it. Its result could include the level, or "ask the caster" could be `.None`.

### 2. `spec`, medium: D951 names the wrong condition, and its result hits ordinary wild mages
`openspec/changes/ws-11-world/proposal.md:66`, `spells_tests.blood` (the comment on D951 in "T673 times of casts"), `spells.blood:446`

The row says "a wild mage below level 1 whose modifier takes him below 0". The level need not be below 1:

- The project's own C++ run in `known_differences_world.txt` crashes at level 1 with the modifier -2.
- With `gemrb/tests/resources/world/lvlmodwm.2da` a wild mage of **level 3** reaches -1. `world.txt`, `[levels of wild mages]` has `3 1 1 65535 new = -1 modifier -4`.
- Without a wild mage, a low `IE_CASTINGLEVELBONUSMAGE` or `...CLERIC` does the same.

Ran: level 3 with that table, `casting_time(.., 0)` gives 81 ticks for the modifiers -1 to -3 and **0 ticks** for -4 (2 of 12 rolls). For the same caster `casting_distance` gives 28, because it lifts the level to 1 as `GetCastingDistance` does. So one function says that the spell has an ability, and the other that it has none.

Please decide this on purpose: is the spell of such a mage lost at once, or does he get the first ability, as for the distance? The present text makes the case look like an impossible one.

The row also says that the cast "has no effects". The code and the test "T672 a block that is asked for again, and one without an ability" give the effects of the spell itself (`.None`). Ran: `spell_effects(.., .None, -1, ..)` gives them.

### 3. `test`, medium: no test has a wild mage who asks for a distance or a time
`spells_tests.blood`, "T673 distances of spells" and "T673 times of casts"

T673 asks for the random draws "of the level, the distance and the time of a cast". `design.md:1062` says that a wild mage rolls "also for a distance" and that the tests keep this. All casters of these two tests are ordinary mages. Ran, all 25 tests pass with each of these:

- `dist_no_roll`: `casting_distance` puts the random numbers back and sets the modifier to 0.
- `time_always_rolls`: `casting_time` also rolls when the level is given. C++ does not (`if (!level)`).
- `no_wild_in_iwd2`: no roll in a game with the rules of the third edition. C++ asks for no game.

### 4. `test`, medium: the number of the projectile is never compared
`spells_tests.blood:219`

T611 names the projectile. The line has the fixed text `pro -`, as C++ found no projectile file and printed an empty name. The number that the test takes from the ability only goes into `spell_effects`, and `effects_text` does not print it. The files of T672 have the projectiles 6 and 10, but the test passes its own number. Ran: `no_projectile_number` sets the projectile of each ability to 0 in `World.load_spell`, and all tests pass. The right values are 5 and 9.

The comment and the design list `draws 176` and `flags 8` as fixed texts, but not this one.

### 5. `test`, low: more wrong versions that all 25 tests let pass
All were run one by one.

| Name | Wrong version | What is missing |
|---|---|---|
| `bonus_from_base` | both `IE_CASTINGLEVELBONUS*` and `IE_KIT` from the base stats (C++: `GetStat`, the modified ones) | a caster whose base and modified stats differ; `put_stats` always sets both |
| `sight_from_base` | `IE_VISUALRANGE` from the base stats | the same |
| `simple_below_zero` | no ability below level 0 for a spell with `SF_SIMPLIFIED_DURATION` (`spells.blood:118`; C++ and Blood give the first, 81 ticks for `growing`) | level -1 with SIMPLE; the comment in the code claims this case |
| `hostile_any_bit` | `hostile == 0` for `hostile & 4 == 0` in pst | an ability with other bits, such as 1 or 3 |
| `facing_fixed` | the glow always has the direction 0 | a caster who has turned; the test compares with his direction, but that is always 0 |

### 6. `test`, low: a comment says something about C++ that is not so
`spells_tests.blood:339`

"C++ logs a file that is missing or broken and has no spell". This is right for a missing file and a wrong signature. For `cut.spl` (a whole head, no abilities) `SPLImporter::Open` checks only the signature, and `GetSpell` never looks whether a read succeeded. So C++ gives a spell with 3 abilities and undefined fields, and keeps it. That is D60. The expected value is right, but it is a known difference and should say so, as the head of the file promises. Read, not run.

### 7. `spec`, low: two results for damaged lists of IWD2 differ from C++ without a number
`spells.blood:185` (`domain_level`) and `book_of_spell`

- **`listdomn.2da` is missing, `listspll.2da` is there:** `domList` stays empty, and `IsDomain` reads `domList[i]` for each row of `listspll`, behind the end of the list. Blood has no domain, which is sensible. The test "T611 spells without cgtable.2da and the lists of IWD2" leaves out all lists together, where C++ is safe, so it does not show this.
- **`listspll.2da` has only the column of the names:** `GetKitSpell` returns early (`lastCol < 1`), so C++ gives book 6, level 0. Blood gives book 1, level 0 for the classes 2 (ran).

Read for C++. Both fit into the row of D953.

### 8. `impl`, low: the rule for sight is now there three times
`spells.blood:361` (`World.visual_range`), `travel.blood:202`, `fog.blood:112`

All three choose between `PST_SIGHT` and `IE_VISUALRANGE`. C++ has one function, `Scriptable::GetVisualRange`, and now Blood has it too. The two older places can call it.

## Checked and found right

- **`GetEffectBlock`, branch by branch:** order of fixed duration, percentage and bonus; the timings of `HasDuration`; 32-bit wrapping; the overridden targets; the flags of pst; the effects for the caster, and their absence without a caster.
- **`AdjustPSTDurations`:** -1 as the place to skip, the limit of 16 bits for the delay, the maximum, and the order after `SF_SIMPLIFIED_DURATION`.
- **`GetWildMod`:** one draw, the row by the level without the bonus, rows behind the table, the default, and the message only with the feedback for states.
- **Levels:** `GetBaseCasterLevel`, `GetAnyActiveCasterLevel` and the boons with the order of the classes; base stats for levels and feats, modified ones for the rest.
- **Casts:** `SpellCast` with signed times, the limit of the effect, and doors; `AddCastingGlow` with the names for all combinations of the two features.
- **Tables:** `GetSpecialSpell` (D35), `CheckSpecialSpell`, `CheckSilenced`, `FindSpellType` with double rows, stars, and kits with two bits.
- **D950, D952, D953, D954, D956 and D957** are real defects, and the choices are sensible. D956: parameter 2 of 2 is commented as "bard song" in `fx_spell_duration_modifier`. D955 is undefined in C++, but its result there is that of Blood. The run for D957 shows only the place behind the list and not the bonus, which is all that can be shown safely.
- **The other tests** compare whole lines with C++, and `assert_lines` and `assert_part` also fail for missing or additional lines. The value of LEVELDIF that is copied from the expected line when there is no message is explained at its place.
- **Scope:** no file of stage 9 is changed. The changes in `stats.blood` and `actor_loader_tests.blood` only make a function visible.

## Not checked

- The C++ generator was read and not run, so the vectors themselves are taken as given.
- `spellbook.blood`, T610, T670 and T671, as they are not part of this slice.
- The other test files of the package were not run with the change, and no speed was measured.
- The cases of the 60 and 70 wrong versions of the other person were not seen, so findings 3 to 5 may overlap with them.

## Decisions after this round

- Finding 1: `casting_time` always gets the level and never asks for it. The caller asks `caster_level` once and uses the answer for the time, the ability and the effects, as `SpellCast` does.
- Finding 2: a level below 0 counts as 0 when an ability is chosen (`LoadedSpell.ability_index`), so the mage gets the first ability, as for the distance. Only a spell without abilities takes no time. The row of D951 says so, and that the effects of the spell itself stay.
- Finding 7: both cases go into the row of D953, with a run of C++ if it is safe, and a test.
- Findings 3 to 6 go to the tests, and finding 8 to the code (`travel.blood` and `fog.blood` call `World.visual_range`).
