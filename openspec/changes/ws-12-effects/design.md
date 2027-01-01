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

Each stage starts after the one that the column "After" names is ticked in `tasks.md`. Since 2027-01-01 stage 7 follows stage 4, and the stages 5 and 6 wait for the phases 3 and 4 of `migration/blood/03-phases.md`.

| Stage | C++ | After | Files in Blood | Oracle |
|---|---|---|---|---|
| 1 queue | `Effect.*`, `EffectQueue.*`, `EffectMgr.h`, `SrcMgr.*` (about 3,300 lines), three opcodes | | `fx/{fx,queue,resistances,targets,dispatch,basics}.blood`, `opcodes.blood`, `effects.blood`, `formats/text_lists.blood` | new sections in `WorldVectorsEffects.h`, and those of WS-11 |
| 2 opcodes up to 0x70 | FX:862 to 3761, 115 handlers | 1 | `fx/{stats,states,harm,cures,looks,things,summons}.blood` | one section for each group, on an actor of the fixture |
| 3 opcodes 0x71 to 0xe6 | FX:3762 to 6447, 115 handlers | 2 | `fx/{protections,bodies,movement,spells,familiars}.blood` and more of the above | the same |
| 4 opcodes from 0xe7 | FX:6448 to 8686, 103 handlers | 3 | `fx/{contingencies,copies,area}.blood` and more of the above | the same |
| 5 Icewind Dale | IWD, 3,372 lines | 7, in phase 3 | `fx/{iwd_harm,iwd_auras,iwd_states,iwd_feats}.blood` | the same, without game data |
| 6 Planescape and leftovers | PST, 1,256 lines | 5, in phase 4 | `fx/{pst,pst_overlays}.blood` | the same, without game data |
| 7 ticks and game files | `Trace.cpp:336` to 406 | 4 | tests only, and what they show | sections in `world_ticks.txt`, and tests with the tag `game` |

### Stage 2

- **C++:** FX:862 to 3761 with the helpers before 980 (`HandleBonus` 876, `HandleMainStatBonus` 895, `PlayRemoveEffect` 934, `Resurrect` 942, percentage damage 960). 3761 to 3762 is a clean cut. The handlers of 0xf1, 0x118 and 0x74 stand in these lines and come here, those of 0x6d, 0x7e, 0xaf, 0xb0, 0xb9 and 0xfb do not.
- **Fills in:** nothing new of the service. Damage, death and stats now call `apply_all` with real changes. The slices, the vectors and what each handler does after a nested call are in the section "Stage 2" at the end of this file. New helpers of the world: `HandleFxBonus` of the armor class and to hit (`CombatInfo.cpp:154`, 278), adding icons, setting spell states, `HackColorEffects` (EQ:2176), `MaybeTransformTo`, `SummonCreature` (`Interface.cpp:1704`), a script in a slot.
- **From WS-11:** `modal.blood:69` (`Effects.undo_spell`), the glow of a weapon, bonus slots, the layers `Undoing` and `item_spells_tests`.
- **Defects:** D1020 to D1044 and D1153. All were confirmed by reading the lines, and none was dropped. The table is in `proposal.md`, and the slices and the runs are in the section "Stage 2" at the end of this file.
- **Open points:** 30 to 51 in `migration/blood/ws-12-effects.md`, first the poison "per second" that is multiplied by the seconds of a round (1977).

### Stage 3

- **C++:** FX:3762 to 6447.
- **Fills in:** `SummonCreature` is there, `GetResRefFrom2DA` and `GetListFrom2DA` (`Interface.cpp:4121`, 4141) come. Reading an effect from a file is there from stage 1. New: polymorph with its cache, familiars, knock, teleport of one actor, `shtable`. The five slices, the vectors, what each handler does after a nested call and what waited for this stage are in the section "Stage 3" at the end of this file.
- **From WS-11:** `actor_loader.blood:142`, the stat 204 of DisableButton, and the tests for D989, D991 and D994 before the first cast.
- **Defects:** D1045 to D1069 and D1162 to D1166. D1045 to D1056 were confirmed by reading the lines, and none was dropped. D1052 is worse than it looked: if the empty name is chosen, everything that the target carries goes at the end of the effect. The table is in `proposal.md`.
- **Open points:** 74 to 97 in `migration/blood/ws-12-effects.md`, and the balance of D1056, which the user can take back.

### Stage 4

- **C++:** FX:6448 to 8686, and the functions of the core that these opcodes call: `GetNearestEnemyOf`, `GetNearestOf` (`GSUtils.cpp:1950`, 1994), `GetRandomEnemySeen`, `DisplayTrackString` (`Map.cpp:3471`, 3385), `RestoreSpellLevel`, `CopySelf`, `CheckPuppet` (`Actor.cpp:9333`, 10707, 2638).
- **Fills in:** the rest of the above, removing map notes, a copy of an actor with all that he has, puppets, and a mark for an effect whose handler goes on after a nested call (`is_working`). The five slices, the vectors, what each handler does after a nested call and what waited for this stage are in the section "Stage 4" at the end of this file. 0xe8 (6457 to 6713) with 0xea and 0x100 to 0x102 is a slice of its own.
- **From WS-11:** `death.blood:240` with ProjectImage (6836), `stats.blood:407` with PuppetMarker (6890), and the short rest (`rest.blood:455`).
- **Defects:** D1070 to D1094 and D1172 to D1180. D1070 to D1090 were confirmed by reading the lines, and none was dropped. D1077 is corrected in both places. The table is in `proposal.md`.
- **Open points:** 104 to 143 in `migration/blood/ws-12-effects.md`. 101 is settled in slice 2. Level drain (D1056), slow poison (D1086) and the order of a short rest were decided by the user.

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

### Stage 2

Four slices, in this order: **stats** (first the new timing, then everything that changes a number), **states** (states and what cures them), **harm** (damage, death, raising, poison, disease, dispels, turning), **things** (looks, persons, slots, things, summons).
The abbreviations are those of stage 1. `Result` is that of `gemrb.fx`. Every handler has the shape of "Data model", so only its name stands here: `name (C++ lines)`. "Permanent" and "Applied" are its results. Numbers without a file are lines of `FXOpcodes.cpp`.
The signatures were not compiled. The test coder of a slice writes them as stubs first, may add names, and writes them here.

| Slice | Handlers | C++ lines | Blood, about | Files in `blood/fx` |
|---|---|---|---|---|
| 1 stats | 50 (one is there: FatigueModifier) | 850, and 60 of `CombatInfo.cpp` | 650 | `queue.blood`, `stats.blood` |
| 2 states | 25 | 650 | 600 | `states.blood`, `cures.blood` |
| 3 harm | 12 | 580 | 550 | `harm.blood`, `cures.blood` |
| 4 things | 28 | 520, and 170 of `Interface.cpp` and `EffectQueue.cpp` | 600 | `looks.blood`, `things.blood`, `summons.blood` |

**Where stage 2 ends**

| To | Through | What crosses |
|---|---|---|
| stages 3 to 6 | `dispatch` | the arm `not_ported` keeps every opcode from 0x71 on. Effects that a handler of this stage makes with such an opcode join the list and change nothing: `AnimationStateChange` (sleep), `AvatarRemovalModifier` (summons), `Item:Remove` after a delay works |
| stage 3 | `Icon:Display`, `State:Hold*` | the cures of this stage remove them by their number. The icon itself comes with its opcode, and with it the layer `Enchanted` can go |
| stage 3 | the place after a teleport | unsure 28 and finding 8 (`u11`). `Resurrect` moves its target between areas, but no spell of the vectors has a second effect behind it that asks for the place |
| stage 5 | `SetSpellState`, `EXTSTATE_*`, `RemoveSpell` of the seven eyes | the helpers are public after slice 2, the eyes themselves are IWD |
| WS-13 | `World.named_action` | `State:Panic` makes its action by name, as `World.panic` does |

**The vectors of this stage.** A new file `blood/e2e/WorldVectorsOpcodes.h`, included in `WorldVectors.h` behind `WorldVectorsEffects.h`. Its `OpcodeVectors(file)` is called at the end of `EffectVectors`, and its `KnownOpcodes(file)` at the end of `KnownEffects`, so that new sections stand behind `spells without a caster or a level` and behind `a thing that is put on counts twice (D1149)`.
A slice adds its sections at the end of both functions. That is the order in which the generator writes them.
One form for nearly all sections, so that no branch needs a line of its own:

- `OpcodeWorld(game)`: `EffectWorld` with a member of the party ("who", human, fighter 7, strength 16, all abilities 10 to 16, hit points 40 of 60), an enemy mage of level 10 ("other") at 40 pixels, and a neutral person. The hour is `EFFECT_TIME`. `appliesLists` is on, as the handlers cast and copy.
- One case: draw the opcode by its **name** (`OpcodeNumber`, a name that the game does not have is skipped after its draws), the parameters, the timing out of 0, 1, 2, 9, 4 (delay) and 7, and what the target had before (stats, states, 0 to 3 other effects). Then `AddEffect`, and 3 refreshes after 0, 7 and 60 ticks.
- Slice 1: `OpcodeTime` draws one of the timings 0, 1, 2, 9, 4 and 7, `InList` puts more effects of the opcode straight into the list, and `OpcodeSteps` writes a line after the application and after refreshes at 0, 7, 60 and 61 ticks. In Blood `picked_time`, `in_list` and `opcode_steps`.
- One line for each step: result of the first application, then `OpcodeFacts(before)`: random draws, `OpcodeEffects` (`QueuedEffects`, and behind each effect the parameters 3 to 6, is_variable, the dice, the resource and the source if they are not 0 or empty), and `Changed(before)`: each of the 256 stats whose base or modified value is not that of the same person before the case, as `stat=base/modified`, the seven parts of the armor class and the eight of to hit if they changed, the icons, the spell states as numbers, and the events (texts, sounds, actions).
- An input that reaches a defect with a D number is not drawn in these sections. It has its own section `known: ...`, all of whose lines the test undoes or replaces. Each such exclusion is a line in the comment above the section.
- `SavedPerson` is somebody at one moment. `Changed` compares with it, and its `Restore` begins the next case: no effects, actions and triggers, the stats, armor, icons and states of before, no check of the hit points that waits. The header of `WorldVectorsOpcodes.h` has the words of a line.
- In Blood these are `saved_person`, `restore_person`, `changed_person`, `opcode_effects`, `opcode_facts`, `opcode_world` and `opcode_effect` in `blood/world/opcode_stats_tests.blood`, which the tests of the other slices use too, as they are in one package.

Existing sections cover what the services below the handlers do, so no new section repeats it: `damage in`, `more damage in`, `what damage does in` (World.damage), `more deaths in`, `the fallen in`, `reactions to a death in` (World.die), `resurrections in`, `the fallen who are raised in` (World.resurrect), `turning undead in`, `the start of a panic`, `what a panic does`, `the end of a charm`,
`attacks with haste`, `changes of stats in` (limits and reactions), `effect levels`, `a dispel at the same level (D1013)`, `effect copies in`, `bonus slots of worn items`, `bonus slots that end`, `changes of all colors that stand still`, `particles`, `slots of the party`, `carrying ...`, `more special attacks in`. The new sections only compare which service a handler calls, with which numbers, how often, and what it leaves in the list.

#### Slice 1: stats

C++ about 910 lines, Blood about 650.

**`queue.blood` and `blood/world/effects.blood`** (T748, T749), before any handler

- **The handler:** `State:Stun` with the second parameter 2 (`power_word_stun_iwd2`, 2376 to 2395, called in 2419 to 2424). It sets the timing 0x1000 and an end of 1 to 4, 2 to 8 or 4 to 16 rounds from now, and gives `Applied`.
- **How it comes to its first application in the refresh in which its time is over:** with the timing 7. `kind_of` is delayed, `is_relative` is false, so the duration is an absolute time. Until then the queue gives `NotApplied` before the handler, and `first_apply` stays 1. At its time `triggered(7)` is `JUST_EXPIRED`, and the handler runs.
- **How the test shows the difference:** hit points 40, 90, 140 and 160, the effect with the timing 7 and an end in 10 ticks. Refreshes at 0, 10, 11, one tick before and one after the rolled end, and a `clean_up` after each. In C++ the actor is stunned (`STATE_STUNNED`, `IE_HELD` only in the refresh of the roll, the icon) until the rolled end, and the entry has the timing 4096.
  Blood today writes `JUST_EXPIRED` back, so the state is there for one refresh and the entry is gone after the clean up. 160 hit points give `NotApplied` in both.
- **Correction:** `LiveEffect.is_over: bool = false`, set by `apply_effect` on `fx` if it is the queue itself that gives `JUST_EXPIRED` for the time, before the first `put_back`, and cleared on `fx` when the handler is back. `EffectList.put_back` keeps an entry ended if its timing is `JUST_EXPIRED` **and `is_over` is false**:
  only the queue sets the mark, so whatever ended a live entry during the handler (`expire`, `remove_level`, `dispel`, a handler itself as in D1150) wins over the timing that the handler gives. A function that ends effects passes over an entry that is over already, as in C++. `is_over` is not saved and not in `QueuedEffect`.
- A nested refresh of an entry that is over finds `JUST_EXPIRED` and does nothing, as now.
- T749: a real refresh inside of the handler of an effect that ends by its time (finding 6 of review 2): the timing 7 with `ApplyEffectItem` and `ECAST` with the change 4 of `TiedEffects`: one cast. And on the list itself, as no opcode of this stage does both and `dispatch` has no place for a handler of a test: a live entry that `remove_opcode` ends stays ended when `put_back` brings a live timing, and an entry with `is_over` takes it. This half is without C++.

**`blood/world/stats.blood`, `modal.blood`** (T750 to T753)

- `Actor.set_natural_armor(mut a, value: i32)`, `Actor.set_deflection(mut a, value: i32)` (it replaces what is there, as the default of `mod` in `CombatInfo.h:35` is 1), `Actor.change_armor(mut a, rules: Rules, amount: i32, permanent: bool)` (`CombatInfo.cpp:108`, 117, 154: in a game with `REVERSE_TOHIT` the amount is subtracted. Permanent changes the natural part and the base stat).
- `Actor.set_base_to_hit(mut a, value: i32)`, `Actor.add_to_hit(mut a, value: i32)`, `Actor.change_to_hit(mut a, rules, amount, permanent)` (228, 267, 278). All end in `sum_armor` and `sum_to_hit`, which stay `priv` and plain. In the third edition the effects on the chance to hit do not add up (`SetBonusInternal`, 21 to 45), but those on the generic armor do.
- `Actor.set_spell_state(mut a, state: u32) -> bool` (`Actor.cpp`, `SetSpellState`: true if it was set already, or does not exist), and `pub` for `Actor.show_icon` and `World.is_in_cutscene`. Nothing in the port gives `spell_states` its length yet. In C++ it is at least 6 words, or as many as the highest number in `splstate.ids` needs (`Actor.cpp:2290` to 2301).
- `World.set_modal(mut world, id, state, force) needs Effects`: `Effects.undo_spell(mut world, source, id)` in place of `remove_source` (`Actor.cpp:6603`), outside of the closure of `modify_actor`. The callers `death.blood:115`, `movement.blood:538`, `attack.blood:141` and `rest.blood:445` and theirs get `needs Effects`. The `shortcut:` in line 69 goes.

**`fx/stats.blood`**

- `by_timing(mut world, fx, target, stat: u32) -> Result needs {files}, Effects, GuiRules`: `adjust_base` if the timing is `PERMANENT`, else `adjust_stat`; `Permanent`. A kind of change from 11 on changes nothing. `fatigue` moves here from `basics.blood` and is one call of it.
  The opcodes: Acid-, Cold-, Fire-, Electricity-, MagicalFire-, MagicalCold-, Slashing-, Crushing-, Piercing-, MissilesResistance (2066 to 2115, 3325 to 3388), OpenLocks, FindTraps, PickPockets, Intoxication, Tracking (3391 to 3454), StrengthBonus (3467, D1029: `Permanent` only if it changes the base, else `Applied` as in C++), MoraleBreak (3635).
- `in_list(mut world, fx, target, stat) -> Result`: always `adjust_stat`, `Applied`: MagicDamageResistance (2118), Stealth (2686), Level (3457), DamageBonus outside of the Icewind Dales (3008).
- `ability(…, stat)` (1264, 1344, 1526, 1719, 2340, 2476) with `ability_bonus(world, fx, target, stat) -> u32` (HandleMainStatBonus, 895, D1022): the value to add, without a write into the effect. `strength` (D1021), `dexterity` with its die, `charisma` with its dice and the undoing of its spell in PST (D1034).
  The dice are `world.tables.spell_ability_die(world.active_class(actor), 0, 1 or 2)`, which exists.
- `armor_class` (980 to 1036, D1039): `Inserted` for the kind 16, else `Permanent`, `Applied` if a shield or a weapon for two hands stops it. `attacks` (1039), `to_hit` (2551, D1031), `damage_bonus_by_kind` (3024), `saving_throw(…, stat)` (2139 to 2181, subtracts with `REVERSE_TOHIT`).
- `lore` (1804), `luck` (1823), `morale` (1845), `most_hit_points` (1645), `spell_failure` (2695), `alchemy` (2736), `spell_duration` (3540), `stun` (2397, with the part above) and `cure_stun` (2437, compared with the other cures in slice 2). `stun` is the first user of `loses_eye`, which slice 2 describes, so slice 1 writes it into `fx/states.blood`.
- `immunity(…, bits)` (3317, 3565), `level_immunity` (3572, D1042). The 23 names of `fx_generic_effect` (3558) join the arm `generic()` in `dispatch`: ACVsCreatureType, AnimationOverrideData, CantUseItem, CantUseItemType, CastSpellOnCriticalHit, CastSpellOnCriticalMiss, ChangeCritical, CriticalMissModifier, DamageVsCreature, DisableRest, EnchantmentBonus, EnchantmentVsCreatureType, HLA, IgnoreReputationBreakingPoint, MinimumBaseStats, Protection:Animation, SaveVsSchoolModifier, SetMeleeEffect, SetRangedEffect, SpellFocus, SpellResistance, ToHitVsCreature. Protection:Creature is there.

**Rule 2, `fx` after a nested call.** `adjust_base`, `adjust_stat` and `change_base` react (constitution, levels, morale, hit points), and a reaction reaches `Effects` through deaths, abilities of classes and `undo_spell`.
`most_hit_points` sets `is_variable` before it changes the base, and calls `put_back` before that. `charisma` clears the source, calls `put_back`, undoes the spell and gives the source back. `strength` and `dexterity` write the rolled number and `put_back` before the change. All others read `fx` before the call and not after it.

**Defects.** D1021 (2346 to 2371), D1022 (895 to 932), D1029 for the strength bonus (3470), D1031 (2570), D1034 for charisma (1269 to 1276), D1039 (989 to 994), D1042 (3576 to 3578). What Blood does is in `proposal.md`. The rules that need more than a sentence:

- D1021: the kind stays 3 and `parameter4` is 1 after the roll, so that the die is rolled once and a saved effect knows that it has rolled. In the games with `IWD_MAP_DIMENSIONS` but without `RULES_3ED` (IWD2 has both flags, and no such limit) the amount of a refresh is the smaller of the roll and `max(0, 18 - strength)`, taken anew each time, and a strength of exactly 18 after that gets the column 2 of `clssplab` as its exceptional strength, if that is more than it has.
  Without that flag there is no limit, but the exceptional strength counts too. Permanent effects do both to the base.
