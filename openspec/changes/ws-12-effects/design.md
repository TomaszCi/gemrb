# Design

`EQ` is `gemrb/core/EffectQueue.cpp`, `FX`, `IWD` and `PST` are the files `FXOpcodes.cpp`, `IWDOpcodes.cpp` and `PSTOpcodes.cpp` of the plugins. Blood files without a folder are in `blood/world`.
The probe of the pattern and the three surveys of the opcodes are in `.e2e-first/ws-12-effects/` (`probe-report.md`, `survey-fx-1.md`, `survey-fx-2.md`, `survey-iwd-pst.md`). This document does not repeat their tables of groups and helpers.

## Code changes

| Package | What comes | Stage |
|---|---|---|
| `gemrb.fx` | the queue, the resistances, the functions for the service `Effects`, the `match` and all handlers. Its `package.blood` gets the packages it needs, with `.Env` and `.Fs` | 1 to 6 |
| `gemrb.world` | `opcodes.blood` (names and flags), more of `EffectList`, and `gemrb.fx` in `test_deps`. Functions that the handlers need become `pub` | 1 to 7 |
| `gemrb.formats` | `text_lists.blood` (SRC files) | 1 |
| `blood/e2e` | `WorldVectorsEffects.h`, joined behind `WorldVectorsTick.h`. Later stages may add a file each | 1 to 7 |

`gemrb.fx` stands above `gemrb.world`. The world never calls it, only the service `Effects`. The tests of the world may use it, which the probe ran.

## Data model

**Opcodes.** The number of an opcode belongs to the game, the name to the handler (EQ:65 to 122). 513 names are registered (FX:403 to 781, IWD:157 to 286, PST:53 to 80), 415 numbers are used, and 117 of these have different names in different games.

- `pub enum Opcode` has a variant for each name and `None`. The constant `OPCODE_NAMES: [(str, Opcode, u8); 513]` has the names in lower case with the flags of `EffectQueue.h:146` to 153. In a constant write `Opcode.X`, not `.X`.
- `Rules.effects: Vec<EffectRules>` is filled once in `Rules.load`, by number. `EffectRules { opcode, flags, text }`, where `text` is the reference of `efftext.2da`. A number without a name is `.None`.
- Handlers are found by `match` over `Opcode`. There is no `_` arm, so the compiler names a missing one. Several names can share an arm.
- Opcodes without a handler yet share one arm, `not_ported`, which gives `.Applied` and changes nothing. It has a `shortcut:` until stage 6. `.None` gives `.Aborted`, as C++ does.

**Effects in a list.** `LiveEffect.id` is a number that `EffectList.add` and `add_first` give. 0 is an effect in no list. A loop goes by these numbers and not by places. So it reaches what a handler adds at the end and not what it adds in front, as a loop over a `std::list` does.

**A handler edits a copy.** Its shape is always:

```blood
fn <handler>(mut world: World, mut fx: LiveEffect, owner: Option<ScriptableRef>, target: ActorId) -> Result needs { only what it uses }
```

Handlers with the flag `NO_ACTOR` take `target: Option<ActorId>`. The queue writes `fx` back before the handler, with its new timing, and again after it (`put_back`). If the effect has ended in the list in the meantime, it stays ended.

What the probe found about nested calls gives three rules for each handler:

1. No view of an actor or of an effect is kept across a call of `Effects`, `Scripts` or `GuiRules`, also not across a function of the world that needs one of them (damage, death, stats, things).
2. If the nested call can reach the same effect in the list, the handler calls `put_back` before it and takes the effect again by `fx.id` after it, if it goes on using it. The effect can be gone then.
   About 54 of 467 handlers use `fx` after their first such call, and 30 write to it before the last one. The planner of each stage lists them for its range.
3. An effect that is applied for the first time has the number 0 and is in no list until its handler is done. Then rule 2 has nothing to do.

**Services.** Each function names what it reaches. The full row, `{fx}` below, is `std.Log, gemrb.res.Resources, Effects, Scripts, GuiRules, Creatures`. Only the queue and the `match` have all of it.

## Interfaces to later workstreams

| To | What |
|---|---|
| WS-13 | `gemrb.fx.apply_spell`, `apply_effect` and `EffectList` for actions, `text_lists` for `Actions.cpp:1714` and `1732`. `SeeCore` and the objects of scripts, which some opcodes need, are theirs: until then these opcodes ask `Scripts.check` |
| WS-14 | `EffectList.saved` says which effects a saved game keeps |
| WS-15 | events for the windows that opcodes open. `GuiRules.can_level_up` gets `mut World` there, as decided on 2026-12-31 |
| WS-16 | ties the live layers of `Effects`, `Scripts` and `GuiRules` over the plain functions |

## Comparison with C++

- Vectors of C++ come before the port, as in WS-11: a generator in `blood/e2e`, sections in `world.txt`, defects that run in `known_differences_world.txt`. No committed line changes.
- The real opcodes are linked in `blood_vectors`. The sections of WS-11 write down effects instead of applying them (`recording`, `instead`). The new sections of WS-12 let them run.
- `Globals::Get().Opcodes` is an open array. A section can put a handler of its own there, with the flags of the real one, that writes down that it was reached and gives a chosen result. It puts the old one back.
- Tests with vectors stay in `blood/world`. T626 looks for the sections there, and T625 for the tests of the D numbers.
- Tests tie the layers themselves: a layer `TiedEffects` provides itself, `Creatures.Files` and a recording layer for `Scripts` and `GuiRules` inside each of its functions, as `TestFx` of the probe does.

## Stages

Each stage starts after the one before it is ticked in `tasks.md`.

