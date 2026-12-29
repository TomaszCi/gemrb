# Review 1 of stage 6, `ws-11-world`

Verdict: not clean. No critical finding. 3 important and 8 minor ones.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`, unless a longer path is given.
"Run" means that I ran the Blood code with this input. The C++ side always comes from reading, as C++ builds were not allowed.
The findings known before the review (index of Hurt, event of the fist, lint, the slow test, D848 and the planned tests) are left out.

## Findings

### Important

1. **impl, important: a portrait name in a creature file can stop the program.**
   - Blood `actor_loader.blood:148` (`small_portrait_name`) cuts the last byte off a `str`. C++ `gemrb/plugins/CREImporter/CREImporter.cpp:876` sets only the last byte to `S`.
   - Input (run): files of `bg2ee`, a creature whose small portrait is `ABé` in UTF-8 (`41 42 C3 A9`). Blood traps with `utf8_boundary`. C++ goes on with `41 42 C3 53`.
   - Related, from reading: `name_of` gives "" for a name that is not UTF-8, such as `41 42 E9`, so Blood keeps it. C++ has `ABS`.
   - Fix: change the last byte in the bytes of the `ResRef`, and add both names to "T598 portraits of creatures".

2. **impl, important: creatures of IWD2 lose the weapon sets 2 to 4 when they first enter an area.**
   - Blood `party.blood:549` (`first_entry`) looks at the slot `start + equipped`. With HAS_WEAPON_SETS a set has two slots, so C++ `Inventory.cpp:1293` (`GetEquippedSlot`) takes `SLOT_MELEE + 2 * Equipped`, and `SLOT_MELEE` from 4 on.
   - Input (run): files of `iwd2`, a creature with 2, 4 or 6 as its equipped slot and an item only in the main hand of that set. The loader gives 1, 2 or 3, which is right.
     After the entry Blood has 1000 (fists), C++ keeps 1, 2 or 3. `number_of_attacks` then counts the fists, for a monk with his better step.
   - The other way round (run): with an item only at `SLOT_MELEE + 1`, the shield of the first set, Blood keeps set 1. C++ takes the fists.
   - Fix: a function like `GetEquippedSlot`, used here. `keep_in_game` in the same file already knows the step of 2. "T598 the draw for the pictures" sets `equipped` but looks only at the draws, so this needs a test.

3. **test, important: rules of T600, T621 and T591 that can be broken without a failing test.** 12 wrong versions passed the test files that should notice them.
   All 12 together (with A4, which fails there) also passed all other tests of `blood/world`, with the test files as of now:
   - S2 `stats.blood:195`: a swashbuckler gets a backstab of 2 instead of 1 (`Scriptable/Actor.cpp:10544`)
   - S5 `stats.blood:558`: a tiefling gets 25 instead of 20 for picking pockets (`Actor.cpp:3135`)
   - S7 `stats.blood:481`: a new character does not get the bonus of the constitution in the first check of the hit points (`Actor.cpp:2833`)
   - S13 `stats.blood:612`: a fatigue smaller than the bonus becomes negative instead of 0 (`Actor.cpp:3207`)
   - A2, A6 `area_loader.blood:134-136`: IWD2, no MC_INVULNERABLE, and AF_ENABLED does not set EA_EVILCUTOFF (`gemrb/plugins/AREImporter/AREImporter.cpp:1133-1138`)
   - A3 `area_loader.blood:114`: the dead copy of Coaxmetal stays in the area (`AREImporter.cpp:1110`)
   - A5 `area_loader.blood:150`: no talk count and no removal time from the area (`AREImporter.cpp:1169`)
   - A7 `area_loader.blood:137`: Troll_11 of ar6104 stays (`AREImporter.cpp:1150`)
   - P1, P2 `party.blood:537-538`: spells of feats without their level, and also for feats that are off (`Actor.cpp:6252`)
   - P3 `party.blood:143`: `join_party` of IWD2 gives class 0 to `apply_kit` instead of the own class (`Game.cpp`, `JoinParty`)
   - Fix: one small test for the actors of an area (IWD2 and PST), one for `first_entry` with a `mdfeats.2da`, one for joining in IWD2, and four lines in the tests of `stats`.

### Minor

4. **impl and test, minor: the bonuses of dexterity and wisdom to the armor class do not add up in C++.**
   - Blood `stats.blood:437-438` uses `with_bonus`, which is `SetBonusInternal` with mod 0. The setters have `mod = 1` as default (`Scriptable/CombatInfo.h:38-39`), and `Actor.cpp:2803` and `:2806` give none, so C++ overwrites the old bonus (`CombatInfo.cpp:51`).
   - The new test "T600 armor bonuses of IWD2" expects the wrong rule: an old bonus of 4 and dexterity 16 give 4 there, C++ gives 3. The same goes for its rows (-2, 16), (-5, 16), (3, 8), (3, 4) and (-4, 4).
   - Nothing else in C++ calls the two setters, so no game shows a difference today.
   - Fix: plain assignment, delete `with_bonus`, and reduce the test to the bonus of the dexterity.

5. **impl, minor: an NPC who was in an area before leaves no mark when his area is loaded later.**
   - Blood `party.blood:521` marks only at the first entry. In C++ `Game.cpp:891-892` calls `SetMap` twice for an NPC: `PlacePersistents` returns early for IF_GOTAREA, but `InitActors` finds the area already set and paints the mark (`Actor.cpp:5107`).
   - Input (run): `bg2`, a protagon among the NPCs with IF_GOTAREA and the area name `ar0100`, then `load_area`. No mark on the search map. Without IF_GOTAREA there is one.
   - Fix: let `load_area` mark those who were settled before `InitActors`.

6. **spec, minor: a negative ability is a difference without a number.**
   - C++ `Actor.cpp:10425` (`GetAbilityBonus`) divides the unsigned stat if no value is given. An effect that brings an ability to -4 gives 2147483641. Blood `half_bonus` gives -7 (run).
   - The Blood result is the sensible one. Fix: add it to the list of differences.

7. **impl, minor: with random treasure C++ throws away items that have no file.**
   - Blood `actor_loader.blood:351` (`make_item`) keeps such an item. C++ `Interface.cpp:3420` (`ResolveRandomItem`) returns false for an item without a file and for an empty placeholder, and the slot stays empty.
   - The vectors of pst show it: `actor_loader_tests.blood` leaves out three items for this reason, and `design.md` names stage 9. The `shortcut:` says only "no random treasure and no random gold".
   - Fix: name the missing items in the comment. `set_up_fist` already has this check.

8. **impl, minor: a page of spells may have any level.**
   - Blood `plain_books` (`actor_loader.blood:439`) takes levels up to 65535 and books up to 10. C++ `Spellbook.cpp:630` refuses levels above MAX_SPELL_LEVEL and books that the game does not have. `GetSpellMemorization` of the importer then stops at an assert.
   - Input (run): 11 pages with level 65535. Each book gets 65536 levels, and each refresh walks through all of them. It loads, without a trap.
   - Fix: leave out pages above HIGHEST_SPELL_LEVEL, which `levels.blood` has, with a word in the log.

9. **impl, minor: `join_party` has numbers in the place of names.** `party.blood:143` has `a.base[232]` (IE_CLASS) and `:147` has `.Refresh(8)`, although `EF_ACTION` is in the same file. The comment above it does not tell what the event is for.

10. **impl, minor: needless code.**
    - `lock.blood:91` (`Actor.ability_bonus`) is a second `half_bonus`.
    - `journal.blood` (`add_experience`) looks up the same actor twice more for `unfavoured_levels` and `active_class`. The `actor` from the start of the function is enough, as nothing changes him before.

11. **spec, minor: the comment at `fall_dead` names too little.** `stat_changes.blood:333` leaves the message, the triggers, the cures and the killer to stage 7. Also missing are: the sound, `ReleaseCurrentAction`, `ClearPath`,
    `SetModal(None)`, the chunks of `Gore`, `PartyMemberDied`, `PM_KILLED`, `EXTRACOUNT`, `DeathWindowPlot` and `ImmediateEvent` (`Actor.cpp:5640`). `design.md:81` gives `Die` to stage 7, so only the comment is short.

## Wrong versions

24 were tried, each in a copy of its own and with the current test files where a first run had not failed.

| Version | Result |
|---|---|
| S1 backstab up to 7, S3 one level less against undead, S4 lay on hands only from a bonus of 3, S10 no limit for the new class of a dual class, S11 no regeneration | caught by the vectors of T600 |
| S6 haste, S8 morale with drinks, S9 three times the weight, S12 first guess of the last rest | caught by the tests that are new since the first run |
| C1 the lowest hit points ignored | caught by "T599 limits of the hit points" |
| A1 difficulty of an area actor the other way round | caught by "T577 area files of all games" |
| A4 an empty dialog of the area wins | caught by "T579 looking up objects" |
| S2, S5, S7, S13, A2, A3, A5, A6, A7, P1, P2, P3 | **survived**, see finding 3 |

## Checked and right

- Limits, `SetBase`, `SetStat`, `NewBase`, `NewStat` and all reactions of T599, in their order
- Derived stats with hard mode, refresh of hit points, morale, fatigue, luck, skills and spell bonuses, attacks, speed
- Dual and multi classes, the nameless one, barbarians, class tables, learning and forgetting
- Loader: draws and their order, stats of all versions, items and charges, pages of IWD2, header of characters
- `load_area_actor`: order, names, flags, order of the scripts. `load_area` against `LoadMap`, `InitActors` and `LoadIniSpawn`.
- The change in `blood/formats/creature.blood`: writing returns before it, and an index outside of the table is refused before. The five tests of `creature_tests.blood` pass.
- Existing assertions: none was weakened. Those of the areas compare more than before (actors, search map, draws).
- 2300 files of creatures and characters of five games with one to four changed bytes each. Some were refused as broken, the others were loaded, entered an area, joined and were refreshed: no trap
- Services: `apply_spell`, `undo_spell` and `Creatures.Files` have what WS-12 and WS-14 need as far as I can see from their plans
- `blood check` passes. `blood lint` gives only advice. All test files of `blood/world` and `testkit-world` pass on the unchanged code.

## Wanted vectors

- IWD2 creatures with the equipped slots 0 to 7 after `SetMap`. Fields: `Equipped`, equipped slot, number of attacks.
- Portraits with a last byte above 0x7f in bg2ee
- Actors of an area in IWD2 with each flag and difficulty margin, in PST with STATE_DEAD and MC_REMOVE_CORPSE. Fields: flags, EA, talk count, removal time, dialog.
- `ApplyExtraSettings` with a `mdfeats.2da`: names and levels of the spells
- `JoinParty` of IWD2: abilities of the own class
- `LoadMap` with an NPC who has IF_GOTAREA: hash of the search map
- Swashbuckler, tiefling, fatigue below the bonus, and the first check of the hit points at the start of the game
- `GetAbilityBonus` with a negative stat, for the difference of finding 6

## Not checked

- No C++ was built or run.
- Not confirmed: traps in `rules.blood:358` and `:414` for negative numbers in `kitlist.2da` and `skilldex.2da`. A probe with both tables did not trap, but I did not check that it reached these lines.
- "T597 areas with a spawn file" ran into the limit of 30 seconds twice while two runs shared the machine. Alone it passes. It may need a longer limit or fewer cases.
- Of `blood/formats` I ran only `creature_tests.blood`. I did not run the other packages.
- Broken tables were tried only for the two above. Creatures with broken items and spells in files of their own were not tried.
- The tests that the test coder added during the review were run, but read only in part.
- The probes are in the scratchpad: `stage6r/probe_tests.blood.txt` and `stage6r/probe4.blood.txt`. They fail on purpose to show the values.