- D1022: of all live effects of the opcode with the kind "add" that are not permanent, only the first one with the highest amount above 0 and the first one with the lowest amount below 0 count, all others add 0. An effect that is not among them adds only what it has more than the best one there: one that is not in the list yet (`id` 0), and one whose time is over in this refresh, which still counts in its last refresh as in C++. So the best ones are taken from the effects whose time is not over **now**, as the loop may not have reached such an effect yet. Nothing is written into an effect. Only with `RULES_3ED`. Two of the best ones that end in the same refresh are not covered. C++ also sets a single malus of -1 aside, as `CountEffects` takes -1 for any amount. In Blood it counts.

**Files for the coders.** Test: 862 to 932, 980 to 1061, 1264 to 1291, 1344 to 1356, 1526 to 1544, 1645 to 1731, 1804 to 1864, 2066 to 2181, 2340 to 2446, 2476 to 2488, 2551 to 2579, 2686 to 2752, 3008 to 3053, 3317 to 3475, 3540 to 3583, 3635 to 3643; `CombatInfo.cpp` 80 to 300; `EffectQueue.cpp` 1140 to 1270; `WorldVectorsEffects.h` 1 to 60 and 608 to 780; `effect_queue_tests.blood` 1 to 115.
Implementation: the same C++ lines; `fx/{queue,basics,dispatch}.blood`; `effects.blood` 1 to 160; `stat_changes.blood` 40 to 280; `stats.blood` 220 to 240, 400 to 500 and 575; `modal.blood` 60 to 110; `formats/rules.blood` 72.

**Older tests that change.**

- `stats_tests.blood:139` (`Undoing`): `undo_spell` calls `gemrb.fx.undo_spell` and puts the fatigue of C++ (0xFFFFFFFF, D1004) in for FATIIMM, as `Struck` in `fights_tests.blood:39` does. The copy of the opcode in it goes. The committed lines stay.
- `effect_queue_tests.blood`, T735 "the list has the new timing before the handler works": the entries of an effect whose time is over also have `is_over`.
- Tests of `World.set_modal` tie `Effects`. T740 and the undoing of a modal spell: a new case, not a changed one.
- `learning.blood:45`: `kit != 0 &&` goes (finding 7), no test changes.
- New, not changed (T773): the refresh after a thing is put on compares with the stats before it (`s5`), with a ring with ConstitutionModifier, whose stat has a reaction; and the old spell states do not count when a thing is put on (`u15`). Both in `effect_services_tests.blood`, the ring from `make.py`.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `a stun that begins with a delay in {bg2,iwd2}` | 7441 | hit points 40, 90, 140, 160 and 0 to 200 drawn, the timings 0, 4 and 7, a second stun in the list: the common form with 8 refreshes and clean ups | T748 |
| `opcodes of numbers in {bg2,how,iwd2,pst}` | 7451 | every opcode of `by_timing`, `in_list`, `saving_throw`, lore, alchemy, spell failure with the kinds 0 to 9, spell duration 0 to 3, attacks -12 to 12: kinds of change 0 to 11, amounts -30 to 130 | T750 |
| `opcodes of abilities in {bg2,how,iwd2,pst}` | 7461 | six abilities, kinds 0 to 2 and the die of dexterity, one effect of the opcode at most in IWD2, dice in PST | T751 |
| `opcodes of armor and hitting in {bg2,how,iwd2,pst}` | 7471 | a mark in the list, the kinds 0 to 16 with their bits, natural armor above and below the number, is_variable with and without shield; to hit with the three kinds; DamageBonusModifier and DamageBonusModifier2 with the kinds 0 to 14; two effects each, so that the place in front of the list shows (`Inserted`) | T752 |
| `opcodes of hit points, luck and morale in {bg2,how,pst}` | 7481 | the kinds 0 to 5 with and without the first application, dead, frozen and 0 hit points; dice of luck in PST; morale with berserk, with the flag for a fixed morale, and somebody without morale | T753 |
| `opcodes that stay in the list in {bg2,iwd2}` | 7491 | the 23 names, the protections from projectiles and opcodes, spell levels 0 to 11 | T754 |
| known: `the limit of the strength of a spell (D1021)` | 7462 | strength 10 to 19 in Heart of Winter, warrior and mage, 2 refreshes | T751 |
| known: `bonuses of different size in IWD2 (D1022)` | 7463 | two and three effects of -3 to 5 on one ability, a line after each one and after refreshes at 0, 4, 5 and 6 ticks, the first one ends at 5 | T751 |
| known: `permanent changes that repeat (D1029)` | 7492 | the strength bonus, 3 refreshes. Slices 2 and 3 have sections of their own | T750 |
| known: `a percentage of a number below 0 (D1031)` | 7472 | base to hit -5 to 5, 50 and 150 percent | T752 |
| known: `a charm that ends its own spell (D1034)` | 7464 | charisma in PST with another effect of the same spell behind it, 3 refreshes | T751 |
| known: `a weapon for two hands that is not in use (D1039)` | 7473 | such a weapon in the first and in the second slot, with each of them in use | T752 |

D1042 shifts by a negative number, so C++ has no defined result. It goes to `BLOOD_ONLY`.

#### Slice 2: states

C++ about 650 lines, Blood about 600.

**`gemrb.world`**

- `World.adjusted_time` (`modal.blood:104`) and `World.named_action` (378) get `pub`. `World.remove_icon(mut world, id, icon: u32)`: ends the effects of `Icon:Display` with this second parameter, which many cures do.
- `World.set_script(mut world, who: ScriptableRef, name, slot: u32, ai: bool = false)` (`Scriptable.cpp:120`, D1044): for `cure_petrified` here, and for SetAIScript in slice 4.
- `queue.blood`, `is_here` in `add_effect` also asks that nobody of the kinds 5 to 7 has become `is_kept` since the loop began (finding 1 of review 2). Here, as `cure_petrified` is the first handler that takes somebody into the party.

**`fx/states.blood`** (T755 to T758)

- `loses_eye(mut world, target, name: str, eye: u32, bit: u32) -> bool needs {files}, Effects, GuiRules`: the eyes of the mind, of fortitude, of venom and of the spirit end instead of the target being harmed (1159, 1422, 1876, 1928, 2188, 2411, 3060, 3280). The handler gives `Aborted`.
- `state_by_timing(…, bits) -> Result`: the bits in the base if permanent, else in the modified stat; `Permanent`: silence (2184), infravision (2786), nondetection (2925).
- `berserk` (1078), `charm` for `State:Charmed` and `ControlCreature` (1141, D1036), `haste` (1548, D1038), `slow` (2247, D1035), `invisible` (1736, D1029, D1037), `panic` (1868), `sleep` for `State:Helpless` and `State:Sleep` (2205, D1040), `blind` (3056, D1024, D1029), `feeblemind` (3126), `deaf` (3278), `blur` (2808, D1034).

**`fx/cures.blood`** (T759)

- `cure(mut world, target, bits: u32, names: [str], icons: [u32]) -> Result`: takes the bits out of the base, ends the effects of the opcodes with these names and the icons; `NotApplied`. With it: sleep (1066), berserk (1131), silence (2467), blind (3117), feeblemind (3141), infravision (2799), nondetection (2938), deaf (3299), and in slice 3 poison and disease.
- `cure_invisible` (2450: not with nondetection, and not while a state override runs), `cure_frozen` (1515), `cure_petrified` (2322, joins the party in IWD2 and sets four scripts).

**Rule 2.** `berserk` equips the best weapon first, which refreshes the target: `put_back` before it, and nothing of `fx` is written after it. `invisible` with the kind 1 applies a copy on its owner through `apply_copy`, and then writes the parameters 3 and 4: it writes them first and calls `put_back`. `sleep` applies two effects of `AnimationStateChange`, then reads its timing: it takes what it needs before.
`blur` in PST as `charisma`. `panic` selects, speaks and adds an action (`Scripts` through a later step only), and reads `fx` before. `charm` calls `change_stat` with a reaction last. `loses_eye` changes the base and ends in `Aborted`, so a lost write does not matter.

**Defects.** D1024 (3083 to 3086), D1029 for invisibility (1773 to 1779) and blindness (3097 to 3101), D1034 for blur (2816 to 2823), D1035 (2247 to 2271), D1036 (1166 to 1170), D1037 (1745 to 1747), D1038 (1556 to 1588), D1040 (2219 to 2221).

- One rule for D1029, D1035, D1037 and D1038: a state that has numbers or icons next to its bit changes only the modified stats in each refresh and stays in the list (`Applied`), whatever its timing. A cure then takes all of it away, as the FIXME in 1797 and the comment in 3111 want it.
- Haste and slowness: a permanent one of either kind still takes the bit of the other one out of the base, as C++ does, so that a base state from an old file goes.

**Files for the coders.** Test: 934 to 939, 1066 to 1261, 1515 to 1523, 1548 to 1589, 1736 to 1801, 1868 to 1918, 2184 to 2271, 2322 to 2337, 2450 to 2473, 2786 to 2834, 2925 to 2944, 3056 to 3148, 3278 to 3303; `Actor.cpp`: AddPortraitIcon, SetSpellState, GetAdjustedTime, EquipBestWeapon; the sections `the start of a panic` and `the end of a charm` in `WorldVectors6.h`.
Implementation: the same C++ lines; `modal.blood` 100 to 112 and 378 to 445; `stats.blood` 424 to 500; `inventory.blood` 700 to 715; `effects.blood` 100 to 170 and 370 to 430; `party.blood` 125 to 175 and 386; `queue.blood` 215 to 326.

**Older tests that change.** `effect_services_tests.blood`, T739 "undead can resist being turned": the charm of `ControlCreature` now works, the entry has to be in the list as before. T737 gets a case for finding 1. The sections `attacks with haste`, `the end of a charm` and `overlays in` set their stats by hand and stay.
`stats_tests.blood:728` (`Enchanted`) stays for the bonus of the dexterity, which no opcode gives, and for its icons until stage 3 has `Icon:Display`. Its comment says so then.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes of states in {bg2,bg2ee,how,iwd2,pst}` | 7501 | berserk 0 to 2 for a member and a stranger with a bow, invisibility 0 to 3, silence, blindness (0 and 1 in PST), feeblemind, deafness, blur, infravision, nondetection; the target dead or with the state already | T755 |
| `what keeps somebody from a state in {bg2,how,iwd2}` | 7502 | each state of this slice and the stun, on a target that is dead, in a cutscene, with one of four spell states, or with one of the seven eyes | T755, T753 |
| `opcodes of charms in {bg2,iwd2}` | 7511 | the kinds 0 to 6 and 1000 to 1006, member or not, caster friend, enemy, door or nobody, a general that fits or not, up to three charms whose ends are apart, with blood rage and protection from evil | T756 |
| `opcodes of haste and slowness in {bg2,iwd2}` | 7521 | up to three effects of both opcodes with the kinds 0 to 3, free action, aegis, a base state of either | T757 |
| `opcodes of sleep and panic in {bg2,how,iwd2}` | 7531 | races, is_variable, the kinds 0 and 1; panic with and without a caster, at a tick that begins a round and at others, with an action of its own running: actions, sounds, selection | T758 |
| `opcodes that cure states in {bg2,iwd2,pst}` | 7541 | each cure of this slice and that of the stun, on somebody with the base state, with effects of it, with its icon, and with those of two others; invisibility with nondetection and with a state override; frozen with 0 and 5 hit points; petrified in IWD2 as a stranger who can join | T759 |
| `somebody petrified who can join in iwd2` | 7542 | a member, a stranger who cannot join and one who can: slot in the party, members and scripts | T759 |
| known: `a charm behind one that ends (D1036)` | none | two charms, the first ends in the second refresh | T756 |
| known: `states that last for good in {bg2,bg2ee} (D1029, D1035, D1037, D1038)` | 7522 | invisibility, blindness, haste and slowness with the timings 9 and 1, 4 refreshes, then their cure | T755, T757 |
| known: `the length of a blindness in BG2 EE (D1024)` | 7503 | 1d2 to 3d6, 3 refreshes: end and draws | T755 |
| known: `a second blur in PST (D1034)` | none | blur of two spells with another effect each, 3 refreshes | T755 |
| known: `standing up after a sleep in {bg2,pst} (D1040)` | none | a sleep of 1, 5 and 20 rounds and one for good: the effect that stands up and its time | T758 |
| known: `the most hit points of somebody below 0 (D1155)` | none | hit points -5, 0 and 5 with all kinds and the timings 9 and 1 | T753 |

#### Slice 3: harm

C++ about 580 lines, Blood about 550.

**`fx/harm.blood`** (T760 to T765)

- `share_per_second(world, fx, actor) -> Option<(i32, i32)>` (HandlePercentageDamage, 958, D1020): the whole damage and the part of a second. At least one second; without an end the part is 0. The callers write it into the effect.
- `is_repeated(actor, fx) -> bool` (1936, 3157, D1025, D1026): a later live effect of the same opcode, both parameters and the resource is in the list. For a new effect: never.
- `damage` (1372): the kind of damage from the high word, 3 as a kind of change counts as 0, the trigger "hit by" with the third parameter, invulnerable ones in IWD2. It fills a `Blow` with the critical bonus, the bits of the saving throw and `is_variable`.
- `death` for `Death`, `Death2`, `Death3` (1418): a death ward stops only `Death2`. No experience in a cutscene, and the event of the plot window if everybody is dead. `kill_kind` (2583) becomes `Death` with the timing 1. With the timing 7 this is the second handler with a new timing: in C++ the target dies in the next refresh.
- `raise(mut world, owner, target, fx) needs {files}, Effects, GuiRules, Creatures` (Resurrect, 942, D1153): `World.move_between_areas`, which gets `pub`, if the area of the caster is another one, then `World.resurrect`. `cure_death` (2128), `hit_points` (1609, with `special_healing` 1592).
- `poison` (1921, D1020, D1026, D1029), `disease` (3151, D1025, D1027, D1028), `regeneration` (3478, D1028), `dispel` (2645, D1023), `turn` for `TurnUndead` and `RetreatFrom2` (3683).

**`fx/cures.blood`**: poison (1360), disease (3263).

**Rule 2.** `poison` writes the parameters 1 and 5 and calls `put_back` before `World.damage` (a death ends effects, and a blow casts) and before the copy for the constitution. `disease` lowers the number of dice of a mold touch before the damage. `regeneration` writes the parameter 5 before the healing. `hit_points` raises the dead and removes effects first: it calls `put_back` before, and reads only its own copy after.
`dispel` takes a thing out of its slot, which refreshes the target, then dispels with its own number, level and first parameter, read before. `damage`, `death`, `kill_kind` and `turn` read everything first. An effect of these that dies with its target must not come back: `put_back` does nothing if the list has no such number.

**Defects.** D1020 (958 to 968), D1023 (2661), D1025 (3157 to 3160), D1026 (1935 to 1939), D1027 (3213, 3214), D1028 (3151 to 3259, 3491 to 3535), D1029 for the envenomed blade (2003), D1153 (944 to 948).

- D1028: the icon and the state "diseased" come right after `is_repeated`, before the kinds. A disease that gives `NotApplied` shows neither. For regeneration the icon comes first, also in the refresh of the first application.
- D1027: `change_armor(-2, false)` and `change_to_hit(-2, false)`. Both opcodes only do this with `RULES_3ED`.
- D1029: the poison of an envenomed blade changes the modified constitution in each refresh, also with a permanent timing, by an effect with the timing 0x1000.

**Files for the coders.** Test: 942 to 968, 1360 to 1512, 1592 to 1640, 1921 to 2024, 2128 to 2136, 2583 to 2596, 2645 to 2683, 3151 to 3275, 3478 to 3537, 3683 to 3698; `opcode_params.h`; `Actor.cpp` 4323 to 4470; the comments above `damage in` (`WorldVectors.h` 3200 to 3280), `more deaths in`, `the fallen who are raised in`.
Implementation: the same C++ lines; `damage.blood` 20 to 140; `death.blood` 50 to 130 and 400 to 440; `effects.blood` 135 to 160 and 197 to 250; `modal.blood` 337 to 376; `party.blood` 580 to 615; `inventory.blood` 828.

**Older tests that change.** None by their lines. `WorldVectors.h:5044` and `waitingDamage` do the damage of effects by hand until stage 7. Tests of sneak attacks, fists and traps with recorded effects tie `Noted` and stay.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes of damage in {bg2,bg2ee,iwd2,pst}` | 7551 | the kinds of change 0 to 3 with six kinds of damage, dice, third parameter, only with fists, caster a person, a door or nobody, invulnerable | T760 |
| `opcodes of death in {bg2,iwd2}` | 7561 | the eleven kinds and an unknown one, chunking off, the eye of the spirit, death ward with the three opcodes, in a cutscene, the last member; KillCreatureType that fits or not, with the timings 0, 1 and 7: state, animation of the body, experience, events | T761 |
| `opcodes of healing and raising in {bg2,iwd2}` | 7571 | the kinds 0 to 5 of CurrentHPModifier with the bits 0x10000 and 0x20000, blood rage, CureDeath on the living and the dead, the caster in the same and in another area | T761 |
| `opcodes of poison in {bg2,bg2ee,iwd2}` | 7581 | the kinds 0 to 8, amounts 0 to 5, the frequency 0 to 3, haste and slowness, icon, up to two different poisons, the cure of poison in some cases; 40 refreshes, one per tick in some cases: damage and hit points | T762 |
| `opcodes of diseases in {bg2,how,iwd2}` | 7591 | the kinds 0 to 15 without 13 and 10 in IWD2, one disease of each kind, the cure of diseases in some cases, 40 refreshes at ticks where it works | T763 |
| `opcodes of regeneration in {bg2,iwd2}` | 7601 | the kinds 0 to 5, amounts, third parameter, frequency, with a check of the hit points pending, 40 refreshes at ticks where it works | T764 |
| `opcodes that dispel in {bg2,bg2ee}` | 7611 | the kinds 0 to 3 and the high words 0, 1 and 3, a magic weapon with and without the bit against it, up to six effects of three levels | T765 |
| `opcodes that turn undead in {bg2,how}` | 7621 | owner a cleric, the target itself, a door; the level in the effect or of the owner, a target that cannot be turned | T765 |
| known: `poison and disease in the last second (D1020)` | 7582 | a percentage of a poison, a disease and a regeneration with 15 to 60 ticks left and without an end. Less than 15 end C++, so they are only in the test | T762 |
| known: `two equal diseases and poisons (D1025, D1026)` | 7592 | two equal ones, alone and with a third in front, 20 refreshes | T762, T763 |
| known: `what a disease takes from a fighter in IWD2 (D1027, D1028)` | 7593 | the kinds 10 and 13, and the icons of all kinds at ticks where nothing happens | T763, T764 |
| known: `a blade with poison that lasts for good (D1029)` | none, as nothing is drawn | the kind 8 with the timing 1, 3 refreshes | T762 |
| known: `the dispel of a magic weapon (D1023)` | 7612 | the high word 2 with the levels 1 to 20 on both sides, 200 times | T765 |
| known: `the thaw of somebody with hit points below 0 (D1156)` | 7543 | the cure of a frozen state with the hit points -5, 0 and 5 | T759 |