| Stage | C++ | After | Files in Blood | Oracle |
|---|---|---|---|---|
| 1 queue | `Effect.*`, `EffectQueue.*`, `EffectMgr.h`, `SrcMgr.*` (about 3,300 lines), three opcodes | | `fx/{fx,queue,resistances,targets,dispatch,basics}.blood`, `opcodes.blood`, `effects.blood`, `formats/text_lists.blood` | new sections in `WorldVectorsEffects.h`, and those of WS-11 |
| 2 opcodes up to 0x70 | FX:862 to 3761, 115 handlers | 1 | `fx/{stats,states,harm,cures,looks,things,summons}.blood` | one section for each group, on an actor of the fixture |
| 3 opcodes 0x71 to 0xe6 | FX:3762 to 6447, 115 handlers | 2 | `fx/{protections,bodies,movement,spells,familiars}.blood` and more of the above | the same |
| 4 opcodes from 0xe7 | FX:6448 to 8686, 103 handlers | 3 | `fx/{contingencies,copies,area}.blood` and more of the above | the same |
| 5 Icewind Dale | IWD, 3,372 lines | 4 | `fx/{iwd_harm,iwd_auras,iwd_states,iwd_feats}.blood` | the same, without game data |
| 6 Planescape and leftovers | PST, 1,256 lines | 5 | `fx/{pst,pst_overlays}.blood` | the same, without game data |
| 7 ticks and game files | `Trace.cpp:336` to 406 | 6 | tests only, and what they show | sections in `world_ticks.txt`, and tests with the tag `game` |

### Stage 2

- **C++:** FX:862 to 3761 with the helpers before 980 (`HandleBonus` 876, `HandleMainStatBonus` 895, `PlayRemoveEffect` 934, `Resurrect` 942, percentage damage 960). 3761 to 3762 is a clean cut. The handlers of 0xf1, 0x118 and 0x74 stand in these lines and come here, those of 0x6d, 0x7e, 0xaf, 0xb0, 0xb9 and 0xfb do not.
- **Fills in:** nothing new of the service. Damage, death and stats now call `apply_all` with real changes. New helpers of the world: `HandleFxBonus` of the armor class and to hit (`CombatInfo.cpp:154`, 278), adding icons, setting spell states, `GetSpellAbilityDie`, `HackColorEffects` (EQ:2176), `MaybeTransformTo`, `SummonCreature` (`Interface.cpp:1704`), a script in a slot.
- **From WS-11:** `modal.blood:69` (`Effects.undo_spell`), the glow of a weapon, bonus slots, the layers `Undoing` and `item_spells_tests`.
- **Defects:**

  | Id | FX | Defect, and what is right |
  |---|---|---|
  | D1020 | 963 | percentage damage divides by 0 with less than a second left, and wraps for effects without an end. At least one second |
  | D1021 | 2350, 2368 | the limit of 18 of the spell strength never works, as its kind is overwritten before the test. The limit counts |
  | D1022 | 895 to 932 | in the third edition bonuses of different size for an ability add up. Only the highest counts, also in the next refresh |
  | D1023 | 2661 | the dispel of a magic weapon has its arguments swapped, so a stronger dispeller has less chance |
  | D1024 | 3084 | blindness of the enhanced editions: the die is 65536 times too large and is rolled in each tick |
  | D1025 | 3158 | of two equal diseases neither works. One does |
  | D1026 | 1936 | with another poison in front, two equal ones both work. One does |
  | D1027 | 3213, 3214 | the penalties of a disease to the armor class and to hit are lost in the same refresh. They count |
  | D1028 | 3151, 3478 | the icons of disease and regeneration, and the spell state, show only in ticks that do something |
  | D1029 | 3470, 1775, 3097, 2003 | permanent effects change the base again in each refresh, as they give `FX_APPLIED`. Once |
  | D1030 | 2042 | remove curse with a named thing uses a null pointer for an empty slot |
  | D1031 | 2570 | a percentage of a base below 0 gives about 42949672, as D926 |
  | D1032 | 2305 | bonus slots of a wizard with 0x200 also add to the tenth level. They double one level and nothing else |
  | D1033 | 2770 | the same of a priest adds instead of doubling |
  | D1034 | 1269 | charisma in PST removes all other effects of its spell in each tick. Only when it starts |
  | D1035 | 2247 | a permanent slow lasts one refresh |

- **Open points:** "Unsure" for lines below 3762 in `survey-fx-1.md`, first the poison "per second" that is multiplied by the seconds of a round (1977).

### Stage 3

- **C++:** FX:3762 to 6447.
- **Fills in:** `SummonCreature` is there, `GetResRefFrom2DA` and `GetListFrom2DA` (`Interface.cpp:4121`, 4141) come. Reading an effect from a file is there from stage 1. New: polymorph with its cache, familiars, knock, teleport of one actor, `shtable`.
- **From WS-11:** `actor_loader.blood:142`, the stat 204 of DisableButton, and the tests for D989, D991 and D994 before the first cast.
- **Defects:**

  | Id | FX | Defect, and what is right |
  |---|---|---|
  | D1045 | 4196 | a permanent confusion lasts one refresh, as it asks for a timing that the queue has changed. It stays |
  | D1046 | 4565 | the glow of a cast overwrites the shared table with the animation of the hit |
  | D1047 | 3968 | protection from weapons of kind 13 never protects |
  | D1048 | 6293 | stoneskin of the enhanced editions rolls the skins again in each tick from its own result. Once |
  | D1049 | 5041, 5809 to 6426, `EffectQueue.h:93`, `Actor.cpp:3449` | setting a bit starts from the base, so each bounce deletes the bits of the ones before. The bits add up. `.BitOr` in `stat_changes.blood:112` copies C++ |
  | D1050 | 4710 | in IWD2 disabled casting swaps mage and cleric |
  | D1051 | 3795 | detect alignment reads outside of its table from kind 6 on |
  | D1052 | 3996 | create item can choose the empty second name |
  | D1053 | 4883 | find traps without an area ends the program |
  | D1054 | 4449 | the polymorph of the look reads behind the table in IWD2 |
  | D1055 | 4227, 4258, 6222 | permanent effects change the base again in each refresh, as D1029 |
  | D1056 | 6229 | level drain lowers the number to hit, which is written over before each attack, and in the second edition would help. `HandleFxBonus(-(mod / 2), false)`: hitting becomes harder in all games |

- **Open points:** the balance of D1056, which the user can take back; "Unsure" from 3762 on in `survey-fx-1.md`.

### Stage 4

- **C++:** FX:6448 to 8686. 0xe8 (6457 to 6713) with 0xea and 0x100 to 0x102 is a slice of its own.
- **Fills in:** `apply_spell_at` gets its caller for traps, with `traps_of` and `Tables.trap_limit` (`GetTrapLimit`, FX:7081, 7487). New: `GetNearestOf`, `GetNearestEnemyOf`, `GetRandomEnemySeen`, removing map notes, the tracking text, `RestoreSpellLevel`.
- **From WS-11:** `death.blood:238` with ProjectImage (6836) and `stats.blood:350` with PuppetMarker (6890, `Actor.cpp:2638`, 2769).
- **Defects:** P1 to P18 of `survey-fx-2.md`, "Plain", which has the reasons:

  | Id | FX | Defect, and what is right |
  |---|---|---|
  | D1070 | 7486 | removing projectiles looks only at the first one of the area |
  | D1071 | 6662 | the conditions 16 to 18 of a contingency never hold |
  | D1072 | 6573, 6578 | "enemy within 4 or 10" measures to the target of the spell and not to the enemy |
  | D1073 | 7320, 7954 | names of variables are cut after 9 bytes |
  | D1074 | 7317 | the variable of IWD is `RETURN_TO` instead of `RETURN_TO_LONELYWOOD` |
  | D1075 | 7365 | a permanent screen shake compares a timing with a result, so nothing shakes. One round |
  | D1076 | 7156 | the end of a thing that lasts for days is in ticks, cut to 16 bits. It is an hour |
  | D1077 | 8081, `Actor.cpp:7540` | concealment is masked with `0x64`, so 20 gives 4. The percentage itself, 0 to 100. Also in `attack.blood:326`. The committed lines have 36, which both rules leave as it is |
  | D1078 | 7583 | a permanent bonus to hit (0x116) is gone after one refresh |
  | D1079 | 8103 | uncanny dodge loses its special bits, as they are not shifted back |
  | D1080 | 8102 | uncanny dodge stays after its end, as it reads the values of the last refresh |
  | D1081 | 7994 | the search for a wish does not test the last row it takes, and can ask for row -1 |
  | D1082 | 8197 | the marker of a thing that may be used is never taken back |
  | D1083 | 8445 | without `smtables.2da` a null pointer is used |
  | D1084 | `Map.cpp:3480` | a random enemy in an empty area is read outside of a list |
  | D1085 | `Map.cpp:3398` | in the second edition more skill makes tracking worse |
  | D1086 | 8385 | slow poison makes poison stronger. It shall do less damage in the same time (decided by the user) |
  | D1087 | 7153 | 0xff on a familiar without a member in slot 1 uses a null pointer |
  | D1088 | `Actor.cpp:9346` | giving back spells of all books finds none, as the mask leaves all books out. The mask is 0 |
  | D1089 | `Actor.cpp:9349` | giving back spells asks for the highest level each time. It goes down |
  | D1090 | `Actor.cpp:9339` | in IWD2 the masks for wizard and priest mean bard and cleric. No game of ours reaches it |

- **Open points:** U1 to U18 of `survey-fx-2.md`. A short rest (`rest.blood`, `refresh_actor`) uses the same function: the lowest level first, wizard before priest (decided by the user).

### Stage 5

- **C++:** all of `IWDOpcodes.cpp`. Ported, not verified with game data.
- **Fills in:** spells with `CheckIWDTargeting` from stage 1, `AffectAllInRange`, `SetSpellState`, the shield bonus of `combat_tests.blood:113` (`Actor.cpp:7297`).
- **Defects:**

  | Id | IWD | Defect, and what is right |
  |---|---|---|
  | D1095 | 2348 | the resilient sphere sets the spell state 23 (aid) instead of 7 and 21 |
  | D1096 | 1579 | turning undead: a level below 0 wraps to 50 and turns everything |
  | D1097 | 1817 | the rod of smithing works in 4 of 100 cases, the comment says 5 |
  | D1098 | 705 | burning blood hurts every 6 ticks instead of every round. No `effects.ids` has this name |
  | D1099 | 1238 | the cloak of fear frightens its wearer once for each neighbour |
  | D1100 | 1420, 1449 | the first damage of the shroud of flame is its number of rounds |
  | D1101 | 630, 642, 765, 776, 1613, 2035, 2373, 2607, 2633, 2714, 2893, 2989, 3022, 3057, 3191 | permanent effects change the base again in each refresh, as D1029 |
  | D1102 | 1149, 1577, 2678, 1105 | null pointers or an empty table without an area, a caster or a spell file |

- **Open points:** "Unsure" for `IWD` in `survey-iwd-pst.md`. What needs `SeeCore` (1556, 2940) asks `Scripts.check` until WS-13.

### Stage 6

- **C++:** all of `PSTOpcodes.cpp`. Ported, not verified with game data. The arm `not_ported` goes, and `git grep -n 'shortcut:.*WS-12' -- blood` gives nothing.
- **Fills in:** colors of a fade other than black, `Map::SetBackground`, `HasVVCCell` and `GetVVCCells`.
- **Defects:**

  | Id | PST | Defect, and what is right |
  |---|---|---|
  | D1115 | 1091 | each evil actor swaps bless and curse for all after it |
  | D1116 | 1133 | embalm adds hit points in each refresh. Once |
  | D1117 | 1249 | speak with dead ends at once and never sets its variable |
  | D1118 | 897 | at the limit the bonus becomes what is above the limit |
  | D1119 | 369 | the kind of saving throw is given as the critical bonus of the damage |
  | D1120 | 176, 260 | animations with a duration play once, as the queue has changed their timing |
  | D1121 | 735 | the duration of an overlay is prepared twice for its copies and not at all for a permanent one |
  | D1122 | 1040, 1060, 1135 | permanent effects change the base again in each refresh |
  | D1123 | 324, 483, 624, 639, 714, 1086 | null pointers without an owner or an area, and a division by 0 |

- **Open points:** "Unsure" for `PST` in `survey-iwd-pst.md`, first that bless and curse do the same (1040, 1060).