The targets are fighters, as an innocent takes reputation, of which the test game has none (D923). Stunning damage never heals and stays low, as it brings a sleep whose end wraps (D1017). The tests take back D910 for the damage.

D1153 ends C++: `BLOOD_ONLY`, in T761. The cases of D1020 with less than a second end C++ too, and are only in its test.

#### Slice 4: things

C++ about 690 lines, Blood about 600.

**`gemrb.world`**

- `World.hand_colors(world, fx, target) -> u32` (HackColorEffects, `EffectQueue.cpp:2176`): the second parameter for a thing in the other hand. It is written into the effect.
- `World.set_script` is there from slice 2, and gets its opcode here.
- `Spellbook.add_slots` is there. `Spellbook.take_bonus` loses its `shortcut:` (`spellbook.blood:569`): from the last effect back to the first one that ends all are undone, and then those that stay are applied again. What an effect does to a level is in one function `slots_change(e: Effect, level) -> Option<i32>` (0 doubles), which `fx/things.blood` uses too. Without a later effect that stays this is the rule of D907. A count from the slots alone is not enough, as slots can have a bonus that no effect of the list gave.
- `World.set_position` gets a last parameter `circle: bool = false`, which hands the size of the circle to `Terrain.adjust_position`: SummonCreature places with it (`Interface.cpp:1801`), and draws other random numbers without it.
- `World.create_item_in(mut world, id, name, slot: u64, charges: [i32; 3])` (SetSlotItemRes, `Inventory.cpp:1657`: an empty name empties the slot, and a thing without a file comes into it).
- `World.summon(mut world, name, animation, owner: Option<ScriptableRef>, target: Option<ActorId>, at, side: i32, level: i32, end: Option<LiveEffect>, marks: bool = true) -> Option<ActorId> needs {files}, Effects, GuiRules, Creatures` (SummonCreature, `Interface.cpp:1704` to 1843), in a new file `summons.blood`. The limit is `Tables.summoning_limit`, the count `World.count_summons`. Its other callers are in stages 3 and 5.

**`fx/looks.blood`** (T766 to T768)

- `gradient` (1295), `tint(mut world, mut fx, target, kind, pulses)` for a color at one place (1304, 1324, 2503, 2513), `tint_all(mut world, fx, target, pulses)` for the two opcodes of PST (1314, 1335), and `flash` for ColorBriefRGB (2491), the only one that does not stay. This is the glow of a weapon: `items.blood:408` builds the effect, and a worn weapon now glows.
- `transparency` (2837), `sparkle` (2274), `animation_id` (2525), `sex` (2947), `ids` (2970), `invert_alignment` (2606, D1041), `change_alignment` (2637), `name` (3586), `portrait` (3649: 2 - kind), `script(mut world, mut fx, target)` (3306, writes "spin101" of PST into the effect), `experience` (3594), `gold` (3603), `reputation` (3657, D1043).

**`fx/things.blood`** (T769, T770): `bonus_slots(…, kind)` for both books (2291, 2755, D1032, D1033), `remove_curse` (2029, D1030), `create_magic_item` (3713) with `becomes(mut fx, name) -> Result` (MaybeTransformTo, 3700), `remove_item` (3743).

**`fx/summons.blood`** (T771): `summon_creature` (2876), `unsummon` (2900).

**Rule 2.** `create_magic_item` fills the parameters 3 and 4, ends its entry in the list with `end_entry(…, true)` before it changes the slot (a refresh each time, which would run a live entry again: D1160). Its own copy keeps its timing for `becomes`, and the mark `is_over` lets the queue take the new timing over. `remove_item` (D1161) and `dispel` (D1158) end their entry in the same way before they take a thing.
`remove_curse` takes and puts things, and ends another opcode: it reads the name before. `experience`, `gold` and `reputation` react last. `animation_id` with the kinds 1 and 2 also ends itself, and gives `NotApplied`. `summon_creature` makes the effect that ends the creature before the creature. `unsummon` destroys its own target: the effects behind it in the list still work in this refresh, as in C++.

**Defects.** D1030 (2042), D1032 (2303 to 2316), D1033 (2769 to 2773), D1041 (2620), D1043 (3666), D1044 (3312).

- D1032 and D1033 are one rule: with 0x200 the level `parameter1 - 1` is doubled and nothing else happens. A level outside of the book does nothing.

**Files for the coders.** Test: 864 to 874, 1295 to 1341, 2029 to 2063, 2274 to 2319, 2491 to 2548, 2606 to 2642, 2755 to 2783, 2837 to 2922, 2947 to 3005, 3306 to 3314, 3586 to 3632, 3649 to 3677, 3700 to 3760; `EffectQueue.cpp` 2176 to 2186; `Interface.cpp` 1703 to 1843; `Scriptable.cpp` 120 to 138; `WorldVectorsBooks.h` 440 to 620; `item_spells_tests.blood` 1 to 170; `spellbook_tests.blood` 1330 to 1400.
Implementation: the same C++ lines; `spellbook.blood` 176 to 203 and 520 to 589; `items.blood` 366 to 420; `inventory.blood` 520 to 560, 699 to 850 and 1054 to 1100; `actor_drawing.blood` 109 to 150; `journal.blood` 98 to 135; `spawns.blood` 148 to 200; `effects.blood` 100 to 135; `particles.blood` 166.

**Older tests that change.**