### Stage 7

- **What:** the differential ticks of WS-11 with effects, the hash `fx=` of the trace (`Trace.cpp:336` to 357), a party with magic items, and the tests with the tag `game`: each SPL, ITM and EFF file of BG1 and BG2 applied in both engines.
- **How:** `survey-iwd-pst.md`, part 3. The generator gets a flag with which the replaced functions call the originals and `waitingDamage` is off. New sections with new names, own `effects.ids`, items and spells in the test resources, as the demo has none. `Resource4` has no field in Blood, but the hash covers it.
- **First:** the list of the known differences that these ticks reach, each with the step that undoes it in the test (`migration/blood/02-test-parity.md:117`), D910 among them.
- **Defects:** none known. **Open points:** the game files. Without them the tests with the tag `game` skip themselves, and the workstream is not done.

## What waits for WS-12

Every obligation of `migration/blood/ws-12-effects.md`, every `shortcut:` for WS-12, and every other place in `blood/` that names it.

| Place | What | Stage, or why not |
|---|---|---|
| `ws-12-effects.md`: `git grep 'shortcut:.*WS-12'` gives nothing at the end | the rows below | 6 checks it |
| functions of the service: `apply_all`, `apply`, `clean_up`, `apply_spell`, `apply_spell_at`, `undo_spell`, `add_equipping`, `remove_equipping` | `gemrb.fx` | 1, slices 3 and 4. The limit of traps is asked by the opcode, stage 4 |
| who calls them in a tick | `update_timer`, `run_actor`, done in WS-11 | nothing to do. Stage 7 compares it |
| to hit of diseases (FX:3214) | D1027 | 2 |
| to hit of level drain (FX:6229) | D1056 | 3 |
| traces undo D910 and the others | `02-test-parity.md:117` | 7 |
| differential ticks with effects, hash `fx=`, a party with magic items | `WorldVectors.h:564`, 5036, `tick_tests.blood:824`, 880 | 7 |
| `actor_loader.blood:142`, `shortcut:` | spells that an effect teaches while a creature is loaded (`CREImporter.cpp:917`) | 3, with 0x93 (FX:4793) |
| `death.blood:238`, `shortcut:` | a copy takes the things, books and effects (`Actor.cpp:10707`, 2702) | 4, with ProjectImage |
| `stats.blood:350`, `shortcut:` | puppets vanish with their master | 4, with PuppetMarker |
| `modal.blood:69`, `shortcut:` | `set_modal` takes back the permanent changes (`Actor.cpp:6603`). It gets `needs Effects`, and so do its callers `death.blood:115`, `movement.blood:538`, `attack.blood:141`, `rest.blood:445` | 2, when the opcodes that can be taken back exist |
| `fights_tests.blood:42`, `shortcut:` | the layer takes back only FATIIMM | 1, slice 4 |
| `stats_tests.blood:138`, 727, 884 | layers in place of the opcodes | 2 |
| `item_spells_tests.blood:15` | layer for bonus slots of worn things | 2 |
| `combat_tests.blood:113` | the shield bonus of spells of Icewind Dale | 5 |
| `personal_stats_tests.blood:29` | DisableButton and the stat 204 | 3 (FX:4675) |
| `services.blood:21` | `remove_equipping` answers with `World.remove_equipping_effects` | 1, slice 4 |
| glow of a weapon (`items.blood:397`) | the effect is built, its opcode 9 is missing (FX:1324) | 2 |
| bonus slots (FX:2291, 2755) | D1032, D1033 | 2 |
| `spellbook.blood:569`, `shortcut:` without a workstream | half of the slots if a later effect of another thing stays | 2, with the opcodes that give the slots |
| RestoreSpells (FX:7256) and the short rest | D1088 to D1090 | 4 |
| `SrcMgr.*` | lists of texts | 1, slice 1. Its first opcode is in stage 3 (FX:4530) |
| `PolymorphCache` (archived design, line 1402) | polymorph | 3 (FX:4400) |
| `GetTrapLimit` (archived design, line 1694) | traps, removing projectiles | 4 |
| tests with the tag `game` | every SPL, ITM and EFF file | 7 |
| tests for D989, D991, D994 (`ws-11-world.md:70`) | findings 5 and 6 of stage 12 | 3, before the first cast |
| other points "Left over from stage 12 and 13" | projectiles, overlays, pauses | not here: they are a later task of the user, and no opcode needs them |
| `GuiRules.can_level_up` with `mut World` | | WS-15, as decided |
| `AGENTS.md:486` | the row of the service `Effects` | 1, with the documents |
| `fx/fx.blood:5` | "Filled by WS-12" | 1, slice 3 |
| `WorldVectors.h:274`, `WorldVectors6.h:21` | comments: effects are written down and not applied | 7, only the comments. The sections stay as they are |

## Risks

- **Nested calls.** A handler that breaks rule 2 of the data model loses a write without an error. Each stage lists these handlers, and the reviewer tries one wrong version for each.
- **Random draws.** Probability, dice, saving throws, spell resistance and dispels draw in a fixed order. A correction that changes the draws (D1009, D1013) must be undone in traces.
- **Speed.** Each effect is copied twice in each refresh. Stage 7 measures a tick with a party in magic items. If it is too slow, the list hands out effects by `mut` for handlers without nested calls.
- **Fixtures.** An actor whose abilities are 0 dies in its first refresh, so each fixture sets them.
- **No game data** for Icewind Dale and Planescape. Only the C++ code says what is right there.
- **`gemrb.world` grows public.** About 390 functions are `priv` there. Each stage opens only those that its handlers call.

## How to run

As `migration/blood/stage.md` says. The sections of stage 1: `python3 blood/e2e/only.py build/blood-check/cpp/gemrb/blood_vectors <new folder> "effect"`.

### Stage 1

Four slices, in this order: **list** (names of the opcodes, the list, lists of texts), **resistances**, **queue** (one effect, one list, one refresh), **services** (what the world calls, and the proof of the pattern).
`{files}` stands for `std.Log, gemrb.res.Resources`, `{all}` for `{files}, Effects, GuiRules`, `{fx}` for `{all}, Scripts, Creatures`. `mut` is `mut world: World`. Functions in `gemrb.fx` are plain functions and `pub`, those in `gemrb.world` are methods.
The signatures were not compiled, except for those of the probe. The test coder of a slice writes them as stubs first, may add names, and writes them here. Numbers without a file are lines of `EffectQueue.cpp`.

**Where stage 1 ends**

| To | Through | What crosses |
|---|---|---|
| stages 2 to 6 | `dispatch` | each opcode without a handler goes through `not_ported`. The result `Inserted` has no opcode before stage 2 (ACVsDamageTypeModifier), so its place in front of the list is compared with C++ there |
| stage 2 | `World.set_modal`, the layers in `stats_tests.blood` and `item_spells_tests.blood` | they need more opcodes than stage 1 has |
| stage 4 | `apply_spell_at` | the limit of traps is asked by the opcode of the trap |
| WS-14 | `EffectList.saved` | which effects are written to a file |

**What the world makes itself.** `CreateEffect` (307) sets the target 1, a probability up to 100 and a place that is not set. These places of Blood build their effect by hand and leave some of that out:
`combat.blood:78` (`World.cause`), `attack.blood:499`, `modal.blood:363`, `damage.blood:378`, `personal_stats.blood:198`, `death.blood:230`. No test noticed, as the text of an effect in the vectors has neither target nor probability.
With the real queue such an effect has an unknown target, or works in 1 of 100 cases. Slice 1 gives them `made_effect`, and T729 checks them. It is a mistake of the port and has no D number.
`World.cause` has the target 1 if the target is the caster, else 2: the only caller with two actors is the malus of a sneak attack, which hits the attacker in C++ (D1018).

#### Slice 1: list

C++ about 450 lines, Blood about 850, of which 520 are the table of names.

**`opcodes.blood`** (T726), new

- `pub enum Opcode`, `pub struct EffectRules { opcode: Opcode = .None, flags: u8 = 0, text: u32 }`, the constant `OPCODE_NAMES` (FX:403 to 781, IWD:157 to 286, PST:53 to 80), without the two names that are commented out there (FX:496, IWD:260). `text` is `0xFFFFFFFF` where there is none.
- `Rules.effects: Vec<EffectRules>`, filled by `Rules.load` (`Globals::Init`, 65 to 122), names without regard to case. `text` is column 1 of `efftext.2da`, whose last row with the number counts (105 to 117).
- `pub Rules.effect(rules, number: u32) -> EffectRules`: a number of 512 or more is `.None` without flags (D1016).

**`effects.blood`** (T727 to T729, T744), more of `EffectList`

- `LiveEffect.id: u32`, `EffectList.last_id: u32`. `add` and `add_first` give the number. `number_all(mut)`, `place_of(id) -> Option<u64>`, `put_back(mut, fx: LiveEffect)`: writes `fx` to its place, but an effect that has ended in the list stays ended.
- `pub made_effect(opcode: u32, parameter1: u32, parameter2: u32, timing: u16) -> LiveEffect` (`CreateEffect`, 307), and `copy_with(fx: LiveEffect, opcode, parameter1, parameter2) -> LiveEffect` (`CreateEffectCopy`, 363). The copy has the number 0.
- `Rules.unsummon_effect(rules, fx: LiveEffect, now: u32) -> Option<LiveEffect>` (`CreateUnsummonEffect`, 386 to 405): D1010, D1011. None if the game has no `UnsummonCreature` (D1016).
- `count(opcode: Option<u32>, parameter1: Option<u32>, parameter2: Option<u32>, resource: ResRef, source: ResRef) -> u32` (2214). It also counts effects that have ended.
- `order_of(opcode, id: u32) -> u32` (2232), `move_effect(mut, opcode, at: Point)` (2246), `set_sources(mut, at: Point)` (`ModifyAllEffectSources`).
- `remove_parameter2_and_resource(mut, opcode, parameter2, resource)` (1604), `remove_detrimental(mut, opcode, current: u32)` (1538), `remove_expired(mut, now: u32, ahead: u32)` (1626), `remove_non_permanent(mut)` (1647).
- `remove_level(mut, level: u32, flags: u32, kind: u32) -> Vec<u32>` (1658 to 1698): D1012. It returns the kind of each removed effect, so that the world tells the text of `mschool.2da` or `msectype.2da`: `World.remove_level_effects(mut, id, level, flags, kind) needs {files}`.
- `World.dispel(mut, id, dispeller: u32, level: u32)` (1700) and `World.dispels(mut, caster_level: u32, level: u32) -> bool` (`RollDispelChance`, 1716): D1013. One draw for each effect that can be dispelled, also if it has ended.
- `saved(list, rules, now: u32) -> Vec<LiveEffect>` (`Effect::Persistent`, `Effect.cpp:150`; 2189, 2257).

**`text_lists.blood`** in `gemrb.formats` (T730), new

- `pub struct WeightedText { text: u32, weight: u32 }`, `pub read_text_list(name: ResRef) -> Vec<WeightedText> needs {files}` (`SrcMgr.cpp:26`). The entries are stored from the last to the first. A file that is cut off gives the entries it has.
- `World.random_text(mut, texts: [WeightedText]) -> Option<u32>` (`RandomRef`, `SrcMgr.cpp:47`), in `speech.blood`: D1015. One draw, none for an empty list.

**Files for the coders.** Test: `EffectQueue.cpp` 34 to 135, 307 to 455, 1535 to 1732, 2189 to 2275; `Effect.cpp`; `SrcMgr.cpp`; `WorldVectors.h` 850 to 1000 (lists of effects) and 6380 to 6539 (list of sections); `WorldVectorsProjectiles.h` only as the model of a file that is joined; `effects_tests.blood`; `vector_sections_tests.blood` 1 to 90.
Implementation: the same C++ lines; `effects.blood`; `rules.blood` 200 to 290 and 399 to 406; `scratchpad/probe-effects/blood/world/{opcodes,effects}.blood` if it is still there; `formats/{rules,binary}.blood`. The six places above.