- `item_spells_tests.blood:17` (`Equipping`) goes. Its tests and `spawns_tests.blood:827` tie `TiedEffects`: the priest and wizard slots are of this slice, SpellDurationModifier of slice 1. CastingLevelModifier and CastingSpeedModifier (5562 to 5600) are of stage 3, so a small layer `Casting` with only these two stays until then, and says so.
- `spellbook_tests.blood`, `bonus slots that end`: the lines where a later effect of another thing stays. The trial of the test coder changed no line, so nothing is undone. T769 has the case of two things.
- `stats_tests.blood:885` (`Womanly`) goes: the test gives the actor the effect SexModifier and ties `TiedEffects`.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes of colors in bg2` | 7631 | the six opcodes of BG2, places 0 to 0x38, 0xf0 and 0xff, speeds, a thing in each hand and none, two effects, petrified and frozen ones: colors of the stats, changes of the parts, the second parameter. The glow of a worn weapon is a test without vectors, as no item file for these rules has a color | T766 |
| `opcodes of colors for all in pst` | 7632 | the two opcodes that only PST has, with a flash before them | T766 |
| `opcodes of looks in {bg2,pst}` | 7641 | transparency with the kinds 0 to 3, permanent and not, 5 refreshes; animation ids with the kinds 0 to 2 and 0 as a number; sex 0 to 2 and twice; IDS 0 to 7; alignments with law bits and none at all; names, portraits 0 to 2, scripts 0 to 7; sparkles with their kinds, with and without an area | T767 |
| `opcodes of riches in {bg1,bg2,bg2ee}` | 7651 | experience, gold and reputation with the kinds 0 to 5, for a member and a stranger, gold 0 to 1000 and more taken than there is | T768 |
| `opcodes of spell slots in {bg2,how,iwd2}` | 7661 | both books, levels 1 to 9, masks, amounts -2 to 3, doubling up to a level, up to three effects | T769 |
| `opcodes of things in {bg2,how}` | 7671 | magic weapons for one and two hands with a shield and without, with the bit that forces them, unknown and empty names, charges, the timings 0, 1 and 9; removing with stacks, twice and what is not there, the three sounds; curses in worn and carried slots, with a full backpack and by name with all slots full | T770 |
| `opcodes of summons in {bg2,how}` | 7681 | the kinds 0 to 7, summoner a member, an enemy, a door, nobody, the limit reached, with and without an animation, an end or none; the vanishing of a stranger, a member, and one without an area | T771 |
| known: `doubled slots of one level (D1032, D1033)` | 7662 | 0x200 with the levels 0 to 10 for the wizard and 1 to 10 for the priest, whose 0 is undefined in C++ | T769 |
| known: `more reputation lost than there is (D1043)` | 7652 | the kinds 3 with -1 to -25 at 10 to 200 | T768 |

D1030, D1041 and D1044 end C++ or read outside of a table: `BLOOD_ONLY`, in T770 and T767.
The effect of a summoned creature that hides it while its animation plays is of a later stage. The section leaves the stat `IE_AVATARREMOVAL` out, and its comment names the stage.

#### What waited for stage 2

All rows with "2" in "What waits for WS-12", all of `next-stage.md`, the leftovers of 2.1.14, and what `git grep` finds in `blood/` for `shortcut:.*WS-12` and `WS-12`.

| What | Done in | Or why not, and who |
|---|---|---|
| a handler that gives its effect a new timing | slice 1, first (T748) | |
| a real refresh inside of the handler of an effect that ends by its time (finding 6) | slice 1 (T749) | |
| the place of `Inserted` in front of the list, compared with C++ | slice 1 (T752) | |
| `modal.blood:69`, `set_modal` with `Effects.undo_spell` | slice 1 (T772, in `effect_services_tests.blood`) | |
| `kit != 0 &&` in `learning.blood:45` (finding 7) | slice 1 | |
| `s5` of round 1, `u15` of finding 9 | slice 1 (T773) | |
| `stats_tests.blood:138` (`Undoing`) | slice 1 | the fatigue of C++ stays in it, as the committed lines have D1004 |
| `stats_tests.blood:727` (`Enchanted`) | | half: the dexterity bonus is of no opcode and stays for good. Its icons go with `Icon:Display`, stage 3 |
| `stats_tests.blood:884` (`Womanly`) | slice 4 | |
| somebody who joins the party during a loop (finding 1) | slice 2 (T774) | |
| to hit and armor class of diseases (D1027) | slice 3 (T763) | |
| `item_spells_tests.blood:15` (`Equipping`) | slice 4 | two of its opcodes are of stage 3, which removes the rest |
| the glow of a weapon (`items.blood:408`) | slice 4 (T766) | |
| bonus slots (D1032, D1033) | slice 4 (T769) | |
| `spellbook.blood:569`, `shortcut:` | slice 4 (T769) | |
| `u11` (finding 8) and unsure 28, the place after a teleport | | stage 3, with DimensionDoor and the teleports. See the table above |
| the undo of D1152 in vectors for Spell:Learn | | stage 3, with that opcode |
| `actor_loader.blood:142`, `personal_stats_tests.blood:29` | | stage 3: the opcodes Spell:Learn and DisableButton |
| `death.blood:240`, `stats.blood:350` | | stage 4: ProjectImage and PuppetMarker |
| `combat_tests.blood:113` | | stage 5: only spells of the Icewind Dales give a bonus of the shield |
| `dispatch.blood:93`, `shortcut:` | | stage 6, with the last handler |
| `WorldVectors.h:274`, 572, 5044, `WorldVectors6.h:21`, `waitingDamage` | | stage 7: the sections stay, the ticks get real effects |

### Stage 3

Five slices, in this order: **numbers** (stats, holds, icons, blessings, level drain), **protections** (immunities, bounces, overlays, images, skins, dispels by school), **bodies** (things, polymorph, power words, prison, applied effects), **places** (moving, traps, pictures, sounds), **spells** (casting, learning, lists, monsters, familiars).
Five and not four, as slice 4 of stage 2 was too mixed: here each slice has at most 20 handlers with code of their own. Many of the 114 opcodes are one call of a function that several of them share.
Abbreviations as in stage 2: `{files}` is `std.Log, gemrb.res.Resources`, "Applied", "Permanent" and "NotApplied" are results, a number without a file is a line of `FXOpcodes.cpp`, and only the name of a handler stands here if it has the usual shape. `u` is `mut world, fx, target`.
The signatures were not compiled. The test coder of a slice writes them as stubs first and writes here what changes. `ApplyEffectItem` (5466) is there since stage 1.

| Slice | Handlers | With code of their own | C++ lines | Blood, about | Files in `blood/fx` |
|---|---|---|---|---|---|
| 1 numbers | 34 | 20 | 620 | 450 | `stats.blood`, `states.blood`, `cures.blood` |
| 2 protections | 39 | 17 | 600 | 400 | `protections.blood` (new), `looks.blood` |
| 3 bodies | 17 | 17 | 560 | 550 | `bodies.blood` (new), `things.blood`, `basics.blood`, `harm.blood` |
| 4 places | 12 | 12 | 500 | 480 | `movement.blood`, `pictures.blood` (both new) |
| 5 spells | 12 | 12 | 420, and 90 of `Interface.cpp` and `Spellbook.cpp` | 420 | `spells.blood`, `familiars.blood` (both new), `summons.blood` |

**Where stage 3 ends**

| To | Through | What crosses |
|---|---|---|
| stage 4 | `dispatch` | `not_ported` keeps every opcode from 0xe7 on. `AvatarRemovalModifier` (8040) is one of them, so the comment in `WorldVectorsOpcodes.h:1661`, which says stage 3, is wrong. The test coder of slice 3 corrects it (a comment only) |
| stage 4 | `PuppetMarker` | `force_visible` turns the marker of a puppet into the plain kind (4480 to 4490). The marker itself is of stage 4, so the test puts it into the list by hand |
| stage 5 | the seven eyes | they come from `IWDOpcodes.cpp`. Petrification and `PowerWordKill` only use `loses_eye`, so the vectors put the stat and the spell by hand, and the eye opcodes keep their stand-in until stage 5 |
| WS-13 | `World.named_action` | Spell:Cast and Spell:CastSpellPoint of the kind 0 add the actions ForceSpellRES and ForceSpellPointRES, which WS-13 runs |
| WS-15 | events | CastFromList and Identify ask for a window. The list of spells stays in the world until the GUI asks for it |

**The stand-ins of stage 2.** The generator replaces the handlers of some opcodes by one that only stays in the list (`StayInList`), and their lines are committed. Those of this stage are `Icon:Display`, `AnimationStateChange`, `State:HoldNoIcon` (all sections of slices 2 and 3 of stage 2, from `StateWorld`) **and `Cure:Hold`** (those of slice 3, from `HarmWorld`).

- The old sections keep their stand-ins, so no committed line changes.
- Blood gets a helper of the tests, `stay_in_list(mut world: World, names: [str])` in `opcode_stats_tests.blood`: for each name that the game has it sets `world.rules.effects[number].opcode` to `.EnchantmentBonus`, whose handler is `generic()`. This is what the generator does. `Rules.opcode(name)` looks into the names and not into this list, so everything that searches or ends these effects by name still finds them (checked in `rules.blood:408`).
  `check_opcodes` calls it for the kinds of slices 2 and 3 of stage 2, right after `opcode_world`. The tests of their known differences call it too, where their generator used `StateWorld` or `HarmWorld`.
- New sections use `LaterWorld(game)`: the files of `StateWorld`, and a stand-in only for what is still of a later stage: the seven eyes, `AvatarRemovalModifier`, `Cure:CasterHold`, `Icon:Remove`, `DeathWard`. The real handlers of the four opcodes above run there. `EffectWorld` loads the table of the opcodes anew for each section (`Globals::Init(true)`), so a stand-in does not reach the next one.
- `AvatarRemovalModifier` in `SummonOpcodes` and `ApplyEffectCurse` in `ThingOpcodes` stay as they are. Both are of later stages, as are the eyes.

**The vectors of this stage.** More sections at the end of `OpcodeVectors` and of `KnownOpcodes` in `blood/e2e/WorldVectorsOpcodes.h`, with the line form of stage 2 (`OpcodeSteps`, `OpcodeFacts`, `Changed`).

- `WaitingTime(in)`, beside `OpcodeTime`, which stays as it is because the draws of committed sections depend on it: timing 0..7 of 0, 1, 2, 9, **3**, 4, 7 and 10, and a length of 1 to 6. 3, 4 and 7 wait in the list, so their handler runs for the first time inside of a refresh, with `first_apply` 1 and the entry live (4 is then 1, 3 is 0x1000, 7 is over). In Blood `waiting_time`. Every section of this stage that is not marked otherwise uses it.
- The refreshes are at 0, 3, 7, 60 and 61 ticks and then at 120, so that a delay of 1 to 6 seconds begins and a length ends. That is a list of ticks as a parameter of a new function beside `OpcodeSteps`, for the same reason.
- An input that reaches a defect with a D number is not drawn. It has a section `known: ...`, as in stage 2. What ends C++ has no section and goes to `BLOOD_ONLY` in `vector_sections_tests.blood`.
- The world of the generator has `UseAsLibrary = false` (`WorldVectors.h:594`), so `State:HoldNoIcon` (5335) and `Protection:Spell2` (5913) take the way of the game and not that of the tests of saved games.

Existing sections cover these services, so no new section repeats them: `glows of casts`, `overlays in`, `learned spells in`, `learning a spell ...`, `casting in`, `casts in special places in`, `casts of wild mages`, `traps of areas in`, `experience for locks and traps in`, `exploring`, `scripted animations`, `boxes and sounds of scripted animations`, `carrying ...` (equip, take off, best weapon), `summoned creatures ...`, `opcodes of summons in`, `several creatures from one summons`, `characters that come back to an area`, `effects that cast`, `levels with a boon`, `changes of all colors that stand still`.
The new sections compare which service a handler calls, with which numbers, how often, and what it leaves in the list.

#### The handlers that refresh, or use their effect after a nested call

An entry that waited in the list is live while its handler works. This was found only by the reviews in stage 2, so each one of this stage is listed. `end_entry` ends it before the call. With `true` the queue still takes the timing that the handler gives.

| Handler | What refreshes or is nested | What it does first | Defect |
|---|---|---|---|
| Item:Equip | `set_equipped` refreshes always, `equip_item` if the thing has a file | `end_entry` | D1058, endless |
| Item:RemoveInventory | the end of a worn thing with effects, or of the weapon in use | `end_entry` | D1059 |
| Item:CreateInSlot | only an empty name can (it empties the slot). It finds an empty slot the second time | reads all numbers, then `end_entry(…, true)`, as `becomes` gives a new timing | harmless in C++ |
| Item:CreateInventory | nothing, as the thing goes into the backpack | nothing | |
| Polymorph without a file | takes what is in the magic slot | nothing: the line before has ended all polymorphs of this kind, its own too. One of another kind than its own cannot exist, as the kind is the same number | |
| Polymorph | `change_stat` with reactions (constitution, animation) | reads the cache and the numbers before the loop, and ends only the **others** | D1060 |
| ApplyEffectItemType | `Effects.apply_spell` | `end_entry`, as ApplyEffectItem does (D1150) | D1061 |
| Spell:Cast and Spell:CastSpellPoint, kinds 1 and 2 | `cast_directly` applies the effects of the spell for the caster, which can refresh him | `end_entry` | D1061 |
| ApplyEffect | the handler of the inner effect, which has no number of its own (id 0), so its `end_entry` reaches nothing | `end_entry(…, true)` before the inner call, and the handler gives its live timing back | D1062 |
| MirrorImage | writes into another entry of the list | its own one is over then (NotApplied) | |
| PowerWordStun, PowerWordSleep, Maze | none, but they give a new opcode, timing and duration | nothing: an entry that is over takes them through `is_over` (T748) | |
| PowerWordKill | `World.die` ends effects and can cast | reads before | |
| ReplaceCreature | the same, and `leave_party`, which refreshes a member who loses a worn critical thing | reads before, then `end_entry` | D1171 |
| MoveToArea | `move_between_areas` refreshes, as the actor settles in | writes the parameter 6 and `keep`, then `end_entry`, before it moves. Only somebody who was in no area before is refreshed | |
| State:Imprisonment | `leave_party` | is marked by `first_apply`, which `keep` has to hold as 0 before the trigger and the leaving | D1063 |
| State:Petrification | `leave_party` | reads before, then `end_entry` | D1171 |
| FamiliarMarker, FindFamiliar | the new familiar refreshes, not the target. The upgrade destroys its own target | `FamiliarMarker` sets the parameter 1 and calls `keep` before it makes the new one | |
| FamiliarBond | three effects on the first member, who can be the target only in a broken file | nothing | |
| AidNonCumulative, LevelDrain | the change of the base hit points reacts | the roll is written and kept first | |
| DimensionDoor, RandomTeleport | `set_position` refreshes nobody | nothing | |

#### Slice 1: numbers

C++ about 620 lines, Blood about 450. First the four tests that the second review of stage 2 left (T799).

**`fx/stats.blood`** (T775, T777, T779)

- `in_list(u, stat)` is there and serves: MissileHitModifier (5191), CastingSpeedModifier (5563), AttackSpeedModifier (5576), MinimumHPModifier (5963).
- `sets(u, stat) -> Result`: the second parameter into the stat, `Applied`: DontJumpModifier (5489), AuraCleansingModifier (5555), InvisibleDetection (5724), IgnoreDialogPause (5732).
- `magic_resistance(mut world, mut fx, target)` (5175): in the third edition the level of a monk times `is_variable` is added to the amount once, then kept. `poison_resistance` (5292): always adds with `HAS_EE_EFFECTS`. `casting_level` (5584): sets, or with a resource multiplies; a kind from 2 on gives `NotApplied`.
- `movement_rate(mut world, mut fx, target)` for the four opcodes (4088): free action and aegis, a cutscene, the numbers of BG1 (9 to 11 and 30), the kind 5 of the enhanced editions, and the icon of haste if the speed rises.
- `blessing(mut world, mut fx, target, kind: Blessing) -> Result`: one function for what has the same form, a state that does not add up, a spell state, numbers, icon and color: aid (4212, D1055), bless (4244, D1055), chant (4268), holy power (4281), luck (4301), bad chant (4495). Only the modified stats change, whatever the timing (the rule of D1029). The roll of the aid is made first and stays in the second parameter.
- `luck_cumulative` (4316).
- `level_drain` (6208, D1055, D1056, D1066) and its cure (6362, `end_effects`).

**`fx/states.blood`** (T776, T778)

- `hold(u, shows_icon: bool)` for `State:Hold`, `State:Hold2` (5352) and the three of `HoldNoIcon` (5325). They ask for different things: with an icon free action, blood rage and aegis, without one only a cutscene. Both only hold whom `World.matches_ids` fits.
- `confused` (4188, D1045), `pause_target` (5162: a first parameter of 0 becomes 1; `Permanent`).
- `display_icon` (4649: not if Icon:Disable with this number is in the list, and not the confusion for who has the protection from the text 14782), `disable_icon` (5232), `animation_stance` (4508), `disable_button` (4675, D1163), `disable_casting` (4706, D1050).

**`fx/cures.blood`**: `cure_hold` (5130), `cure_panic` (5121), `cure_intoxication` (5153), `free_action` (5146: ends the effects of 0xb0, open point 78).

**`gemrb.world`**: `Actor.hide_icon(mut a, icon: i8)` (DisableState, `PCStatStruct.cpp:264`: the first one with this number, if there is one). The level of a monk is `world.class_level(actor, IS_MONK)`, as in `attack.blood:444`.

**Defects.** D1045 (4196), D1050 (4710), D1055 (4227 to 4234, 4258, 6222 to 6226), D1056 (6229), D1066 (6214, 6232 to 6235), D1163 (4683 to 4685). Rules that need more than a sentence:

- D1055 and D1045: as decided for D1029. Only the modified stats change, the effect stays in the list, and its end or its cure takes everything away. The hit points of aid and of level drain still change the base in the first application, as there is only one number for them.
- D1056: `change_to_hit(-(levels / 2), false)`. Saving throws: `add_bonus(…, -levels, false)`.
- D1066: each skill falls to 0 at the lowest, and one that is below 0 already stays. The hit points that are taken are at most the highest ones less 1 and never below 0 through this limit.
- D1163: a button from 16 on does nothing. C++ shifts by 32 and more, and from 16 on its limit of 65535 (`Actor.cpp:1504`, stat 204) turns off every button.

**Files for the coders.** Test: 4088 to 4127, 4188 to 4325, 4495 to 4517, 4649 to 4744, 5121 to 5198, 5232 to 5235, 5292 to 5375, 5489 to 5493, 5555 to 5606, 5724 to 5737, 5963 to 5968, 6208 to 6246, 6362 to 6369; `Actor.cpp` 1504 to 1530 (limits) and 2500 to 2545; `EffectQueue.h` 80 to 115; `WorldVectorsOpcodes.h` 19 to 285 and 524 to 580; `opcode_stats_tests.blood` 1 to 445.
Implementation: the same lines of `FXOpcodes.cpp`; `fx/stats.blood` 40 to 120 and 380 to 435; `fx/states.blood` 1 to 80; `fx/cures.blood`; `stat_changes.blood` 40 to 215; `stats.blood` 424 to 500; `personal_stats.blood` 1 to 45.

**Older tests that change.**

- `opcode_states_tests.blood` and `opcode_harm_tests.blood`: `stay_in_list`, see above. No expected line.
- `stats_tests.blood:719` (`Enchanted`): the icons go to `Icon:Display` and the layer keeps only the bonus of the dexterity, for good. Its comment says so.
- `item_spells_tests.blood:15` (`Casting`) goes, and its tests tie `TiedEffects`.
- `personal_stats_tests.blood:29` and 42: the changes of the stat 204 go, if the real `DisableButton` gives `204:68` and `204:5` there. `check_fights` has to tie `TiedEffects` for that.
- `opcode_things_tests.blood:676` (D1161): the base number of attacks comes from a constant and not from the old weapon (finding 2).

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `more opcodes of numbers in {bg2,bg2ee,iwd2}` | 7701 | the eleven opcodes of `in_list`, `sets`, both resistances and the casting level: kinds 0 to 5, amounts -30 to 130, is_variable 0 to 2, a monk, with and without a resource | T775 |
| `opcodes of blessings in {bg2,how,iwd2,pst}` | 7702 | aid, bless, chant, bad chant, holy power, both lucks, amounts 1 to 4, up to two of the same kind; no permanent timing for aid and bless | T777 |
| `opcodes that hold in {bg2,how,iwd2}` | 7703 | the five opcodes of holding with IDS that fit and not, dead, in a cutscene, with one of the spell states; confusion and the pause; each of the four cures and free action on somebody with three effects out of these | T776 |
| `opcodes of buttons and icons in {bg2,iwd2}` | 7704 | DisableButton 0 to 15, DisableCasting -1 to 6 (no mage and cleric alone in IWD2), a member, a stranger, with and without a book; Icon:Display with and without Icon:Disable, of the same and another number, before and behind it; the protection from the text 14782; stances on the living and the dead | T778 |
| `opcodes of speed in {bg1,bg2,bg2ee,iwd2}` | 7705 | the movement with the kinds 0 to 5 and the amounts 0 to 30, free action, aegis, a cutscene, two effects | T778 |
| `level drain in {bg2,how,iwd2}` | 7706 | -2 to 5 levels, most hit points 1 to 60, skills 120 to 200 so that none falls below 0, the dead, two effects, the cure; the line leaves out the number to hit, as D1056 has its own | T779 |
| known: `a confusion, an aid, a bless and a level drain for good (D1045, D1055)` | none | the timings 1 and 4, 4 refreshes, and then the end of the effect | T776, T777, T779 |
| known: `disabled casting of mages and clerics in IWD2 (D1050)` | none | the kinds 2 and 3 on a mage, a cleric and a fighter | T778 |
| known: `hitting after a level drain in {bg2,iwd2} (D1056)` | none | 1 to 5 levels: number to hit and its parts | T779 |
| known: `skills below 0 after a level drain (D1066)` | none | skills 0, 10 and 50, 1 to 3 levels, and most hit points 0 | T779 |
| known: `a button from 16 on (D1163)` | none | 16 to 31. From 32 on C++ is undefined, so those are only in the test | T778 |

T799 has no vectors: it asks for what the review left.

#### Slice 2: protections

C++ about 600 lines, Blood about 400.

**`fx/protections.blood`** (T780 to T783)

- `bounces(u, bit: u32, icon: Option<u8>, counts: bool) -> Result` for the ten `Bounce:*`: 5806, 5814, 5823, 5832, 5860, 5869, 5940, 5949, 6404, 6418. With `counts` an effect whose first parameter is below 1 ends, with a sound. The bit comes with `change_stat(target, stat, now | bit, true)` and not with `.BitOr`, which starts from the base (D1049).
- `protects(u, bit: u32, overlay: Option<u32>, icon: Option<u8>, counts: bool) -> Result`: SpellLevelDec (5846), School (5878), SecondaryType (5887), SchoolDec (6346), SecondaryTypeDec (6390). With `immunity` of stage 2, which has no limit (D1164).
- `protects_from_spell(u, counts: bool)` for `Protection:Spell` (5896) and `Protection:SpellDec` (5922): `Aborted` if the resource is the source of the effect, which stops the rest of the spell. `protects_from_spell2` (5907): first `is_targeted` of `targets.blood`.
- `weapon_immunity(mut world, mut fx)` (3922, D1047, D1057).
- `tell_end(mut world, target, fx, default: str)` (PlayRemoveEffect, 934): the sound of the effect, or the default one, or none.
- `sanctuary` (4997, D1064) and its cure (5111), `entangled` (5019), `minor_globe` (5033), `shield_globe` (5046), `webbed` (5057), `greased` (5072).
- `mirror_image` (3885) and `mirror_images` (5085), `stone_skin` (6276, D1048).
- `dispel_by(u, flags: u32)` for the four of 6315, 6321, 6433 and 6441: `World.remove_level_effects` of stage 1, which also gives the texts from `mschool` and `msectype`. These are the first opcodes that call it with a school or a type.

**`fx/looks.blood`**: `detect_alignment` (3789, D1051), `reveal_magic` (6373). Dither (3780), Reveal:Creatures (3877) and VisualAnimationEffect (3984) are one arm in `dispatch` that gives `NotApplied`. `reveal_area(mut world, fx, target: Option<ActorId>)` (3853) goes to `fx/protections.blood` too, as it is eight lines.

**Defects.** D1047 (3968), D1048 (6293), D1049 (5041, 5809, 5817, 5826, 5840, 5863, 5872, 5943, 5956, 6412, 6426, `EffectQueue.h:93`), D1051 (3795), D1057 (3922 to 3980), D1064 (5008, 5114), D1164 (`Actor.cpp:1504`, stat 203).

- D1047: the kind 12 protects from weapons with all flags of the first parameter, the kind 13 from those that have none of them (mask = the flags, value = 0). The comment above calls both "arbitrary checks", and all other pairs of this table are "with" and "without".
- D1057: the opcode starts again in each refresh, as it has the flag `EFFECT_REINIT_ON_LOAD` (662, `EffectQueue.cpp:436` to 439), and the first one writes -1 over the parameter that the kinds 12 and 13 read. The handler translates only while the parameters 3 and 4 are both 0 and, for the kinds 12 and 13, the first parameter is not -1 yet: with the flags 0 the first application leaves 3 and 4 at 0 (found by the tests of slice 2).
- D1048: in the enhanced editions, with a second parameter, the dice are rolled in the first application, before the test for 0, so that a spell with dice and no fixed number works too. The second parameter stays, and `first_apply` decides.
- D1049: also the bit of the minor globe, which took away the levels of Protection:SpellLevel (3578).
- D1064: sanctuary puts its bits beside those that other effects have set (`SetOverlay` uses the same stat), and the cure takes the bits of the sanctuary effects that are in the list, as the second parameter chooses other bits than `OV_SANCTUARY`. The bits of other effects stay.
- D1168, D1169 (found by the tests of slice 2): the picture of an overlay goes by the number of the overlay and not only by its name (`overlays.blood`), and the cure of a sanctuary uses the reaction.
- D1164: no check reads the lost bits (`check_type` looks for the effects themselves), so nobody notices it in a game. But the lines of C++ have 255 in this stat where Blood has the real bits, so the test needs the number.

**`.BitOr` in `stat_changes.blood:112`** stays as it is in C++, as the committed lines of `changes of stats in` use it. No handler of Blood calls it.

**Files for the coders.** Test: 860 to 874, 934 to 939, 3779 to 3980, 4995 to 5117, 5806 to 5959, 6276 to 6324, 6346 to 6357, 6373 to 6444; `EffectQueue.h` 45 to 80; `EffectQueue.cpp` 765 to 950 and 1655 to 1697; `Actor.cpp` 1380 to 1447 and 10380 to 10390; the comment above `overlays in`; `overlays_tests.blood`, its helpers only.
Implementation: the same lines of `FXOpcodes.cpp`; `overlays.blood` 1 to 85; `effects.blood` 205 to 255 and 336 to 356; `character_animation.blood` 810 to 845; `fx/targets.blood` 36 to 60; `fx/looks.blood` 25 to 80; `stat_changes.blood` 100 to 130.

**Older tests that change.** `damage_tests.blood:368` and `fights_tests.blood:794` put the parameters of the protection from weapons by hand and stay. Sections with overlays set their stats by hand and stay. What a run of the whole package shows beyond that is reported, not changed.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes that bounce and protect in {bg2,iwd2}` | 7711 | one of the eighteen opcodes, its counter -1 to 3, a resource that is the source and another one; the base with a bounce or without; one effect of a bounce at most (D1049) and no counting immunity beside another one (D1164); then a spell with a level, school and type 0 to 2 on the target, twice: what it does, the counters, overlays | T780 |
| `protection from weapons in bg2` | 7712 | the kinds 0 to 11 and 14, the levels 0 to 4, 3 refreshes: for 12 weapons whether it protects | T780 |
| `opcodes of overlays in {bg2,bg2ee,how,iwd2}` | 7713 | the six overlays and the cure of the sanctuary, the second parameter 0 to 3, dead, with free action and aegis, twice: stats, spell states, pictures on the person, colors. No other effect with an overlay beside a sanctuary (D1064) | T781 |
| `opcodes of images and skins in {bg2,how,pst}` | 7714 | images of the kinds 0 and 1 by mages and others of level 0 to 30, a second one, one that is hit in between; stone skins 0 to 5 with the second parameter 0 and 1; the sound at the end; not with the dice of the enhanced editions | T782 |
| `opcodes that dispel a school in {bg2,iwd2}` | 7715 | the four opcodes, levels 0 to 9, up to eight effects of three spells, three schools and three types, worn and permanent ones: list and texts | T783 |
| `opcodes that reveal in {bg2,pst}` | 7716 | all alignments with the kinds 0 to 5 and colors 0 and another; Reveal:Magic with effects that can be dispelled and not, color and speed; Reveal:Area with a target, without one, and with the second parameter: explored bits; the three that do nothing | T783 |
| known: `bounces beside each other (D1049)` | none | two and three bounces, a minor globe behind a protection from a level, 2 refreshes | T780 |
| known: `protection from weapons with chosen flags (D1047, D1057)` | none | the kinds 12 and 13 with four flags, 3 refreshes: for 12 weapons whether it protects | T780 |
| known: `a counting protection in the stat (D1164)` | none | each of the four, alone and beside one that does not count | T780 |
| known: `a sanctuary beside other overlays (D1064)` | none | a spell trap before and behind it, then its cure | T781 |
| known: `the dice of a stone skin in BG2 EE (D1048)` | 7717 | 1d4 to 3d6 with 0 to 3 more, 4 refreshes: skins and draws | T782 |

D1051 reads outside of a table: `BLOOD_ONLY`, in T783.

#### Slice 3: bodies

C++ about 560 lines, Blood about 550. The handlers here take, make or put on a thing, apply another effect or remove their own target. All rows of the table above from Item:Equip to Imprisonment.

**`fx/things.blood`** (T784)

- `equip` (3763, D1058): `end_entry`, then `set_equipped` for a slot without an effect or of a weapon, else `equip_item`; `check_quick_slots`.
- `create_in_backpack` (3992, D1052, D1068): one of up to three names that are not empty. Draws one number in every case, as C++. A familiar gives it to the member 1. Becomes Item:RemoveInventory with the name that was chosen.
- `remove_from_inventory` (4015, D1059): `end_entry`, then `destroy_items`. An empty name takes everything, as in C++ (the flags decide). `create_in_slot` (4665).
- `becomes` is there.

**`fx/bodies.blood`** (T785, T786, T788)

- `polymorph(mut world, fx, target)` (4400, D1054, D1060). `World.polymorph_stats(mut world, target, name) -> Option<Vec<u32>> needs {files}, Creatures`: the cache in the actor (`polymorph: Option<PolymorphCache>`, name and numbers), or a new creature, read and removed at once. `Rules.polymorph_stats: Vec<u32>` from `polystat.2da`. The creature is not refreshed, as `GameData::GetCreature` (`GameData.cpp:49`) does not do it either (found by the tests of slice 3). The cache is not saved.
- `power_word_kill` (5972), `power_word_stun` (5998, D1162), `power_word_sleep` (6250). The last two end in `stun` and `sleep` of `states.blood`.
- `petrified` (4328): `loses_eye`, the base state, out of the party, the trigger, the end of the game if all are like this.
- `imprisoned` (6026, D1063, D1068) with the four kinds for familiars, `freed` (6057), `in_maze` (6066, D1166).
- `force_visible` (4461), `replace_creature` (4943), `remove_creature(mut world, fx, target: Option<ActorId>)` (5202).
- `World.send_died(mut world, id)` is cut out of `death.blood:130` to 160 (`SendDiedTrigger`, `Actor.cpp:5566`), and `World.party_ended(mut world)` is the question of `death` in `harm.blood` for the plot window. Both move, no copies.

**`fx/basics.blood`** (T787): `apply_file_effect(mut world, mut fx, owner, target: Option<ActorId>) needs {files}, Effects, Scripts, GuiRules, Creatures` (5378, D1062) and `apply_effect_item_type` (5478, D1061) beside `apply_effect_item`. A type of thing counts while it is in use (D1170).
The inner effect takes timing, duration, caster, source and the parameter 6, draws a number of its own in each refresh, and in the enhanced editions keeps three fields of the outer one for the 30 numbers of 5415. It joins the list itself only in the first application with `is_variable` or the timing 9.

**Defects.** D1052 (3996 to 4011), D1054 (4449), D1058 (3763), D1059 (4015), D1060 (4412), D1061 (5478 to 5485, 4771 to 4779, 4816 to 4824), D1062 (5378 to 5457), D1063 (6050), D1162 (6022), D1166 (6079, 6080), and of D1068 the lines 4002 to 4005, 6031 and 6044.