**Older tests that change.** Tests that compare a whole `LiveEffect` get the number. Nothing else.

**Vectors.** `WorldVectorsEffects.h` is new. Covered already: `[effect questions]`, `[effect changes]` (T565).

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `effect names in <game>`, eight games | none | each number below 512: name, flags, text | T726 |
| `effect counts` | 7271 | 500 random lists: counts with each part left out, the order, the point, what the four new removals end | T727 |
| `effect levels` | 7281 | 500 random lists with school, kind and level: `RemoveLevelEffects` with all flags, texts, `DispelEffects` with its draws, once for a list without ended effects | T728 |
| `effect copies in bg2`, `effect copies in pst` | 7291 | made effects, copies, unsummon effects of each timing, what a saved game keeps, in bg2 and pst | T729 |
| `lists of texts` | 7301 | files with equal weights, with a weight of 1 each, and a cut off one: the entries, and 40 draws of the list with a weight of 1 each | T730 |
| known: `a dispel at the same level (D1013)`, `the first spell twice (D1012)`, `summoned creatures that vanish in BG2 (D1010)`, `summoned creatures that vanish in PST (D1010, D1011)`, `weights of texts (D1015)` | 7282, none, none, none, 7302 | the inputs above that reach the defects | T728 to T730 |

#### Slice 2: resistances

C++ about 420 lines, Blood about 350.

**`fx/resistances.blood`** (T731 to T733), new

- `pub enum Result { Aborted, Applied, Permanent, NotApplied, Inserted }` (`FX_*`, `EffectQueue.h:20`), which slice 3 uses too.
- `resist(mut, mut fx: LiveEffect, target: Option<ActorId>) -> Option<Result> needs {files}` (`CheckResistances`, 1081 to 1118). None means that the effect goes on. The order is: probability, level or dice, no target, antimagic, immunity, magic resistance, saving throws.
- `owner_chance(world, mut fx, owner: Option<ScriptableRef>)` (1150 to 1155): a lowest chance of 100 with an actor as owner makes the highest chance the number of one of his stats. Added by the test coder, so that T731 can check it here. Slice 3 calls it before `resist`.
- `is_out_of_level(mut, mut fx, target) -> bool` (`CheckLevel`, 690 to 733): an effect with the flag `DICED` rolls its dice here, after the caster level was added for `is_variable`.
- `opcode_immunity(world, fx, target) -> Option<Result>` (746 to 764): `Protection:Opcode` gives `NotApplied`, `Protection:Opcode2` gives `Aborted`.
- `resists_magic(mut, fx, target) -> bool` (954 to 994): in IWD2 a d20, else the random value of the effect. The sequencer of BG2 is the exception of 1107.
- `saves(mut, mut fx, target) -> bool needs {files}` (997 to 1079) over `World.saving_throw`: D1005. `World.specialist_bonus(actor, school) -> i32` (`Actor.cpp:612`). A shift by more than 26 gives no bonus.

**`fx/targets.blood`** (T734), new

- `is_targeted(mut, owner: Option<ScriptableRef>, target: ActorId, value: u32, kind: u32, fx: LiveEffect) -> bool needs {files}` (`CheckIWDTargeting`, 2382 to 2521): D1014, D1016, D1019. The rows of `Tables.spell_protections` are kept in `Rules.spell_protections`. A stat of 256 or more, or an actor without an area for a count of creatures or the kind of the area, fits nobody. A row that names itself is false after 8 steps.
- `World.relation(owner, target) -> u32` (`EARelation`, `Core.cpp:221`), `World.count_summons(area, flags, sex) -> u32` (`Map.cpp:1621`), `compares` of `spawns.blood:354` with all relations of `DiffCore` (`GSUtils.cpp:1909`).

**Files for the coders.** Test: `EffectQueue.cpp` 690 to 775, 954 to 1118, 2360 to 2521; `Effect.h`; `GSUtils.cpp` 1909 to 1937; `WorldVectorsCombat.h` 320 to 360 and 565 to 600 (`FullEffects`, `CombatFiles`); `WorldVectors6.h` 40 to 110 (`InGame`, `GiveEffect`); the tests of saving throws in `combat_tests.blood`.
Implementation: the same C++ lines; `combat.blood` 74 to 230 and 755 to 881; `levels.blood` 260 to 330; `area_queries.blood` 50 to 100; `stats.blood` 40 to 50 and 570 to 580; `formats/rules.blood` 170 to 210; `fx/package.blood`.

**Older tests that change.** None. `package.blood` of the world gets `gemrb.fx` in `test_deps`.

**Vectors.** Covered already: the saving throws themselves (`[saving throws with bonuses in …]`, `[attacks and saving throws in …]`), the rows of `splprot.2da` (`[<game> protection]` in `tables.txt`), `BonusAgainstCreature`. A handler of the section stands for the opcode and writes down that it was reached.

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `effect chances and dice in <game>`: bg2, iwd2, pst | 7311 | random value against both limits, stat of the owner for a limit of 100, levels, dice with and without the caster level: reached or not, parameter 1, half damage, draws | T731 |
| `effect resistance in <game>`: bg2, iwd2, pst | 7321 | immunities, antimagic, magic resistance, own spells, worn effects, sequencer: result, texts, draws | T732 |
| `effect saves in <game>`: bg2, how, iwd2, pst | 7331 | each kind of saving throw, schools, specialists, druids, evasion, half damage, only positive amounts | T733 |
| `effect targets in <game>`: bg2, iwd, iwd2 (bg2ee reads the same table as bg2, and the repository has no `clastext.2da` for it) | 7341 | each row of the table with several actors, owners, areas, hours and chapters, and 14 more rows for the relations that the table does not have. The evasion of IWD2 is left out (D1014), and the moral alignment without a person as owner (D1019) | T734 |
| known: `half of a loss (D1005)`, `evasion against reflex (D1014)`, `alignment without an owner (D1019)` | none | negative amounts; a thief and a monk with different numbers for will and reflex; each alignment | T733, T734 |

#### Slice 3: queue

C++ about 480 lines, Blood about 400.

**`fx/queue.blood`** (T735 to T738), new

- Tables of the timing modes (251 to 305): `is_relative`, `kind_of` (permanent, delayed, limited), `triggered`, `is_removable`. A mode that does not exist ends the effect (D1016).
- `apply_effect(mut, mut fx: LiveEffect, owner: Option<ScriptableRef>, target: Option<ActorId>, first: bool, resistance: bool = true) -> Result needs {fx}` (1130 to 1287). In this order: ended or unknown (`NotApplied`, also for a timing that does not exist); the first application (place, chance by a stat of the owner, `resist`, `attacked_by`, `prepare`); triggered or expired; no handler; no target; stacking, which gives `Applied` and changes nothing; the text; the handler; what the result does to the timing.
  D1006, D1007, D1008. D1006 asks for an effect before `fx.id` in the list, or for any if `fx.id` is 0.
- `prepare(world, mut fx)` (1168 to 1198): D1017. No test calls it, so its shape is free.
- `apply_all(mut, id: ActorId) needs {fx}` (`ApplyAllEffects`, 431): by numbers, with `put_back`. Effects with the flag `REINIT` get `first_apply = 1` and nothing else (D1009).
- `clean_up(mut, id)` (`Cleanup`, 446).
- `add_effect(mut, fx: LiveEffect, owner: Option<ScriptableRef>, target: Option<ActorId>, at: Point) -> Result needs {fx}` (458 to 650): caster, source, caster level, the ten kinds of targets. Loops take their ids first, from the last actor to the first (D1016). The effect joins the list of its target if it has not ended, in front for `Inserted`.
  Place and source are only set if they are (-1, -1) (`Effect.cpp:13` to `24`). The copies of a loop get the place of their target.
  A number that `fx` has from another list says nothing here, so the copy starts with 0 (T736).
- `add_all(mut, effects: EffectList, owner, target: Option<ActorId>, at) -> Result needs {fx}` (657 to 687): one draw from 0 to 99, `roll_saves` of the target, then each effect until one gives `Aborted`.
- `affect_in_range(mut, effects, owner, area: AreaId, at, ids: u32, value: u32, range: u32, except: Option<ActorId>) needs {fx}` (`AffectAllInRange`, 2310). The sight goes from tile to tile (2328, `can_see_tile`), not from point to point as in `actors_near`, and the last actor comes first.

**`effects.blood`** (T736): `EffectList.add`, `add_first` and `number_all` never give a number that is in the list, also if `last_id` is behind it. Lists that are a part of another one (`projectile.blood:764`, `explosion.blood:184`) have such numbers.

**`fx/dispatch.blood`**: `dispatch(mut, opcode: Opcode, mut fx, owner, target: Option<ActorId>) -> Result needs {fx}`, with `not_ported` for all names but three.
**`fx/basics.blood`**: `generic(…) -> Result` for Protection:Creature (FX:3556), which gives `Applied`, and `fatigue(…) needs {all}` for FatigueModifier (FX:3424), which gives `Permanent`.

**Files for the coders.** Test: `EffectQueue.cpp` 236 to 305, 407 to 687, 1120 to 1287, 2310 to 2333; `EffectQueue.h` 60 to 200; FX:3424 to 3432, 3556; `WorldVectors.h` 296 to 362 (what is replaced while `recording`) and 540 to 620; `fights_tests.blood` 1 to 130; `probe-effects/blood/fx/fx_tests.blood` for the layer.
Implementation: the same C++ lines; `probe-effects/blood/fx/{fx,dispatch,handlers}.blood`; `attack.blood` 55 to 100 (`attacked_by`); `area_queries.blood` 125 to 176; `party.blood` 55 to 75; `stat_changes.blood` 55 to 150; `overhead.blood` for texts over a name.

**Older tests that change.** None.

**Vectors.** Only the three opcodes that have handlers, and numbers without a name. ApplyEffectItem comes in slice 4.

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `effect timing in <game>`: bg2, pst | 7351 | each timing mode, first and not first, durations 0, 1 and long ones, simple durations: result, timing, duration, second delay, `first_apply`, texts | T735 |
| `effects over time in <game>`: bg2, pst | 7361 | lists of up to 8 effects, 6 refreshes with the clock going on: the whole list and the fatigue after each, then the clean up | T736 |
| `kinds of targets` | 7371 | the ten kinds and unknown ones, owner an actor, a door, a container or nobody, with an area and a party: who has the effect, its caster, source, place and level. `known` where C++ needs an owner (D1016) | T737 |
| `lists of effects on a target` | 7381 | up to 5 effects, some of which abort: the result, the draws, who has what, and all in range | T738 |
| known: `effects that do not stack (D1006, D1007)`, `a protection from a text (D1008)`, `effects that start again (D1009)`, `very long effects (D1017)` | none | effects of one source, texts with each protection, effects that start, end and wait, lengths around 32 bits | T735, T736 |
| known: `half without a saving throw (D1145)`, `the first spell without a source (D1146)`, `a sequencer that is resisted (D1147)` | 7321 for the last | corrections of slices 1 and 2 | T745 to T747 |

T735 and T737 also have the cases of D1016, which end C++: a timing of 200, an opcode of 600, no area, and somebody who leaves during the loop. They have no lines, and D1016 has its entry in `BLOOD_ONLY` of T625 since slice 1.
The tests are in `blood/world/effect_queue_tests.blood`, with the layer `TiedEffects`. The sections run opcodes 93, 100 and 400 (without a handler) with invented texts. The generator gives 400 a name, as C++ ends without one when such an effect is resisted (D1148, in `BLOOD_ONLY`). A handler that adds effects during a refresh comes in slice 4, so only T743 sees that the loop reaches them.

#### Slice 4: services

C++ about 200 lines, Blood about 250.

**`fx/fx.blood`** (T739 to T743). `{fx}` is the whole row of the queue. The functions of the service `Effects` have its signatures in `services.blood`.