- D1052: a second resource that is empty while the third one is not shifts the choice. If the empty name was chosen, the effect becomes an Item:RemoveInventory without a name, and at its end **every** thing of the target goes. Blood chooses among the names that exist.
- D1054: the number of the animation is the row `ANIMATIONID` of `polystat.2da`, which is the last one: 23, and 22 in IWD2, whose file has 23 rows (counted).
- D1060: all **other** polymorphs end. One with a delay ended itself, and was gone after one refresh.
- D1063: only in the first application.
- D1162: the second parameter becomes 0, as 6271 does for the sleep.
- D1166: the columns of `intmod.2da` are first the number of dice and then their sides, as `GetIntelligenceBonus` (`Interface.cpp:3989`) and the header of the table say. The handler takes them in the other order, so 5d4 becomes 4d5. Both draw another number of times. `Rules.intelligence` keeps four columns, and the maze needs the fifth one.

**Files for the coders.** Test: 3700 to 3778, 3992 to 4023, 4328 to 4492, 4665 to 4672, 4943 to 4987, 5202 to 5229, 5378 to 5487, 5972 to 6095, 6250 to 6272; `Inventory.cpp` 165 to 200, 327 to 475, 477 to 530, 921 to 1030 and 1290 to 1380; `Actor.cpp` 5566 to 5588; `Game.cpp` 338 to 400; `opcode_things_tests.blood` 480 to 700.
Implementation: the same lines of `FXOpcodes.cpp`; `inventory.blood` 541 to 715, 773 to 850 and 1088 to 1165; `fx/things.blood`; `fx/harm.blood` 110 to 160; `death.blood` 50 to 150 and 283; `party.blood` 282 to 330; `summons.blood` 20 to 95; `rules.blood` 210 to 300; `fx/fx.blood` 105 to 132; `spells.blood` 234 to 250.

**Older tests that change.** `death.blood` only loses lines to functions, so its tests stay. T743 (ApplyEffectItem) stays. The comment in `WorldVectorsOpcodes.h:1661`: stage 4.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes of carried things in {bg2,how,iwd2}` | 7721 | Item:Equip on each kind of slot with a thing or none, at once only (D1058); one to three names, charges, a full backpack, a familiar with a party; removal by name, by flags and with an empty name, with two things in use at most when it does not wait (D1059); CreateInSlot on empty and filled slots, also without a name: inventory, weapon in use, quick slots, list, texts | T784 |
| `polymorphs in {bg2,iwd2}` | 7722 | two creature files and one that is missing, the kinds 0 and 1 (not 1 in IWD2), up to three in a row, a magic weapon, not the timings 3 and 4 for one with a file (D1060): the stats of the table, buttons, casting, stance, 4 refreshes | T785 |
| `power words in {bg2,bg2ee,how,iwd2}` | 7723 | the three words, limits 0 to 100, hit points 1 to 120, another stat (not 1 and 2 for the stun), sides 0 to 6, with a part of the seven eyes, with blood rage | T786 |
| `stone, prison and maze in {bg2,iwd2}` | 7724 | a member, the only member that is left beside one dead, a stranger, a familiar with is_variable 0 to 3; the maze only with the second parameter, in and out of combat and in a cutscene; freedom; the trigger of who is near only after the first application: party, triggers, morale, list, windows | T786 |
| `effects that apply a file in {bg1,bg2,bg2ee}` | 7725 | files with StrengthModifier, AidNonCumulative, Damage and Item:CreateInventory and one that is missing, IDS that fit and not, the parameters 3 and 5, is_variable, all timings; without a target: list, draws, 5 refreshes. ApplyEffectItemType with a thing of the type and without | T787 |
| `opcodes that replace and remove in {bg2,iwd2}` | 7726 | the kinds 0 to 3 on a stranger and a member, a file that exists and not, one who has just died; RemoveCreature with and without a name and a target; ForceVisible with the kinds 0 to 2 of an invisibility and with a puppet: who is in the area, the variables, the party | T788 |
| known: `one of two names (D1052)` | 7727 | the first and the third name, 20 times, and what is left at the end of the effect | T784 |
| known: `a removal with a delay that takes two worn things (D1059)` | none | the texts and things | T784 |
| known: `a polymorph with a delay (D1060)` | none | the timings 3 and 4, 4 refreshes, with and without an older one | T785 |
| known: `a prison tells of a death again and again (D1063)` | none | 4 refreshes: triggers and morale of an ally and an enemy | T786 |
| known: `a stun by another stat (D1162)` | 7728 | the stats 1 and 2 as the second parameter: end and draws | T786 |
| known: `the dice of a maze (D1166)` | 7729 | an intelligence of 3 to 18 with a table with 5d4 to 1d4: end and draws | T786 |

D1054 reads outside of a table. D1058, D1061 and D1062 have no end in C++, and D1068 ends it: `BLOOD_ONLY`, in T785, T784 and T787. The tests use a thing with an equipping effect, the timings 4 and 7 (with 7 ApplyEffect does nothing in C++ either, as its inner effect gets the timing 11), and for D1062 an EFF file with `Item:CreateMagic`.

#### Slice 4: places

C++ about 500 lines, Blood about 480. First the place of the target after a move (T801).

**`fx/queue.blood`, the place of the target** (unsure 28, finding 8, `u11`). C++ gives each effect of a block the place where its target is **now**, as the place is a reference to that of the actor (`EffectQueue.cpp:657`, `Scriptable.cpp:1398`). Stage 2 has seen it in a run. Blood takes the place once.
Decision: as in C++, which the run of slice 4 has shown to differ by the way:
- It follows the target where C++ hands over the position of the actor itself: `AffectAllInRange` (`EffectQueue.cpp:2331`), the effects of worn things (`Actor.cpp:2708`), and by reading also the effects at the start of a cast (`Scriptable.cpp:1398`, 1400) and line projectiles (`Projectile.cpp:1093`). `ApplyEffectQueue` without a place has none to keep, so each effect gets the place of that moment.
- It stays at the old place where C++ has a copy: `ApplySpell` and all of `ApplyEffectQueue` with a place (`Interface.cpp:3714`), which includes the effects of a spell for its own caster (`Spell.cpp:286`), and the hit of a projectile (`Projectile.cpp:485`).
So the caller of `add_all` says whether the place follows, as comparing places cannot tell these apart. The launch place of a projectile is read after the projectile is made, as its effects for the caster can move him (`CreateProjectile`). Unsure 28 ends with it.

**`fx/movement.blood`** (T789 to T791)

- `dimension_door(mut world, fx, owner, target)` (4026, D1068, D1069): the kinds 0 to 3. Two that change places: first the target, then the owner goes to the old place.
- `teleport_field` (6328): the two rolls. C++ leaves their order open, so the test coder looks at which one comes first in the run, and the number of the seed shows it.
- `move_to_area(mut world, mut fx, target) needs {files}, Effects, GuiRules, Creatures` (5499): away from the area into the store of the game, waiting, and then `move_between_areas`. A target that cannot move (`AreaError`) stays where it is, with a line in the log.
- `knock(mut world, fx, owner)` (4061): door before container, only with a lock below 100.
- `find_traps` (4846, D1053, D1065): doors, illusions, containers, regions in the order of C++, as each test draws. `World.detect_illusions(mut world, id, skill, range)` with `actors_near`, `destroy_actor`, `cure_invisibility` (gets `pub`) and one `World.remove_level_effects` with the level 9.

**`fx/pictures.blood`** (T792, T793)

- `casting_glow(mut world, fx, owner, target)` for both opcodes (4561, D1046), `spell_hit` (4610) with `Rules.spell_hits` from `shtable.2da`, `visual_effect(mut world, mut fx, target)` (6129), `damage_picture` (5239, D1165): `World.play_damage_animation` gets a last parameter `hit: bool = true`.
- `play_sound(mut world, fx, target: Option<ActorId>)` (5305), `play_movie` (4989, `World.play_movie` of `rest.blood:122` gets `pub`), `display_text(mut world, mut fx, target)` (4522): a list of texts (`SrcMgr`, the first opcode that uses it), or of a 2DA. `World.number_list(mut world, name) -> Vec<u32>` is `GetListFrom2DA` (`Interface.cpp:4141`), read from the cache of tables each time.

**Defects.** D1046 (4565 to 4568), D1053 (4883), D1065 (4910 to 4914, `EffectQueue.cpp:1658`), D1069 (4031 to 4056), D1165 (5244, `Actor.cpp:2442` to 2448), and of D1068 the lines 4036, 4047 and 4064 and a target without an area (`Actor.cpp:5174`).

- D1046: the glow uses the picture of the hit for this one effect, and the table stays.
- D1065: C++ asks for the levels 0 to 8 one after the other and does not pass over what has ended already, so the text of the school comes up to nine times, and effects of the power 9 stay, although the comment says "all". Blood asks once with the level 9, and each effect has one text.
- D1069: an unknown kind moves the target to the free place nearest to the corner of the area. Nobody moves.

**Files for the coders.** Test: 4025 to 4084, 4519 to 4647, 4833 to 4941, 4989 to 4993, 5239 to 5248, 5305 to 5321, 5499 to 5541, 6126 to 6205, 6328 to 6343; `GSUtils.cpp` 1401 to 1438; `Actor.cpp` 2432 to 2500 and 5166 to 5184; `EffectQueue.cpp` 650 to 690; `SrcMgr.cpp`; the comments above `glows of casts`, `traps of areas in`, `exploring` and `characters that come back to an area`.
Implementation: the same lines of `FXOpcodes.cpp`; `movement.blood` 290 to 360; `party.blood` 265 to 330 and 585 to 612; `lock.blood` 195 to 222; `door.blood` 137 and 226; `container.blood` 47; `area_queries.blood` 166, 282, 306 and 331; `attack.blood` 105 to 135; `scripted_animation.blood` 137 and 450 to 540; `actor_drawing.blood` 94; `overhead.blood` 40 to 75; `damage.blood` 555 to 600; `speech.blood` 365 to 385; `spells.blood` 165 to 185 and 485 to 520.

**Older tests that change.** Unsure 28 changes results only where an effect moves its target in the middle of a block: none of the committed sections has one, as T761 draws no second effect. `damage.blood` has a new parameter with a default, so its callers stay.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes that move in {bg2,iwd2}` | 7731 | DimensionDoor 0 to 3 with an owner who is a person, a door or the target itself; the saved place; RandomTeleport with 1 to 200; a free place, a wall, another person there, a stat that forbids jumping: places, directions, search map, draws | T789 |
| `moves to another area in bg2` | 7732 | MoveToArea into the current area and into another one and back, a member, a stranger and somebody of the store, with a place and without, a direction or -1, all timings: area, store, list, the parameter 6 | T790 |
| `locks and traps by effects in {bg2,iwd2}` | 7733 | Unlock on a door, a container, both and none, locks 0, 99 and 100; FindTraps 0 to 4 with skills 0 to 200, secret doors, traps in and out of sight, blinded; illusions with levels up to 8 and one of them at most (D1065), creatures of an illusion, allies: what is found, draws, texts | T791 |
| `opcodes of pictures in {bg2,how,pst}` | 7734 | glows 0 to 40 with and without a length; spell hits 0 to 60 with both places; visual effects of the kinds 0 to 3 that exist and not, a second one, with the protection from it, on the dead, with a source place; damage pictures 0 to 18 with and without a hit: cells of the area and of the person with their time, palette and place, sounds | T792 |
| `opcodes of sounds and texts in {bg2,pst}` | 7735 | sounds with and without a target and on the dead, films, texts by number, from a list of both kinds and from one that is missing, with the protection from the text, is_variable: events and draws | T793 |
| known: `a glow with the picture of the hit (D1046)` | none | SpellCastEffect, then a cast with the same number | T792 |
| known: `illusions that are found (D1065)` | 7736 | three effects of the school 5 with the powers 0, 5 and 9: list and texts | T791 |
| known: `an unknown kind of a dimension door (D1069)` | none | the kinds 4 and 5 | T789 |
| `an effect behind one that moves its target` | none | a spell with a dimension door and a visual effect, with effects for the caster before them, by the three ways of stage 2: places | T801 |

D1053, D1068 and D1165 (from 19 on) end C++ or read outside: `BLOOD_ONLY`, in T791, T789 and T792.

#### Slice 5: spells

C++ about 510 lines, Blood about 420. First, before any handler casts, the tests for D989, D991 and D994 (T800, findings 5 and 6 of `review-stage12-2.md` of WS-11, 11 wrong versions survived there). They need no new C++: both engines are described in the rows of these numbers.

**`fx/spells.blood`** (T794 to T796)

- `cast(mut world, fx, owner, target: Option<ActorId>) needs {files}, Effects, GuiRules, Scripts` (4747, D1061, D1068): the kind 0 adds an action in front of all others with `World.named_action` and lets the owner act at once, the kinds 1 and 2 cast with `cast_directly`. Without a target it looks for an object at the place. The name of the spell that the owner is casting comes back after it.
- `cast_at` (4804): the same with a place.
- `learn` (4793): `teach_spell(…, parameter1 ^ LS_STATS)`. `add_spell` (5251): with the book of the innate ones. `forget_spell` (5265): by name, all that is memorized, or a number of them. The loop ends when nothing is left, as C++ counts down 4 billion times from a number below 0, with the same result.
- `identify` (4828), `store_variable` (5545: `fx.effect.variable`), `select_spell` (6099): `World.offer_spells(mut world, id, names, source)`, the list of the spell book for the GUI, and the event for the action bar.

**`fx/summons.blood`** (T797): `summon_monsters` (4130). `World.summon_row(mut world, table) -> (ResRef, ResRef, ResRef) needs {files}` is `GetResRefFrom2DA` (`Interface.cpp:4121`): one draw for the row also if there is only one. `World.summon` gets its `level` from the first parameter here for the first time: unsure 68 stays as in C++, see there.

**`fx/familiars.blood`** (T798): `make_familiar(mut world, owner: Option<ScriptableRef>, target, name, at, animation) -> Option<ActorId> needs {files}, Effects, Scripts, GuiRules, Creatures` (5609, D1068), `find_familiar` (5671), `familiar_bond` (5741), `familiar_marker` (5768, D1067). The fields `familiars`, `familiar_owner` and `familiar_blocked` are in `game_state.blood`.

**`actor_loader.blood:142`** (T802): a creature whose file has a Spell:Learn or Spell:Add learns it in the refresh inside of `fill_inventory`, and the loader then puts the books of the file over it. C++ adds both (`CREImporter.cpp:917`). C++ learns there only if the loader equips a weapon (the slot -1), otherwise at the first refresh in an area, and the taught spells stand before those of the file (both seen by the tests of slice 5). The loader merges: what the refresh has learned stays in front of the books of the file. IWD2 is the other way round: C++ reads its pages before the things (`CREImporter.cpp:1667` to `1680`), so the loader fills the books first and the taught spells come behind them (review 1, finding 13). The bonus for the ability still counts once (D959). The `shortcut:` goes.

**Defects.** D1061 for the two that cast (see slice 3), D1067 (5795 to 5798), D1068 (4750, 4773, 4779, 4807, and 5647 to 5649, which take a door for a creature). A missing area is no defect here (5623).

- D1067: the marker is applied by the familiar itself, so its caster is the familiar, which is never in the party, and `FamiliarOwner` stays 0 for ever. Blood asks for the caster first, and if they are not in the party for its summoner (`last.summoner`, which 5619 sets). After the upgrade to Throne of Bhaal there is none, and the number of before stays.

**Files for the coders.** Test: 4129 to 4183, 4745 to 4836, 5251 to 5289, 5545 to 5552, 5609 to 5804, 6097 to 6123; `Interface.cpp` 4121 to 4160; `Spellbook.cpp` 280 to 300 and 1020 to 1081; `Scriptable.cpp` 1219 to 1259; `CREImporter.cpp` 880 to 930; `learning_tests.blood` and its undo of D1152; `review-stage12-2.md` of WS-11, findings 5 and 6; `overlays_tests.blood`, `compound_animation_tests.blood`, `casting_tests.blood` at D989, D991 and D994.
Implementation: the same lines of `FXOpcodes.cpp`; `casting.blood` 495 to 550; `learning.blood` 20 to 70; `spellbook.blood` 108 to 130, 255 to 300 and 348 to 420; `modal.blood` 378 to 445; `scripting.blood` 266 to 300; `summons.blood`; `party.blood` 315; `rest.blood` 173 to 185 and 332; `actor_loader.blood` 100 to 145.