- `apply_all`, `clean_up`: those of the queue.
- `apply(mut world, effects, target, caster: Option<ScriptableRef>, at) needs {fx}`: `add_all`, where the target 0 is nobody. It asks for no protections. Most callers stand for a plain `AddAllEffects` or have asked in `World.apply_list`,
  and a second question would count protections down twice and lose the draw of an empty list.
- `apply_queue(mut world, effects, target, caster: Option<ScriptableRef>, at) -> i32 needs {fx}` (`ApplyEffectQueue`, `Interface.cpp:3714`): resisted as a whole is 0. Thrown back is -1 and hits the caster, but 0 if he is no actor, and the target if there is no caster.
  Else 1. Always 0 if `add_all` gives `NotApplied`.
- `apply_spell(mut world, name, target, caster: Option<ScriptableRef>, level) needs {fx}` (3661): `World.spell_effects`, whose effects for the caster come first, then the others, both through `apply_queue`. An empty list draws nothing. If the caster is no actor, those for him reach nobody, but take their draw.
- `apply_spell_at(mut world, name, area, at, caster: ScriptableRef, level) needs {fx}` (3675): `World.launch_spell_at`.
- `undo_spell(mut world, name, target) needs {fx}` (`RemoveAllEffects`, `EffectQueue.cpp:1424` to 1473): ends the effects of the source, then takes back the permanent ones of the first ability whose opcode has `SPECIAL_UNDO`, without resistances (D1004).
- `add_equipping(mut world, effects, target) needs {fx}` (`Actor::AddEffects`, D1149): `add_all` with the wearer as owner. `remove_equipping(mut world, target, slot: i32) -> bool needs {files}`: `World.remove_equipping_effects`, with -1 for all.
- `load_effect(world, name: ResRef, level: i32, at: Point) -> Option<LiveEffect> needs {files}` (`Interface.cpp:3734`): -1 keeps the power, 0 is 1. The world has the flag for `Effect.normalize`, and `first_apply` of the file is not taken. The cache of `GameData.cpp:211` is left out, as the result is the same.
- `apply_copy(mut world, fx: LiveEffect, name: str, owner: Option<ScriptableRef>, target: ActorId, parameter1: u32, parameter2: u32) needs {fx}` (`Actor::ApplyEffectCopy`, `Actor.cpp:11665`): without chance, levels, saving throws and magic resistance,
  but through `apply_queue`, so protections and bounces still count. An unknown name does nothing.

**Callers in `gemrb.world`.** `items.blood` (the effects of a thing on its wearer), `combat.blood` (`World.cause`) and `modal.blood` (turning undead) stand for `ApplyEffect` and `ApplyEffectQueue`, so they go through `World.apply_list` instead of `Effects.apply`.
`casting.blood` (`World.begin_cast`) leaves out `Effects.apply` if the spell itself has no effects for the target. `AddAllEffects` still draws there, and rolls the saving throws (`Scriptable.cpp:1395` to 1402), so the question has to go.
`Inventory.find_item` gets `pub`.

**`fx/basics.blood`**: `apply_effect_item(mut world, mut fx, owner, target) needs {files}, Effects` (FX:5466): if the target has the thing `resource`, it calls `Effects.apply_spell` with `resource2` and gives `NotApplied`, else `Applied`. Bags do not count.
This is the nested call: a refresh runs `apply_all`, the handler casts through the service, the spell adds effects to the list that is being walked, and the loop reaches them in the same refresh.

**Files for the coders.** Test: `Interface.cpp` 3655 to 3750; `EffectQueue.cpp` 1424 to 1473; `Actor.cpp` 2700 to 2718 and 11660 to 11680; FX:5460 to 5476; `WorldVectors.h` 296 to 362; `fights_tests.blood` 20 to 130; `stats_tests.blood` 125 to 185.
Implementation: the same C++ lines; `services.blood`; `spells.blood` 283 to 392; `casting.blood` 580 to 595; `spellbook.blood` 525 to 550; `inventory.blood` 500 to 530; `formats/effect.blood`.

**Older tests that change.** `Struck.undo_spell` (`fights_tests.blood:39`) calls `gemrb.fx.undo_spell` and then puts the fatigue of C++ in, with D1004 in its comment. `Undoing` (`stats_tests.blood:137`) names D1004 and stays until stage 2.
The committed lines with a fatigue of -1 (sections `refreshing in how` and `refreshing in iwd` among them) do not change.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `effects of spells` | 7391 | spells of the resources on others, on the caster, thrown back, resisted, from a door, at a place with a projectile, cast, and one effect through `apply_queue`: lists of all, draws, projectiles | T739 |
| `effects of things` | 7411 | things put on and taken off, one slot and all, with protections: lists and fatigue after one more refresh (D1149) | T741 |
| `effects from files` | 7421 | EFF files at the levels -1, 0 and 5, copies on an actor who resists all | T742 |
| `effects that cast` | 7431 | ApplyEffectItem with and without the thing, first of three effects and last, its spell with a fatigue effect: what else changes the list while the spell works (effects end, two come in front): the list and the fatigue after each of 4 refreshes | T743 |
| `spells without a caster or a level` | 7392 | `apply_spell`, also behind ApplyEffectItem, by nobody, a door or a person, at the levels -3 to 12, on somebody with protections: lists of all, draws. Added after review round 1 | T739 |
| known: `permanent changes that end (D1004)` | 7401 | FatigueModifier with both kinds and the numbers 0, 3 and -3 | T740 |
| known: `a thing that is put on counts twice (D1149)` | 7411 | the fatigue when a thing is put on, and after the next refresh | T741 |

The files are in `gemrb/tests/resources/effects/`: eleven SPL (seven of them for T740), two EFF and two ITM. `make.py` there writes them, and `REUSE.toml` has their licence. The generator and the Blood tests read the same ones.
The tests are in `blood/world/effect_services_tests.blood`. No handler of stage 1 puts effects in front of a list, so T743 does it behind the spell, in C++ through the hook `appliedSpell` and in Blood in `TiedEffects.apply_spell`.

**Unsure, ported as it is.** The list is in `migration/blood/ws-12-effects.md`, "Open points". New ones go there too, and none stops a slice.