**Older tests that change.** `learning_tests.blood` undoes D1152 in `learned spells in`. The new section of Spell:Learn needs the same undo, so the function that does it gets a name and both use it. The test of the loader gets a creature with an effect that teaches.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes that cast in {bg2,bg2ee,iwd2}` | 7741 | both opcodes, the kinds 0 to 2, levels 0 to 20, the owner a mage, a dead one, a door; with a target and without, on a door, a container, a trap and nothing; a cast of his own running, which goes on: actions, projectiles, the name of the spell after it, triggers, draws | T794 |
| `opcodes of known spells in {bg2,how,iwd2}` | 7742 | Spell:Learn with the flags 0 to 31, known and not, a specialist in no case (D1152 has its undo in the test for the others), Spell:Add, Spell:Remove 0 to 3 with names of 7 and 8 letters and 0 to 3 pieces: book, texts, experience, draws | T795 |
| `opcodes of spell lists in bg2` | 7743 | CastFromList with a table, without one and with the second parameter; Identify for a member and a stranger; variables with names over two resources and the timings that wait | T796 |
| `summoned monsters in {bg2,how}` | 7744 | the kinds 0 to 11, a table with a name, tables with one to three columns and rows, experience 0 to 3000 of the creatures against levels 0 to 5000, caster and owner different: creatures, sides, picture, end | T797 |
| `familiars in {bg2,bg2ee}` | 7745 | the nine alignments and one that does not fit, the kinds 0 to 2, both expansions, blocked, not the protagonist, without an area; the death of the familiar and its upgrade; the marker in later refreshes; the line leaves out the owner of D1067 | T798 |
| known: `whose familiar it is (D1067)` | none | the members 1 to 3 as the owner | T798 |
| `creatures that their effects teach in bg2` | none | creature files with effects that teach, with and without a weapon that the loader equips: the book after loading and after a refresh | T802 |
| `creatures that their effects teach in iwd2` | none | the same for a creature file of IWD2 whose loader equips a weapon: a taught spell that its pages have too, a new innate one and a new one of a class | T802 |
| `types of things in use in {bg2,iwd2}` | none | ApplyEffectItemType for a dagger, a bow, arrows and a ring: with the dagger or the arrows in use, and in IWD2 with arrows put on beside the dagger | T787, D1170 |

D1061 for the casts and D1068 end C++: `BLOOD_ONLY`, in T794 and T798.

#### What waited for stage 3

All rows with "3" in "What waits for WS-12", all of `next-stage.md`, the tasks 2.1.14 and 2.2.14, and what `git grep` finds in `blood/`, the change and `migration/blood` for "stage 3" and `shortcut:`.

| What | Done in | Or why not, and who |
|---|---|---|
| to hit of level drain (D1056) | slice 1 (T779) | |
| two waiting effects that do not stack, whose handler refreshes the target (finding 1 of 2.2.14) | slice 1 (T799), with `Item:Remove`, which refreshes | |
| the base number of attacks in the test of D1161 (finding 2) | slice 1 (T799) | |
| a delayed magic weapon for two hands beside a shield (finding 3) | slice 1 (T799) | |
| of two equal poisons or diseases the last one works, `c08` | slice 1 (T799) | |
| `personal_stats_tests.blood:29`, stat 204 | slice 1 (T778) | |
| `stats_tests.blood:719`, `Enchanted` | slice 1: its icons | the bonus of the dexterity stays for good, as no opcode gives it |
| `item_spells_tests.blood:15`, `Casting` | slice 1 (T775) | |
| stand-ins `Icon:Display`, `AnimationStateChange`, `State:HoldNoIcon`, `Cure:Hold` | slice 1: real in new sections, `stay_in_list` in the old tests | |
| the seven eyes, which are not in the vectors | | stage 5: their handlers are in `IWDOpcodes.cpp` |
| `AvatarRemovalModifier` (`WorldVectorsOpcodes.h:1661` says stage 3) | slice 3 corrects the comment | stage 4: the handler is at 8040 |
| the limit of 255 of `IE_IMMUNITY` | slice 2 (D1164) | |
| dispelling by school and secondary type through an opcode | slice 2 (T783) | |
| `.BitOr` in `stat_changes.blood:112` (D1049) | slice 2 | the function stays as it is for the committed lines, and no handler calls it |
| `PolymorphCache` | slice 3 (T785) | |
| Item:Create, Item:Equip, Item:RemoveInventory, polymorph as D1158 and D1160 | slice 3 | DropWeapon (0xeb) is of stage 4 |
| the place of the target after a move (28, finding 8, `u11`) | slice 4 (T801) | |
| the first opcode of `SrcMgr` (4530) | slice 4 (T793) | the two actions are of WS-13 |
| tests for D989, D991 and D994 | slice 5, first (T800) | |
| `actor_loader.blood:142`, `shortcut:` | slice 5 (T802) | |
| the undo of D1152 in vectors for Spell:Learn | slice 5 (T795) | |
| the level of `World.summon`, unsure 68 | slice 5 (T797) compares it | the user decides, as a comment of C++ doubts it. It stays as in C++ until then |
| "its other callers are in stages 3 and 5" (`World.summon`) | slices 3 and 5 | stage 5 for IWD |
| `death.blood:240`, `stats.blood:407` | | stage 4: ProjectImage and PuppetMarker |
| `combat_tests.blood:113` | | stage 5 |
| `dispatch.blood:198`, `shortcut:` | | stage 6, with the last handler |
| ticks with real effects, the files of BG1 and BG2 | | stage 7 |
| a bonus with a delay counts twice for one refresh (D1022), an effect that waits counts as the best one | | known and low, nobody |

### Stage 4

Five slices, in this order: **numbers** (stats, states, concealment, things that may be used), **contingencies** (casts that wait for a condition, sequencers), **copies** (images, puppets, life, things, spells given back), **effects** (effects that end, change or cast others), **area** (traps, notes, tracks, projectiles, moves, variables).
Five and not four, as the contingencies are a slice of their own and the other 49 handlers without them would give slices of more than 20 with code of their own.
Abbreviations as in the stages 2 and 3: `{files}` is `std.Log, gemrb.res.Resources`, a number without a file is a line of `FXOpcodes.cpp`, `u` is `mut world, fx, target`. All signatures here have `gemrb.world` in front of the types of the world.
The signatures were not compiled. The test coder of a slice writes them as stubs first and writes here what changes. The stage stays on Blood 0.0.23.

| Slice | Handlers | With code of their own | C++ lines | Blood, about | Files in `blood/fx` |
|---|---|---|---|---|---|
| 1 numbers | 54 | 21, one of them a single line | 690 | 430 | `stats.blood`, `states.blood`, `protections.blood` |
| 2 contingencies | 5 | 5 | 360, and 100 of `GSUtils.cpp` | 330 | `contingencies.blood` (new), `basics.blood` |
| 3 copies | 12 | 12 | 200, and 150 of `Actor.cpp` | 380 | `copies.blood` (new), `things.blood`, `harm.blood`, `spells.blood` |
| 4 effects | 15 | 11 | 420 | 380 | `basics.blood`, `cures.blood`, `harm.blood`, `protections.blood`, `spells.blood`, `summons.blood` |
| 5 area | 17 | 17 | 570, and 60 of `Map.cpp` | 480 | `area.blood` (new), `movement.blood`, `pictures.blood` |

**Where stage 4 ends**

| To | Through | What crosses |
|---|---|---|
| stage 5 | `dispatch` | `not_ported` keeps only the names of the Icewind Dales and of PST |
| stage 5 | the seven eyes | SevenEyes (8528) is of this stage, but what the single eyes do is in `IWDOpcodes.cpp`. The stand-ins for the eyes, `DeathWard` and `Bane` stay |
| stage 5 | `BleedingWounds` | SlowPoison (8355) also slows wounds. It changes their effects in the list, and the handler that reads them comes in stage 5 |
| WS-13 | `World.named_action` | CutScene2 (7776) adds the action StartCutScene to the game, as Spell:Cast adds ForceSpellRES. C++ runs the script at once. `COND_DIED_ANY` asks `Scripts.check` |
| WS-15 | events | CreateContingency, Sequencer:Create and Farsee ask for a window. The circles around tracked creatures are drawn by the GUI, so the world only keeps who tracks and how far |

**The stand-ins.** The committed sections keep theirs. Later handlers must not change what these sections compare, so Blood uses `stay_in_list` in the same places:

- `state_world`, `harm_world` and `later_world` in `opcode_stats_tests.blood` have `AvatarRemovalModifier`, `Cure:CasterHold` and `Icon:Remove` already.
- `opcode_things_tests.blood:555` (`ApplyEffectCurse`, slice 4) and the kind of the summoned creatures in the same file (`AvatarRemovalModifier`, slice 1) get a call of `stay_in_list`. They work today only because nothing is ported.
- `opcode_bodies_tests.blood:921` (`PuppetMarker`) and `opcode_places_tests.blood:483` (`Protection:String`) have their call and stay.
- New sections use `LastWorld(game)`: `LaterWorld`, but with stand-ins only for what stage 5 has: the eyes, `DeathWard` and `Bane`. In Blood `last_world`.

**The vectors of this stage.** More sections at the end of `OpcodeVectors` and of `KnownOpcodes` in `blood/e2e/WorldVectorsOpcodes.h`, with the line form of stage 2 and `WaitingTime` of stage 3. The seeds are 7801 to 7846.
Rules as before: an input that reaches a D number is not drawn and has a section `known: ...`, and what ends C++ goes to `BLOOD_ONLY` in `vector_sections_tests.blood`. Where the table says "each with a delay", half of the cases have the timing 3, 4 or 7.

Existing sections cover these services, so no new section repeats them: `casting in`, `casts in special places in`, `glows of casts`, `traps of areas in`, `exploring`, `carrying ...`, `summoned creatures ...`, `opcodes of summons in`, `several creatures from one summons`, `learned spells in`, `opcodes that cast in`, `opcodes of overlays in`, `opcodes that hold in`.

#### Work after a nested call, and open point 101

`end_entry(…, true)` ends the entry and lets the queue take a live timing back. So nobody can see that something else has ended the effect meanwhile. ApplyEffect with an inner RemoveEffect of its own opcode is such a case: in C++ the outer effect ends, in Blood it comes back.

Done in slice 2, before the first handler that needs it:

- `LiveEffect` gets `is_working: bool = false`: its handler works now, and a nested refresh passes it over.
- `hold_entry(mut world, target, mut fx)` in `fx/stats.blood` sets the mark and calls `keep`. The entry **stays live**, so RemoveEffect, a dispel, a cure and `find_opcode` see it as C++ does. `put_back` already keeps an entry ended that something else has ended.
- `apply_all` passes over an entry with the mark. `apply_effect` takes the mark off after the handler, beside `is_over`, and the caller writes that back. `add` and `add_first` take it off too, as they do with `is_over`.
- A handler that only gives its effect a new time (StaticCharge) needs no mark: it writes the new time with `keep` and then casts.

`apply_file_effect` changes from `end_entry(…, true)` to `hold_entry`. Item:CreateInSlot and Item:CreateMagic keep `end_entry(…, true)`, as open point 73 describes them.
So the rule has three cases. **`end_entry`** for a handler that is done after its work, **`hold_entry`** for one that stays in the list, **`end_entry(…, true)`** only for one that becomes another effect.

#### The handlers that refresh, or use their effect after a nested call

An entry that waited in the list is live while its handler works. An entry that stays in the list works in each refresh. Each row comes from reading the C++ and the Blood functions that the port calls.

| Handler | What refreshes or is nested | What it does first | Defect |
|---|---|---|---|
| CastSpellOnCondition (0xe8) | `cast_directly` applies the effects of the spell for the caster, and a spell at oneself reaches the target. It is **always** in the list, so it casts again in each nested refresh | a contingency: takes names and level, then `end_entry`. Any other: `hold_entry`, and the marker in the parameters 4 and 5 is written before the cast | D1093, endless |
| Sequencer:Activate | the same, four times, on the owner too | ends the stored sequencer and its own entry, then casts from a copy of the names | D1172, endless |
| Sequencer:Store, CreateContingency, Sequencer:Create | nothing. Using up a spell refreshes nobody | nothing | |
| ApplyEffect (stage 3) | its inner handler | `hold_entry` in the place of `end_entry(…, true)` | open point 101 |
| ApplyEffectCurse | the handler of its inner effect, which has the number 0. It stays in the list with the result of the inner one | `hold_entry` | D1175 |
| ApplyEffectRepeat | adds its inner effect to the target, one or many times. It stays in the list | `hold_entry` | D1175 |
| StaticCharge | `Effects.apply_spell` on the victim, or `World.damage`. A spell that is thrown back comes to the one who cast it, who mostly is the target | writes the new time, the timing 4 and one charge less with `keep`. The time is ahead, so a nested refresh passes it over | D1175 |
| GenerateWish, ApplyEffectsList | `Effects.apply_spell` on the target | `end_entry` | D1175 |
| SetTrap | after a failure `apply_spell` on the target, after a success `cast_directly_at`, which applies the effects for the caster | `end_entry`, after the numbers were read | D1175 |
| DropWeapon | `drop_slot` and `drop_items` call `clear_slot`, which refreshes for a worn thing with effects. Two weapons would fall | `end_entry` | D1175 |
| Item:CreateDays | nothing, as the thing goes into the backpack | nothing | |
| DrainItems | nothing: it only changes charges | nothing | |
| ProjectImage | copies the list of its target, in which its own entry is. The copy refreshes, and in C++ makes a copy of itself | `end_entry`, before the list is copied. Only live and waiting effects go to the copy | D1094, endless |
| PuppetMarker | destroys its own target if the master is gone. `destroy_actor` only marks him | nothing | |
| the master of a puppet (`refresh_effects`) | destroys the puppet, and refreshes nobody | nothing | |
| Disintegrate | nothing, but it becomes another opcode with the timing 1. The death comes in the next refresh, as with KillCreatureType | nothing: an entry that is over takes it through `is_over` | |
| MassRaiseDead | `move_between_areas` and `resurrect` of each member, also of the target. Moving refreshes only somebody who was in no area, and a second raising finds nobody dead | nothing | harmless |
| SwapHP | `change_base` of the hit points reacts, and `die` ends effects. It refreshes nobody (followed through the cures, `set_modal` and the reward) | reads both numbers before the first change | |
| MagicalRest | `refresh_actor` changes two base stats, whose reactions refresh nobody. Charged things do not refresh | nothing. It removes effects after the rest | |
| RestoreSpells, Spelltrap | nothing: the book changes, no stat does | Spelltrap writes the parameter 3 as 0 before it gives back | |
| UncannyDodge, SetConcealment, all plain stats | nothing: no reaction of `World.react` refreshes, but for the spells of a kit after a change of level | nothing | |
| Stat:SetStat | `adjust_stat` of **any** stat. A level applies the spells of a kit, and one of them can refresh. In this refresh the stat is set already, so nothing reacts again | nothing. `hold_entry` would be wrong here: the nested refresh starts from the base, and needs this change too | harmless |
| NPCBump, VisualRange and others with `in_list` | `adjust_stat`, and no reaction for these stats | nothing | |
| SevenEyes | `change_base_bits` of the extended state, and `teach_spell`, which gives no experience with this flag | nothing | |
| OffscreenAI | wakes the target and refreshes nobody | nothing | |
| RemoveEffect, RemoveEffectsByResource, Icon:Remove, the cures | end **entries in the list**, also their own one (RemoveEffect of 0x151). Nothing is nested | nothing: `put_back` keeps what has ended | |
| SlowPoison | writes into other entries of the list | nothing, as it is never one of them | |
| IWDEEMonsterSummoning | `World.summon` refreshes the new creature and not the target | makes the end of the creature before it, as the other summons do | |
| TeleportToTarget, WingBuffet | `set_position` refreshes nobody | nothing | |
| RemoveProjectile | ends projectiles and entries of the target | nothing | |
| IWDVisualSpellHit, AlterAnimation | a projectile without effects | nothing | |
| CutScene2 | an action that waits | nothing | |
| all others of slice 5 | nothing of the target | nothing | |

In Blood only these refresh: putting on and taking off things (`inventory.blood:547`, 554), leaving the party (`party.blood:377`), coming into an area from nowhere (`area_loader.blood:162`), new creatures (`summons.blood:63`, `spawns.blood:184`, `fx/familiars.blood:53`) and the tick (`timer.blood:53`). So a spell refreshes its target only through an effect that does one of these, such as Item:Equip.
`hold_entry` is only for a handler whose own work is the nested call. One that changes a stat itself must work in the nested refresh too.
The review makes a wrong version for each row with a defect.

#### Slice 1: numbers

C++ about 690 lines, Blood about 430. **The first step of its test coder is T804, the four tests of task 2.3.16**, before anything else. They need no new C++ and no code:

- `f13` (D1170): in BG2 somebody puts on arrows and then a dagger. An ApplyEffectItemType for the type of arrows does nothing. In `opcode_bodies_tests.blood`, beside line 834.
- `f14` (D1067): a FamiliarMarker whose caster is a member and whose summoner is another member. The caster is the owner. In `opcode_spells_tests.blood`, beside line 546.
- `f15`: Bounce:SpellDec and Protection:SpellDec that reach 0 end with their sound, and the spell that gives such a protection from itself stops there. In `opcode_protections_tests.blood`, beside line 511.
- `f06` (D1068): a dimension door for somebody without an area does not change their place. In `opcode_places_tests.blood`, beside line 552.

Each of them has to fail on its wrong version in `mutants-stage3-2.txt`.

**`fx/stats.blood`** (T805 to T807). 33 handlers are one arm in `dispatch`:

- `in_list(u, stat)`: DamageLuck (7042), VisualRange (7263), HideInShadows (7556), DetectIllusions (7564), SetTraps (7572), ToHitBonus (7579, D1078), WildSurge (7604), MeleeHit (7657), MeleeDamage (7665), MissileDamage (7673), FistHit (7689), FistDamage (7697), NPCBump (7841), OffhandHit (7891), RightHit (7900), Protection:Tracking (7936), TurnLevel (8216).
- `sets(u, stat)`, the second parameter into the stat: CheckForBerserk (7011), BerserkStage1 (7018), DisableOverlay (7720), ExistanceDelay (7750), DisableChunk (7759), Protection:Turn (7768), CanUseAnyItem (7860), AlwaysBackstab (7870), TimelessState (7966), AvatarRemoval (8040). NoCircle (7681) sets 1, and Title (7706) the first parameter into one of two stats.
- `NotApplied`: fx_crash with its four names (7249: `*Crash*`, `DisplayEyesOverlay`, `MakeUnselectable`, `Spell:ApplySpellOnMove`), and Unknown (8676, which no `effects.ids` names), which writes an error into the log. The resource of ChangeBackstab (8614) goes into `backstab_spell`. Protection:String (7341) writes 0 over its second parameter, so it takes `mut fx`.

With code of their own:

- `proficiency(u)` (6716): only if the stat is lower. From 256 on `NotApplied`.
- `berserk_second(u)` (7025): the stat and the state.
- `bard_song(u)` (7051): ends the songs with other numbers, then sets `bard_song`. The number of different songs in the book is the limit, and it counts only in IWD2, see open point 104.
- `backstab(mut world, mut fx, target)` (7271): the timing 1 becomes 9 before the change.
- `explore(u)` (7348), `disable_summons(u)` (7403), `chaos_shield(u)` (7827: the amount, one of two icons, the overlay of a bounce).
- `force_surge(u)` (7596) is `change(…, 1, parameter2, false)`. The value is always 1 and the kind is the second parameter, see open point 107.
- `scripting_state(u)` (7612): the numbers 0 to 99. C++ allows 100, which is the stat 256 and changes nothing. `change_stat` refuses it too.
- `critical_bonus(u)` (7849, D1176): `World.is_about_weapon` of `attack.blood:222`, which loses its `priv`, with the weapon in use. The weapon counts only if the effect asks for it: the kind 1, a type of thing, or `is_variable` 1 to 3. While the weapon does not fit, the effect stays in the list and adds nothing (D1180). The stat follows the weapon only in a refresh (open point 139). That is so for a weapon without a file too: it does not fit. A plain bonus works without any file, as T784 needs.
- `concealment(u)` (8078, D1077) and `uncanny_dodge(u)` (8098, D1079, D1080), see below.
- `set_stat(mut world, mut fx, target)` (8137): the kind of the change is the high word. 387 to 399 become DamageBonusModifier2 with the second parameter of the table `4, 2, 9, 3, 1, 8, 6, 5, 10, 7, 11, 12, 13`, 400 is the encumbrance, and all others from 256 on end.
- `save_bonus(u)` (8271): the five of `SAVING_THROWS`, each with `change`.

**`fx/states.blood`**: `set_any_state(u)` (8333: a spell state in IWD2 or with `is_variable`, else a bit of the extended state for 0 to 10. The number 64 sets the luck of the damage to 255, see open point 124). `golem_skin(u)` (8022): as `stone_skin` with another stat, without images. `modal_check(u)` (8652). `seven_eyes(u)` (8528). `offscreen(u)` (7742).

**`fx/protections.blood`**: `no_backstab(u)` (7729: stat, bit and spell state). `usability(mut world, mut fx, target)` (8168, D1082). The names of the kinds 10 and 11 are compared as in C++: the kind 10 the long name with the text, the kind 11 the resource with the script name.

**`gemrb.world`**: `attack.blood:352` reads the concealment without the mask (D1077).

**Defects.** D1077 (8081, `Actor.cpp:7540`), D1078 (7583), D1079 (8103), D1080 (8102), D1082 (8197), D1176 for the weapon (7852), D1180 (7853).

- D1077: the amount is held between 0 and 100. The low byte of the stat is the concealment of the target, and what is above it is the malus of the attacker. The low byte never gets more than 100, as two effects would carry into the malus. `attack.blood:352` is `(stat >> 8) + (stat & 0xff)`. Each half is held at 100 where a handler adds to it, and not where the blow reads it, as T681 puts a malus of 101 into the stat. The committed fights have 36 (`& 0x64` leaves it at 36) and 0x3200, so they stay.
  The stat has a limit of 255 (`Actor.cpp:1504`, `HIGHEST` in `stat_changes.blood`), which cuts every malus. So the handler writes the modified stat itself, as `immunity` does for D1164, and the limit for all others stays.
- D1177: the blindness of IWD2 (`states.blood:376`) adds 50 to the malus in the same way, without the limit, and the malus is at most 100. C++ has 255 there, which is a concealment of the blind and no malus. `changed_person` in `opcode_stats_tests.blood` undoes exactly this for the older sections.
- D1078: the handler gives `Applied`, as the nine bonuses around it do. The flag `SPECIAL_UNDO` of the opcode stays, as `undo_spell` reads it.
- D1079, D1080: the handler reads the value of **this** refresh and not of the one before. Up to 0xff the amount takes the place of the low byte and the two bits stay. Above, the bits are added. 0 clears both. Below 0 nothing changes but a line in the log. This stat has the limit of 255 too, so the handler writes the modified stat itself.
- D1082: the marker is written in each application, as 1 or as 0.

**Files for the coders.** Test: 6716 to 6727, 7011 to 7066, 7249 to 7282, 7341 to 7356, 7403 to 7412, 7556 to 7585, 7596 to 7623, 7657 to 7774, 7827 to 7873, 7891 to 7906, 7936 to 7942, 7966 to 7972, 8022 to 8046, 8073 to 8202, 8216 to 8220, 8271 to 8280, 8333 to 8353, 8528 to 8541, 8614 to 8618, 8652 to 8682; `Actor.cpp` 3406 to 3460, 7347 to 7361 and 7530 to 7560; `WorldVectorsOpcodes.h` 560 to 600 and 1700 to 1830; `opcode_stats_tests.blood` 1 to 445; `opcode_numbers_tests.blood` 1 to 70.
Implementation: the same lines of `FXOpcodes.cpp`; `fx/stats.blood` 40 to 135 and 430 to 460; `fx/states.blood` 360 to 390; `fx/protections.blood`, `stone_skin` only; `attack.blood` 195 to 260 and 335 to 372; `items.blood` 440 to 470; `stat_changes.blood` 85 to 130.

**Older tests that change.** `opcode_things_tests.blood`, the summons: `stay_in_list` for `AvatarRemovalModifier`. `equipment_tests.blood:1557` puts the marker of an item by hand and stays, as it refreshes nobody. Tests that tie `TiedEffects` and use one of these names by chance are shown by the run, and are reported and not changed.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `last opcodes of numbers in {bg2,bg2ee,how,iwd2}` | 7801 | the 33 plain ones without ToHitBonus, and proficiency, berserk, backstab, explore, summons, chaos shield, surge, scripting states 0 to 101, saves; kinds 0 to 5, amounts -30 to 130; each with a delay | T805 |
| `opcodes of skins, states and eyes in {bg2,bg2ee,how,iwd2}` | 7802 | stone skin of a golem 0 to 3 with its sound, on the living and the dead; State:Set 0 to 12 and 64 with `is_variable` 0 and 1; the modal check with each state; the eyes 0 to 6, twice, with and without a spell | T807 |
| `stats set by their number in {bg2,bg2ee}` | 7803 | the numbers 0 to 401 with the kinds 0 to 5: stats, the opcode that the effect has afterwards | T807 |
| `songs in {bg2,iwd2}` | 7804 | up to three songs with the numbers 0 to 3, a book of songs or none: the song, the list | T805 |
| `critical hits by weapon in bg2` | 7805 | the kinds 0 and 1, types of things, `is_variable` 0 to 3, a weapon for each hand | T805 |
| `things that may be used in {bg2,bg2ee}` | 7806 | the kinds 2 to 11, the powers 0 to 2, a member who can be exported, names that fit or not; whether the thing may be used | T808 |
| known: `concealment of 0 to 100 in percent (D1077)` | none | the amounts 0, 20, 36, 50 and 100 in both halves, two effects, and then 20 blows | T806 |
| known: `the blind in IWD2 (D1177)` | none | one or two blindnesses, alone and with a concealment of 20 in each half, and then 20 blows by and against the blind | T806 |
| known: `a bonus to hit for good (D1078)` | none | the timings 0, 1 and 9, 4 refreshes | T806 |
| known: `bits and end of an uncanny dodge (D1079, D1080)` | none | 0x100 and then 5, 0x200 that ends, 0 behind both, 4 refreshes | T806 |
| known: `somebody who fits no longer may use a thing (D1082)` | none | the allegiance changes between two refreshes | T808 |

#### Slice 2: contingencies

C++ about 360 lines and 100 of `GSUtils.cpp`, Blood about 330. First `is_working` and `hold_entry` with T812 (open point 101), test first, then the handlers.

**`gemrb.world`**

- `World.nearest_of(world, id, sees: bool) -> Option<ActorId>` and `World.nearest_enemy_of(world, id, sees: bool, is_seen: bool) -> Option<ActorId>` in `modal.blood`, beside `can_see_actor` (GetNearestOf, GetNearestEnemyOf, `GSUtils.cpp:1994`, 1950, D1091). C++ walks from the last actor to the first and sorts by distance, and of two at the same distance the first one that was added counts: the test decides this with two actors at the same distance.
  Somebody neutral has no enemies. `can_see_actor` asks for `GA_NO_DEAD` only. It gets the flags as a parameter, as these two also leave out who is not there at this hour (`GA_NO_UNSCHEDULED`).
- `WorldWindow` in `events.blood` gets `Sequencer(SequencerWindow)` with `member`, `level`, `count` and `is_sequencer`: P0, P1 and P2 of C++, whose high word 2 tells the sequencer from the contingency.

**`fx/contingencies.blood`** (T809 to T811)

- `cast_on_condition(mut world, mut fx, owner: Option<ScriptableRef>, target) -> Result needs {files}, Effects, GuiRules, Scripts` (6457). Its order is that of C++: using up the spells in the first application, the icon, no area, whom the spell is for, the condition, the limits, the cast.
- `aim_of(world, fx, owner, target) -> Option<ActorId>` (6513 to 6535): 0 the target, 1 who hit last and is not the owner, 2 the nearest enemy, all others the nearest one.
- `is_met(mut world, fx, target, aim) -> bool` (6545 to 6646) and `waits_for_round(kind: u32) -> bool`. A trigger is found with `matching_trigger` and the mark `PROCESSED_EFFECTS`.
- `stored_spells(fx) -> Vec<ResRef>`: the resources that are not empty. C++ has four. Blood has three, as no file, save or window fills the fourth (open point 20).
- `use_up_stored(mut world, fx, target)` for 6481 and 7167: `Spellbook.cast` for each name that has a file.
- `offer_sequencer(mut world, fx, target, is_sequencer: bool)` for CreateContingency (6731) and Sequencer:Create (7185): a second one from the same source is refused with a text, and only a member gets the window. In a cutscene only the contingency does nothing. For a member the contingency also writes the number of the spell it comes from into `last.spell_on_me` (6751).
- `store_sequencer` (7162), `activate_sequencer(mut world, fx, owner, target)` (7206).

**Defects.** D1071 (6662), D1072 (6573, 6578), D1091 (`GSUtils.cpp:1973`, 2009), D1093 (6698 to 6705), D1172 (7222 to 7228), D1173 (6686 to 6693), D1174 (6547 to 6555, 6627, 6631), D1176 for a cast on a condition without an owner (6511, 6648, 6677 to 6704): the effect stays and casts nothing.

- D1071: the conditions 16 to 18 (somebody dies, the target dies, is turned) keep what they have found. The limit of half a second then counts for all conditions of this kind. Died has no mark for what a refresh has seen, so without the limit it would cast in each refresh until the trigger is cleared. A refusal takes the marker away in C++. For these three conditions it stays, or every second refresh would cast.
- D1072: the distance is measured to the nearest one. The kind "extra" (14) does this already.
- D1091: "the origin sees" asks whether the origin sees the other one. So somebody who is blind or has a short sight does not find an enemy only because the enemy sees him. Somebody dead finds nobody with this question, as in C++, where nobody sees a dead one.
- D1093: a contingency ends before it casts. Any other effect writes the one whom it aims at and the time into the parameters 4 and 5, holds its entry and then casts. In C++ the marker comes after the cast. This holds for the entry itself. The loop outside goes on behind it, so what stands there works in the nested refresh and once more, as in C++ (open point 137).
- D1173: `GetSpellDistance` with a place gives pixels, and `WithinPersonalRange` takes feet and multiplies again. Blood asks `is_within_range` with the feet of `casting_distance`. So a fire shield no longer answers an archer at the other end of the screen, which the comment "fire shields also have a range check" asks for. A spell with the range 0 still fails.
- D1174: the hit points have a sign. Somebody with less than 0 hit points has less than half.
- D1172: the names and the level are read, then the stored sequencer and the own entry end, then the spells are cast. Afterwards the owner goes on with the spell that he was casting (unlike C++, open point 117).

**Files for the coders.** Test: 6457 to 6713, 6731 to 6754, 7162 to 7228, 5378 to 5457; `GSUtils.cpp` 563 to 620 and 1938 to 2034, 2036 to 2070; `Core.cpp` 175 to 217; `ie_types`/`opcode_params.h` for `COND_*`; `WorldVectorsOpcodes.h` 3380 to 3465 (`opcodes that cast`); `opcode_spells_tests.blood` 1 to 200; `opcode_bodies_tests.blood` 700 to 835.
Implementation: the same lines; `fx/queue.blood` 115 to 210; `fx/basics.blood` 40 to 110; `fx/spells.blood` 20 to 90; `effects.blood` 25 to 95; `casting.blood` 495 to 550; `modal.blood` 300 to 345; `combat.blood` 120 to 130; `scripting.blood` 385 to 405; `spells.blood` 372 to 388; `spellbook.blood` 250 to 275.

**Older tests that change.** None by their lines. T787 with the inner magic weapon (D1062) has to stay green with `hold_entry`.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `casts on a condition in {bg2,bg2ee,iwd2}` | 7811 | the conditions 0 to 22 without 8, 9 and 16 to 18, the aims 0 to 3, one to three spells with a file and without, a contingency or not, hit points from 0 on (from 5 on where somebody has to be near, as nobody sees the dead, D1091), triggers that a refresh has seen and new ones, the owner the target, a door; hasted and slow, 6 refreshes at ticks where a round begins and others: casts, icons, book, parameters 4 and 5. Enemies see the target and he sees them (D1091). The distance is small or the spell has the range 0 (D1173) | T809 |
| `sequencers in {bg2,bg2ee}` | 7812 | the window for a member and a stranger, twice from the same source, in a cutscene; storing one to three spells that the book has or not; activating with one, two and no stored ones, owner a person or a door, on himself and another: casts, list, book, events | T811 |
| `contingencies for a time of the day in bg2` | none | the four times, at the start of six hours and a tick before, on himself and on an enemy | T809 |
| known: `a contingency for the distance of an enemy (D1072, D1091)` | none | enemies at 3, 6, 20 and 26 feet and a friend nearer, the sight of the target and of the enemy 30 and 2 | T809 |
| known: `contingencies for a death and for a turning (D1071)` | none | the conditions 16 to 18 with and without their trigger, twice in one tick | T809 |
| known: `a contingency below 0 hit points (D1174)` | none | the hit points -5, 0 and 5 with the five conditions | T809 |
| known: `the range of an answer to a hit (D1173)` | none | a spell of 5 and of 30 feet, a sight of 14 and 40, a hitter at 4, 10, 20 and 60 feet | T809 |

D1093 and D1172 are endless in C++: `BLOOD_ONLY`, in T810 and T811. The missing owner (D1176) ends C++: Blood only, in T809. The spell for both is one with an effect on the caster that refreshes him, such as Item:Equip. T812 has no vectors: its case works in C++, and the test names the lines.

#### Slice 3: copies

C++ about 200 lines and 150 of `Actor.cpp`, Blood about 380.

**`gemrb.world`**

- `World.copy_actor(mut world, id, is_mislead: bool = true, has_effects: bool = false) -> ActorId` (CopySelf, `Actor.cpp:10707`). Without `is_mislead` it copies things, the personal data of a member and the book, with `copy_inventory` and `copy_spellbook`. With `has_effects` the copy gets the list as it is, and is refreshed (D1094). Both `shortcut:` lines at `death.blood:240` go. The caller in `death.blood:213` stays as it is.
- `World.check_puppet(mut world, id, previous: [u32])` in `stats.blood`, called in `refresh_effects` right after `Effects.apply_all` (CheckPuppet, `Actor.cpp:2638`, 2769). The `shortcut:` at `stats.blood:407` goes. The kind 1 makes the master invisible, the kind 2 holds him with an icon, or destroys the image if his casting was interrupted. The stats of the master come from the marker of the puppet, so they count one refresh later, as in C++.
- `Spellbook.restore(mut book, rules: BookRules, level: u32, kind: u32) -> u32` in `spellbook.blood` (RestoreSpellLevel, `Actor.cpp:9333`, D1088 to D1090): from this level down to 1, the first used spell of a book that counts. It gives the level of the spell, or 0.
- `refresh_actor` (`rest.blood:456`): a short rest gives back spells of 10 levels for each hour. The `shortcut:` above it goes.

**`fx/copies.blood`** has all handlers of this slice. T813, T814: `project_image(mut world, fx, target) -> Result` (6836) and `puppet_marker(mut world, fx, target)` (6890). The spell of the image comes with `Effects.apply_spell`, the level drain of a simulacrum and its end with `made_effect`, and the marker with `apply_copy`.

**Others** there: `raise_party(mut world, fx, owner)` (7877, with `raise` of `harm.blood`; it needs no target), `disintegrate(mut world, mut fx, target)` (6908), `swap_hit_points(mut world, fx, target)` (8626), and in the same form `drop_weapon` (7284), `create_for_days` (7149), `drain_items` (6987), `drain_spells` (6998) and `restore_spells` (7256). `spell_trap(mut world, mut fx, target)` (7231), `magical_rest(mut world, target)` (8048).

**Defects.** D1076 (7156), D1087 (7153), D1088 (`Actor.cpp:9346`), D1089 (`Actor.cpp:9349`), D1090 (`Actor.cpp:9339`), D1094 (6840, `Actor.cpp:10760`, 2702), D1175 for DropWeapon, D1176 for MassRaiseDead without an owner, D1178 (8632 to 8634).

- D1094: in C++ each effect of the list is applied to the copy **for the first time**. So the aid of a cleric adds its hit points to a base that has them already, dice are rolled again, an effect with a delay counts it again from a number that is already a time of the game, and an effect for the whole party reaches the party a second time. A ProjectImage that waited is in the list and makes a copy of the copy, without end. Blood gives the copy the entries as they are, without those that have ended, without all of ProjectImage and without one that is working (the image can come from the inner effect of an ApplyEffect, a curse or a repetition), and refreshes it. Another ProjectImage that still waits would make one more image from each copy.
  The vectors compare copies with effects that do nothing else the first time.
- In C++ the caster of the effects of an image is the image, as each one is added anew. In Blood it stays the one of the entry (a part of D1094). The test replaces it.
- The script of a mislead image: only its name counts. The AI flag that C++ hands on has no effect, as its slot is not that of the AI script (`Scriptable.cpp:135`).
- DrainItems does nothing with `FixedMoraleOpcode`, which both `bg2` and `bg2ee` have in `gemrb.ini`.
- A mislead image of somebody without a class script gets the name `Nonem` (open point 132), and the armor class of an image is 0 and its bonuses (open point 133). The vectors have both.
- D1094, worn things: in C++ their effects count twice, from the thing and from the list. So the vectors have only things without effects, and a test has a shield.
- D1178: the hit points are compared with their sign, on both sides.
- D1076: what the thing has in C++ is the length that is left, 0 for an effect that stays for good from exactly this tick on. The end of the thing is the hour in which the effect ends, plus 255, as `inventory.blood:1162` reads it. An effect without an end gives a thing without an end, which is 0.
- D1087: without a member 1 a familiar gives the thing to nobody.
- D1088 to D1090: wizard is every book that is not one of a priest. The kind 0 asks for the books of wizards (in IWD2 bard, sorcerer and wizard), 1 for those of priests (cleric, druid, paladin, ranger and the domains), and all others for wizards first, then priests, then the rest (innate spells, songs, shapes). Within one kind the level counts before the book: first the level, then the books in this order.
- The short rest asks for the levels 1 to 15, one after the other. Each time it takes the lowest level that has a used spell, and takes this level off what is left. It stops when nothing is left. As in C++, the last spell may have a higher level than what is left.

**Files for the coders.** Test: 940 to 957, 6836 to 6926, 6987 to 7008, 7149 to 7158, 7231 to 7260, 7284 to 7302, 7877 to 7888, 8048 to 8057, 8626 to 8640; `Actor.cpp` 2638 to 2680, 2700 to 2720, 2766 to 2772, 9333 to 9392, 10707 to 10763; `Spellbook.cpp` 814 to 836 and 872 to 905; `EffectQueue.cpp` 390 to 405 and 860 to 880; `Inventory.cpp` 728 to 765; `spellbook_tests.blood` 400 to 425; `death_tests.blood` 60 to 110; `item_spells_tests.blood` 285 to 335.
Implementation: the same lines; `death.blood` 200 to 285 and 403 to 436; `stats.blood` 405 to 440; `rest.blood` 453 to 480; `spellbook.blood` 110 to 160, 250 to 300 and 455 to 475; `inventory.blood` 985 to 1035, 1150 to 1215 and 1340 to 1385; `fx/harm.blood` 150 to 200; `fx/things.blood`, its first 60 lines; `effects.blood` 110 to 145; `fx/fx.blood` 84 to 132.

**Older tests that change.**

- `item_spells_tests.blood:316` to 318 expects no spell after an hour. After the change the sorcerer and the others have spells back. The line after it, the full rest, stays. The test coder writes the new expected line by the rule above.
- `rest_tests.blood:594` (`interrupted rests`) has members without spells and stays. `equipment_tests.blood:873` shows only charges and stays.
- `death_tests.blood:84` calls `copy_actor` with one argument and stays.
- T788 puts the PuppetMarker into the list by hand with its stand-in and stays.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `projected images in {bg2,bg2ee}` | 7821 | the kinds 0 to 3 with spells of these names, a member and an enemy, with things without effects, a book and effects that only change a stat, an end or none: the copy with stats, things, book, list, script and name; two refreshes of the master, then the death of the image or of the master, and an interrupted cast | T813, T814 |
| `lost and made things in {bg2,bg2ee}` | 7822 | DropWeapon with a name, the kinds 0 to 2, a worn thing without effects, a cursed one; things for days; DrainItems with and without weapons, without `FixedMoraleOpcode`; what lies on the ground, charges | T815 |
| `raising, swapping and disintegrating in {bg2,bg2ee}` | 7823 | a party of 1 to 4 in two areas, living and dead, caster a person or a door; hit points from 1 on and the second parameter 0 and 1 (SwapHP is only in `bg2ee`); Disintegrate with IDS that fit and not, protected from it, 3 refreshes | T816 |
| `spells used up and given back in {bg2,how}` | 7824 | DrainSpells 0 to 5 of both books; RestoreSpells of the kinds 0 and 1 with a used spell of the given level; a spell trap of 0 to 3 that has taken a spell of the same level, the dead; MagicalRest with fatigue, its icon and things to charge | T817 |
| known: `a thing that lasts for days (D1076)` | none | 1 to 100 hours from the hours 0, 100 and 5000, and for good: whether it is there after each of some hours | T815 |
| known: `spells given back below the level and of all books (D1088, D1089)` | none | used spells of the levels 1 to 4 in both books, RestoreSpells of each kind with the levels 1 to 5, a rest of 1, 2 and 7 hours | T817 |
| known: `books of wizards and priests in IWD2 (D1090)` | none | one used spell in each book, the kinds 0, 1 and 2 | T817 |
| known: `the effects of an image (D1094)` | none | an aid, an effect with a delay of 10 seconds and one for the whole party: stats and times of the copy, and the party | T813 |
| known: `a weapon that falls after a delay (D1175)` | none | DropWeapon of the kinds 0 and 1 with a delay, somebody with four weapons: what lies on the ground | T815 |
| known: `a swap of hit points below 0 (D1178)` | none | the hit points -5, 0 and 5 on both sides | T816 |

An image that copies itself, D1087 and the missing owner end C++: `BLOOD_ONLY`, in T813, T815 and T816.

#### Slice 4: effects

C++ about 420 lines, Blood about 380.

**`fx/cures.blood`** (T818): `end_icon(mut world, fx, target)` (6960) and `end_spell_immunity` (RemoveImmunity, 7332), `enable_button` (RenableButton, 7587), `end_source` (RemoveEffectsByResource, 8206) are one call of a function of `EffectList` each. `cure_confusion(mut world, fx, target)` (6969), `release_caster(mut world, target)` (7393: ends the hold and the wait), `remove_effect(mut world, fx, target)` (8547: by resource, or only for 0x151 and not -1 those whose second parameter is the first one of this effect, or all).

**`fx/basics.blood`** (T819, T822)

- `curse(mut world, mut fx, target)` (7627): `effect_from_file`, the time, the roll and the caster of the outer effect, `hold_entry`, then `apply_effect(…, first)`. Its result is that of the inner effect.
- `repeat(mut world, mut fx, target)` (7421): only the first one in the list, see open point 105. The kinds 0 to 4 with `adjusted_time`. `apply_queue` for each time, with a new copy.
- `apply_list(mut world, fx, owner, target)` (8282): first `is_targeted`. With the target "self" at the place, in the area of the target.

**`fx/harm.blood`** (T820, T821): `slow_poison(mut world, fx, target)` (8355, D1086), `static_charge(mut world, mut fx, owner, target)` (8467).

**`fx/spells.blood`** (T822): `wish(mut world, mut fx, owner, target)` (7975). It writes the wisdom for the stat 0, and `wishcode` for no name, into the effect, where the vectors show the stat in an effect that has waited. **`fx/protections.blood`**: `protects_from_spell3(mut world, mut fx, owner, target)` (8225: `is_targeted`, then the opcode becomes `Protection:Spell2`, and its own spell gives a text and `Aborted`). **`fx/summons.blood`**: `summon_table(mut world, fx, owner, target: Option<ActorId>)` (8440: it also works for nobody, at the place of the effect).

**`gemrb.world`**: `World.random_enemy_seen(mut world, id) -> Option<ActorId>` in `modal.blood` (`Map.cpp:3471`, D1084).

**Defects.** D1081 (7994 to 8005), D1083 (8445), D1084 (`Map.cpp:3480`), D1086 (8385), D1092 (8521), D1175, D1176 for a wish without rows and a list for a place without an area.

- D1086, decided by the user: poison gets weaker and does not get longer. The changes, with the numbers of `RPD_*`:
  all kinds that hurt by the parameter 4, the frequency, multiply it by 8, where 0 counts as 1: one point each second (0 and unknown kinds), a percentage (1), points each second (2), one point every n rounds (3), "each turn" (5) and points every n seconds (7). So it hurts 8 times less often with the same amount, and its end stays. "Each round" (4) becomes "each turn" (5) as in C++. In the enhanced editions the amount of 4 is in the parameter 3, which goes into the parameter 1, where 5 reads it.
  A snake bite (6) and an envenomed blade (8) do not hurt by it and stay as they are (open point 122). A percentage keeps its sum, which it may still reach. C++ makes 3 stronger: one point every n rounds becomes n points each round.
  A wound (`BleedingWounds`, only in IWD2) never reads the parameter 4 (`IWDOpcodes.cpp:2383`). Its kind 2, one point every n seconds, has the seconds in the parameter 1, which is multiplied by 8. The kinds 0 and 1 stay, as in C++ (open point 134).
- D1081: from a random row down, and after the first one on from the last, each row once. If none fits, nothing is cast. C++ casts the row at which it stops, without a test. With one row C++ asks for the row -1.
- D1084: without a neighbour there is nobody. The draw stays one for the whole list, also if it meets a friend (open point 114).
- D1092: the kind of the saving throw goes into `save_flags` of the `Blow`, and not into the critical bonus. C++ sets this bonus to 0 outside of PST (`Actor.cpp:4337`), so there the value is only lost, and no blow is critical. There is no new roll: only the bits 0x1000000 (past mirror images) and 0x2000000 (without the difficulty) change something.
- D1083: without `smtables` and without a name nothing comes.

**Files for the coders.** Test: 6960 to 6985, 7332 to 7336, 7393 to 7400, 7413 to 7472, 7587 to 7593, 7625 to 7654, 7975 to 8008, 8206 to 8210, 8225 to 8296, 8355 to 8396, 8440 to 8525, 8547 to 8557; `Map.cpp` 3465 to 3500; `opcode_params.h` 14 to 27; `EffectQueue.cpp` 1230 to 1300 (`CheckIWDTargeting`); `opcode_harm_tests.blood` 245 to 320; `opcode_bodies_tests.blood` 700 to 800; `opcode_spells_tests.blood` 325 to 385.
Implementation: the same lines; `fx/basics.blood`; `fx/cures.blood`, its first 60 lines; `fx/harm.blood` 190 to 290; `fx/protections.blood`, `protects_from_spell2` only; `fx/targets.blood` 36 to 60; `fx/summons.blood` 45 to 75; `effects.blood` 380 to 435; `modal.blood` 100 to 112; `damage.blood` 20 to 60.

**Older tests that change.** `opcode_things_tests.blood:555`: `stay_in_list` for `ApplyEffectCurse`. `opcode_harm_tests.blood` has its stand-ins. `fights_tests.blood:172` names two cures that a death causes. It records them and stays.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes that end effects in {bg2,bg2ee,how}` | 7831 | the seven cures and removals on somebody with six effects that fit by opcode, parameter, resource, source and timing or not, also an effect that ends its own kind: list, state, icons, wait | T818 |
| `effects that repeat and curse in {bg2,bg2ee}` | 7832 | files with a change of a stat, a state and damage, IDS that fit and not, the kinds 0 to 5 with the parameters 1, 3 and 4, a second one that ends earlier or later, hasted and slow, 40 refreshes at ticks of each kind | T819 |
| `static charges in {how,iwd2,bg2ee}` | 7833 | charges 0 to 3, the delay of the file and the default one, a spell or none, one enemy as the only neighbour or nobody of the same side, the target dead, frozen or neutral; without a saving throw (D1092): list, texts, damage | T821 |
| `lists, wishes and summons of the last opcodes in {bg2,bg2ee,iwd2}` | 7834 | ApplyEffectsList for a target and for a place with IDS; Protection:Spell3 with a name that is the source or not, of a spell, a thing and one letter shorter; a wish whose table fits in each row; monsters with a table and by number | T822 |
| known: `slow poison in {how,bg2ee,iwd2} (D1086)` | none | the kinds 1 to 5 with the amounts 1, 2 and 5 and two frequencies, not slowed, once and twice: the parameters, the end, and the damage in 200 rounds; in IWD2 a wound of the kinds 0 to 2. BG2 has no SlowPoison | T820 |
| known: `the row of a wish (D1081)` | 7835 | tables of one and three rows of which one, two or none fits, wisdom 3 to 18: spell and draws | T822 |
| known: `the saving throw of a static charge (D1092)` | 7836 | the kinds of saving throw 0, 1 and 4 and the two bits, with and without mirror images, a friend and an enemy with a charge: draws, damage and texts | T821 |

D1083, D1084, D1175 and D1176 end C++ or never come back: Blood only, in T819, T821 and T822.

BG2 has no SlowPoison, StaticCharge, RemoveEffect, Protection:Spell3 and IWDEEMonsterSummoning; in the sections for BG2 another opcode takes their turn. The files are in `gemrb/tests/resources/effects/lists`: `EMARK1` to `EMARK3`, `ESTATICB`, the tables of wishes `EWISH*` and `smtables`. T822 also has the wish and the list for D1175.

#### Slice 5: area

C++ about 570 lines and 60 of `Map.cpp`, Blood about 480.

**`fx/area.blood`** (T823, T824, T826)

- `set_trap(mut world, fx, owner, target)` (7070): the limit with `traps_of(area, true)` and `Tables.trap_limit`, the enemies with `nearest_enemy_of` of slice 2 (both see), the roll, then the cast. The row of the limit is the name of the kit, or of the class for the kit 0x4000. Both functions are in `levels.blood:411` and 414, and public now.
- `add_note` and `remove_note(mut world, fx, owner, target: Option<ActorId>)` (7127, 7138). New: `Area.remove_note(mut area, at)`, the first half of `Area.add_note`.
- `farsee(mut world, mut fx, target)` (6928): the window event `.MapChoice` for a member, or `World.explore`.
- `tracks(mut world, mut fx, target)` (7909, D1085). New: `World.tell_tracks(mut world, id) -> bool` (`Map.cpp:3385`), and `tracker: Option<(ActorId, u32)>` in `world.control`, for the GUI.
- `remove_projectiles(mut world, fx, owner, target: Option<ActorId>)` (7475, D1070): each one in the area with this number and within its radius expires, and the effects of the target with this number end.
- `alter_animations(mut world, fx, owner)` (8577), in `pictures.blood` with `visual_spell_hit(mut world, fx, owner, target)` (8298).
- `time_stop(mut world, fx, target)` (6448), `weather(mut world, fx)` (8066, with the two lowest bits of parameter1), `shake(mut world, fx)` (7360, D1075), `start_cutscene(mut world, fx)` (7776).
- `change_variable(mut world, mut fx, target: Option<ActorId>)` for the global (7304) and the local one (7944, D1073, D1074). The name is `variable` if `is_variable` is set, or else the three resources one after the other. As in C++, where they go to the bytes 0, 8 and 16, the name ends behind the first one that has fewer than 8 letters. Then the effect keeps the name in `variable`, with `is_variable` 1, as in C++.
- `float_text(mut world, mut fx, target)` (8399), with `set_head_text`.

**`fx/movement.blood`** (T825): `wing_buffet(mut world, mut fx, target)` (6757), `jump_to_enemy(mut world, fx, target)` (7528, D1179). The list of the enemies there is `actors_who` (public now) with exactly `EA_ENEMY`, see open point 110.

**Defects.** D1070 (7486), D1073 (7320, 7954), D1074 (7317), D1075 (7365), D1085 (`Map.cpp:3398`), D1091 for the trap, D1175 for the trap, D1176 (7130, 7141, 7478 without an owner and a target, 8579 without an owner), D1179 (7540).

- D1085: in the second edition the tracker finds something if 1d100 plus the difficulty of the area is **not more** than the skill.
- D1075: the constant of the line is the timing 2 (while equipped), which shakes for a round. The timings 1 and 9 have no end either and shake for one round too.
- D1091: C++ asks twice whether the enemy sees the thief (`GSUtils.cpp:1968`, 1973), and never whether the thief sees the enemy. Here both must see each other, so a thief with a short sight sets his trap.
- D1179: without a living enemy nobody jumps, and no random number is drawn.
- A projectile whose own effect removes its number while it explodes: `Cleanup` (`Projectile.cpp:2090`) empties its effects at once, so only the first target gets any. The explosion goes on to its end with the state after that, so the sound of the area comes and not the first picture. With explosions left the projectile is gone after the step, and after the last one it burns down. One that flies through its targets is gone too. No difference from C++.
- D1073: a name has up to 24 letters and is not cut after the ninth. The name `RETURN_TO_LONELYWOOD` is for an empty resource (D1074).

**Files for the coders.** Test: 6448 to 6454, 6757 to 6833, 6928 to 6958, 7070 to 7146, 7304 to 7330, 7360 to 7391, 7475 to 7553, 7776 to 7824, 7909 to 7933, 7944 to 7963, 8066 to 8071, 8298 to 8331, 8399 to 8437, 8577 to 8611; `Map.cpp` 868 to 884, 2755 to 2774 and 3385 to 3415; `GameData.cpp` 512 to 531; `Orientation.h` 95 to 112; `WorldVectorsOpcodes.h` from `LaterWorld with the PlaceFiles` (2911) 120 lines; `opcode_places_tests.blood` 60 to 230.
Implementation: the same lines; `fx/movement.blood`, its first 80 lines; `fx/pictures.blood`, `spell_hit` only; `area_queries.blood` 475 to 485; `area_loader.blood` 420 to 436; `explosion.blood` 48 to 60; `fog.blood` 45 to 100; `rest.blood` 182 to 232; `timer.blood` 129 to 142; `overhead.blood` 50 to 75; `modal.blood` 376 to 400; `effects.blood` 426 to 433; `events.blood` 90 to 105; `levels.blood`, `kit_name` and `class_name` only.

**Older tests that change.** None are known. `traps of areas in` stays: it compares the projectiles and not the opcode.

**Vectors.**

| Section | Seed | Inputs and what a line has | Scenario |
|---|---|---|---|
| `opcodes that set traps in {bg2,bg2ee}` | 7841 | skills 0 to 120, a limit by kit and by class, 0 to 7 traps there, an enemy near, far, dead or neutral, his sight 30 or 2, a name with SPCL9, owner a person or a door: texts, cast, draws | T823 |
| `opcodes of the map in {bg2,iwd2}` | 7842 | IWD2 has only the tracks. Notes at 2 places, twice, one that cannot be changed; Farsee with its bits, member or not, explored places or not; tracks in IWD2 with the difficulties 0 to 100: notes, explored bits, events, texts | T823 |
| `opcodes of the area in {bg2,how,bg2ee}` | 7843 | BG2 has only RemoveProjectile, and HoW only hits and animations. RemoveProjectile with its kinds and one projectile; spell hits with and without a target and a place; animations by 7 and 8 letters, all kinds of change, with a range in the enhanced editions: projectiles, animations, list | T824 |
| `opcodes that push and jump in {bg2,bg2ee}` | 7844 | WingBuffet with the kinds 2 to 7, strengths -10 to 30, sizes of the circle, 6 refreshes; TeleportToTarget with 1 to 4 enemies near and far, dead ones: place, color, draws | T825 |
| `opcodes of the game in {bg2,how,bg2ee}` | 7845 | HoW has only the time stop, the global variable and the texts, and BG2 no texts. Time stop of 1 to 20 seconds; weather 0 to 3; shaking with the kinds 0 to 3 and an end; the locations of a cutscene with the kinds 0 to 2; variables with names of up to 8 letters, set and added; float texts of each kind, 6 refreshes | T826 |
| known: `two projectiles in the air (D1070)` | none | one alone, two of the same number, one of another before them, and some out of reach | T824 |
| known: `long names of variables (D1073, D1074)` | none | names of 9, 16 and 24 letters and none, set and added | T826 |
| known: `a shaking without an end (D1075)` | none | the timings 1, 2, 4 and 9 | T826 |
| known: `tracks in the second edition (D1085)` | 7846 | skills 0 to 100 against the difficulties 0 to 100, 200 times | T823 |
| known: `a trap in front of an enemy (D1091)` | none | the sight of the thief and of the enemy 30 and 2 | T823 |

The missing owner (D1176, T824), the trap that works again (D1175, T823) and the jump without an enemy (D1179, T825) are `BLOOD_ONLY`. The files are in `gemrb/tests/resources/effects/area`.

#### What waited for stage 4

All rows with "4" in "What waits for WS-12", all of `next-stage.md`, task 2.3.16, and what `git grep` finds in `blood/`, the change and `migration/blood` for "stage 4" and `shortcut:`.

| What | Done in | Or why not, and who |
|---|---|---|
| the four tests of task 2.3.16 (`f13`, `f14`, `f15`, `f06`) | slice 1, first (T804) | |
| concealment as a percentage, in the opcode and in `attack.blood:352` (D1077) | slice 1 (T806) | |
| `AvatarRemovalModifier` (8040) | slice 1 (T805), with `stay_in_list` in the old test of the summons | |
| `ApplyEffect` whose inner effect ends the outer one (open point 101) | slice 2 (T812) | |
| ProjectImage, `death.blood:240`, `shortcut:` | slice 3 (T813) | |
| PuppetMarker, `stats.blood:407`, `shortcut:` | slice 3 (T814) | |
| the stand-in `PuppetMarker` in the test of ForceVisible (`opcode_bodies_tests.blood:921`, 948) | | it stays: the lines of this section have the stand-in of C++. T814 uses the real marker |
| RestoreSpells, and the short rest (`rest.blood:455`, `ws-11-world.md`, "Open points") | slice 3 (T817) | the documents task takes the open point out of `ws-11-world.md` |
| DropWeapon, as D1158 and D1160 | slice 3 (T815) | |
| the sex of a puppet and its master (`casting.blood`, GetCGGender) | slice 3: the image in T813 casts once with a glow | |
| slow poison (D1086) | slice 4 (T820) | |
| the limit of traps (7081), `GetTrapLimit`, the caller of traps for `apply_spell_at` | slice 5 (T823) | the trap is cast with `cast_directly_at`. `apply_spell_at` gets its caller through ApplyEffectsList in slice 4. The line 7487 that `next-stage.md` names is RemoveProjectile and asks for no limit |
| the stand-ins `ApplyEffectCurse`, `Cure:CasterHold`, `Icon:Remove` | slice 4: real in new sections | the old sections keep theirs |
| the comments `WorldVectorsOpcodes.h:1703` and 2829 | corrected after the first review (comments only) | |
| the stand-ins for the eyes, `DeathWard`, `Bane` | | stage 5 |
| `combat_tests.blood:113` | | stage 5: only spells of the Icewind Dales give a bonus of the shield |
| `dispatch.blood:304`, `shortcut:` | slices 1 to 5 take their names out of the arm | stage 6, with the last handler |
| DisplayEyesOverlay, MakeUnselectable, Spell:ApplySpellOnMove | slice 1: `NotApplied`, as in C++ | C++ has no code for them |
| ticks with real effects, the files of BG1 and BG2 | | stage 7 |
| the upgrade of Blood to 0.0.30 | | after WS-12, decided by the user |
