# Survey FXOpcodes.cpp, 6448 to the end (planned stage 4)

Read only: nothing was built or run. `FX` = `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`. "missing" = a grep over `blood/world` and `blood/formats`
(without tests) found no such function. A function that is `priv` in Blood is marked, as it has to be opened.

## 1. Boundary, shared parts, table

- `fx_timestop` starts at 6448 (comment 6447) and is 0xe7. **The boundary fits.** The handler before it, 0xe6, ends at 6445.
- The part has 2239 lines and 103 handlers. The last is `fx_unknown` (8676). It has no static helper functions of its own.
- Order in the file: 0xe7 to 0x13e (6448-8073), then 458 and 459 (8078-8116), SetStat to 0x16b (8137-8666).

**Shared with the lines before**

| What | Lines | Used here | Also before 6448 |
|---|---|---|---|
| `STONE_GRADIENT`, `fullstone`, `SetGradient` | 860-874 | 8035 | yes |
| `PlayRemoveEffect` | 934-939 | 8026 | yes, 9 lines |
| `Resurrect` | 942-954 | 7885 | yes |
| `fx_damage_bonus_modifier2` | 3024-3053 | 8158, a direct call | yes, a handler of an earlier stage |
| `fx_death` | 1418 | 6914, through the opcode number | yes |
| `EffectRef`s | 783-851 | 16 of them | 5 of these also before: Death, State:Poisoned, Icon:Display, LevelDrainModifier, PuppetMarker |

Not used here: `HandleBonus`, `HandleMainStatBonus`, `HandlePercentageDamage`, `MaybeTransformTo`, `default_spell_hit`.
So stage 4 needs only the first four rows from earlier stages. Nothing forces the boundary to move.

**Static state in this part**
- `smTables` (8442): the table is kept for the life of the program.
- `fx_damage_bonus_modifier2_ref` (8139): only a cache of a number.
- `coords` (6760) and `damage_mod_map` (8140): constants.
- Outside: `Interface::lists` caches `GetListFrom2DA` (`Interface.cpp:4156`).

**Table and registration (not at the end)**
- `effectnames[]` is at 403-781: name, function, flags, -1. A row with NULL ends it.
- `RegisterCoreOpcodes` is at 853-857. It registers the table and sets `IE_VVC_BAM` on `default_spell_hit`.
- The end (8682-8686) has only `GEMRB_PLUGIN(0x1AAA040A, ...)`, `PLUGIN_INITIALIZER(RegisterCoreOpcodes)`, `END_PLUGIN()`.
- `EffectQueue_RegisterOpcodes` (`EffectQueue.cpp:34`) joins the tables of the plugins and sorts them by name. `Globals::Init` (65) reads
  `effects.ids` of the game (number to name) and looks up each name. **The number belongs to the game, the name to the handler.** A `match` by number alone is wrong.
- All names in the 8 `effects.ids` that I compared (bg1, bg2, bgee, bg2ee, iwd, how, iwd2, pst) are registered in one of the three plugins, compared without case.
- Flags (`EffectQueue.h:146-153`) that matter here:
  - `NO_ACTOR`: *Crash*, AlterAnimation, ChangeWeather, CutScene2, IWDEEMonsterSummoning, IWDVisualSpellHit, MassRaiseDead, ModifyGlobalVariable, RemoveMapNote, RemoveProjectile, ScreenShake, SetMapNote, Unknown
  - `TAMING`: CastSpellOnCondition, CreateContingency, Sequencer:Create, Sequencer:Store
  - `PRESET_TARGET`: Sequencer:Activate
  - `NO_LEVEL_CHECK`: StaticCharge, Usability:ItemUsability
  - `SPECIAL_UNDO`: ToHitBonusModifier (see defect P9)

**Other numbers in other games** (BG1, BG2 and EE have the number in the comment)

| Handler | Other games |
|---|---|
| CastSpellOnCondition | iwd2 0xC0 |
| Cure:Confusion | iwd, how, iwd2 0x10b |
| ChangeBardSong | iwd, how 0xe1; iwd2 0x76 |
| ModifyGlobalVariable | iwd, how, iwd2 0x128; pst 0xc6 |
| ScreenShake | pst 0xc1 |
| HideInShadows | iwd, how, iwd2 0x129 |
| Protection:Backstab | iwd, how, iwd2 0x11f |
| Reveal:Tracks | iwd, how, iwd2 0x11e |
| MagicalRest / AvatarRemoval | iwd, how, iwd2 0x124 / 0x104 |
| CriticalHit / NPCBump | iwd2 0x132 / 0x142; NPCBump iwd, how, pst 0x147 |
| OffscreenAI | iwd2 439 |
| UncannyDodge | only iwd2, 0x24 (the comment says 459) |
| SetConcealment | only iwd2, 458 |
| ApplyEffectsList | iwd2 402, all others 0x146 |

**What BG1 and BG2 data can reach.** Not in `effects.ids` of bg1 and bg2, so only EE or Icewind Dale: TurnLevel, Protection:Spell3, SaveBonus, IWDVisualSpellHit, State:Set,
SlowPoison, FloatText, IWDEEMonsterSummoning, StaticCharge, SevenEyes, RemoveEffect, AlterAnimation, ChangeBackstab, SwapHP, ModalStateCheck, SetConcealment, UncannyDodge.
bg1 also lacks ChangeWeather (0x140), SetStat (0x13e) and ItemUsability (0x13f).

## 2. Handler groups

| Group | Opcodes (BG2) | Lines | Needs, and what Blood has |
|---|---|---|---|
| Only stats | 0xe9 0xf5 0xf6 0xf7 0xfa 0x106 0x107 0x10c 0x10f 0x113-0x116 0x118-0x11a 0x11c-0x123 0x126 0x127 0x129 0x12c 0x12e 0x12f 0x131 0x132 0x134 0x136 0x13b 0x143 0x145 458 459 | 6716, 7011-7047, 7263-7281, 7348, 7403, 7556-7624, 7657-7724, 7750-7772, 7841, 7860-7874, 7891-7906, 7936, 7966, 8040, 8078-8116, 8216, 8271 | `World.change_stat`, `adjust_stat` (`stat_changes.blood:89`, `128`), `Actor.safe_stat` (318) |
| Stat and more | 0x124, 0x12b, 0x125, 0x13a, 0x12d | 7729, 7827, 7742, 8022, 7849 | setter of spell states: missing (only `Actor.has_spell_state`); `World.set_overlay` (`overlays.blood:30`); portrait icon: `Actor.show_icon` (`stats.blood:490`, priv); `Activate`: not looked up; sound: `WorldEvent.Sound`; locked palette for stone skin: only `locked_colors` for petrified and frozen; `IsCriticalEffectEligible`: missing |
| Remove effects | 0xf0 0xf2 0x10a 0x10e 0x117 0x141 0x151 | 6960-6984, 7332, 7393, 7587, 8206, 8547 | `EffectList.remove_opcode`, `remove_parameter1`, `remove_parameter2`, `remove_resource`, `remove_source_with_timing`. By parameter 2 **and** resource (0x117): missing. `ScriptCore.wait` exists |
| Protection | 0x10b, 0x144 | 7341, 8225 | `CheckIWDTargeting` (`EffectQueue.cpp:2382`): missing, its table is there (`Tables.spell_protections`). Names of items and spells, message with a token: `Message.tokens` |
| Time, weather | 0xe7, 0x140 | 6448, 8066 | `World.stop_time`, `World.start_weather` (`rest.blood:184`, `208`) |
| Contingency, sequencer | 0xe8 0xea 0x100 0x101 0x102 | 6457-6754, 7162-7228 | see below |
| Movement | 0xeb, 0x112 | 6757, 7528 | `World.set_position`; the animation flag `AV_BUFFET_IMMUNITY`: not looked up; `GetAllObjects` with an `Object`: missing (WS-13); color mod with a fade: not found as a setter; 1 draw in 0x112 |
| Copies | 0xec, 0xed | 6836-6905 | `World.copy_actor` (`death.blood:239`) copies no things, books or effects; `copy_inventory` and `copy_spellbook` exist; class script: field; `CreateUnsummonEffect`, `ApplyEffectCopy`: missing; `destroy_actor` exists; puppets that vanish: `stats.blood:350` |
| Death, life | 0xee, 0x130, 0x157 | 6908, 7877, 8626 | `World.matches_ids` (`combat.blood`), `World.resurrect`, `World.move_between_areas` (not pub), `World.change_base` |
| Map | 0xef, 0xfd, 0xfe, 0x133 | 6928, 7127-7146, 7909 | `World.explore`, `Area.is_explored`, `Area.add_note`; removing a note: missing; `DisplayTrackString`: missing (the data `Area.tracking` is there); window of the map (`EF_SHOWMAP`): no `WorldWindow`; tracker of the view: missing |
| Items | 0xf3, 0xff, 0x108 | 6987, 7149, 7284 | `World.deplete_items`, `new_item`, `add_item`, `drop_items`, `drop_slot` |
| Spells | 0xf4, 0x103, 0x105, 0x13c | 6998, 7231, 7256, 8048 | `Spellbook.use_up_highest`, `find_used`, `recharge_at`; `Actor::Rest(8)`: `World.refresh_actor` in `rest.blood` |
| Song | 0xfb | 7051 | `Actor.bard_song`, `World.spell_list`; a count of effects: missing (`CountEffects`) |
| Trap | 0xfc | 7070 | `World.traps_of`, `Tables.trap_limit`, `World.lucky_roll` (1 or 2 draws), `World.cast_directly_at`, `World.speak`; `GetNearestEnemyOf`: missing |
| Variables | 0x109, 0x135 | 7304, 7944 | `core.locals` of the game and of the actor; `IncrementOrCreate`: not found |
| Screen | 0x10d | 7360 | `World.shake_screen` (`timer.blood:132`). Its draws come later, in the timer |
| Effects from files | 0x110, 0x11b | 7421, 7627 | `gemrb.formats.read_effect`; `Interface::GetEffect` with power and place: missing; `GetAdjustedTime`: `World.adjusted_time` (`modal.blood:104`, priv); application of one effect: the core of this workstream |
| Projectiles | 0x111, 0x147, 0x153 | 7475, 8298, 8577 | `World.make_projectile`, `World.launch`, `EffectList.remove_projectile`; list of numbers from a 2DA (`clearair`): missing, trivial over `Tables.load`; area animations: `LiveAnimation`, a new start with another cycle was not found |
| Scripts | 0x12a | 7776 | running a named script on the game: missing. `Scripts.run` takes a slot. `game.places` and `plane_places` exist; `SetCutSceneMode`: missing, only `is_in_cutscene` |
| Wish | 0x137 | 7975 | table `wishcode`, 1 draw, `Effects.apply_spell` |
| SetStat, usability | 0x13e, 0x13f | 8137, 8168 | names of the actor and `matches_ids` |
| Spells on a target | 0x146, 0x14d | 8282, 8467 | `CheckIWDTargeting`, `apply_spell`, `apply_spell_at`; `GetRandomEnemySeen`: missing (1 draw); `World` damage with a die |
| State | 0x148, 0x149, 0x14f, 0x154, 0x16b | 8333, 8355, 8528, 8614, 8652 | setter of spell states: missing; `World.learn_spell`, `change_base_bits`, `Actor.backstab_spell` |
| Texts | 0x14a | 8399 | up to 2 draws (Roll 1d500+500, then the line), list from a 2DA, `World.set_head_text`, `World.speak` |
| Summoning | 0x14b | 8440 | `GetResRefFrom2DA` (1 draw) and `Interface::SummonCreature` (`Interface.cpp:1704`): missing, the service `Creatures.create` is there |
| Nothing | 0x104, 0x138, Unknown | 7249, 8676 | a line in the log |

`SrcMgr` has no user in this part (its user is 4530, before the boundary).

**0xe8 CastSpellOnCondition** is the largest one (6457-6713, 256 lines) and deserves a slice of its own together with 0xea and 0x100 to 0x102. It needs:
- there: `World.matching_trigger`, `is_within_range`, `casting_distance`, `cast_directly`, `Spellbook.cast` (HaveSpell with HS_DEPLETE)
- missing: `GetNearestOf`, `GetNearestEnemyOf` (`GSUtils.cpp:1950`, `1994`); the conversion to pixels of `GetSpellDistance` (2036) was not compared
- `EvaluateString("Died([ANYONE])")`: service `Scripts.check`
- `TEF_PROCESSED_EFFECTS` is set on the triggers after each run of the effects

**GUI scripts:** 0xea and 0x101 set `P0`, `P1`, `P2` in the dictionary and `EF_SEQUENCER`. Neither has an event in `events.blood`.

**Places that wait in Blood:** `death.blood:238` (copies), `modal.blood:69`, `stats.blood:350` (puppets), `actor_loader.blood:142`, `fights_tests.blood:42`.

## 3. What depends on the game, the first application or the timing

| Lines | Condition |
|---|---|
| 6990 | `FIXED_MORALE_OPCODE`: DrainItems does nothing |
| 7056 | `RULES_3ED`: book of songs 9, otherwise 5 (see U1) |
| 7316 | empty resource: the variable of IWD |
| 7923 | `IWD2_SCRIPTNAME`: Reveal:Tracks shows only the text |
| 8337 | `RULES_3ED` or `IsVariable`: spell state, otherwise a bit of the extended state |
| 8506, 8551, 8589 | the opcode number itself: 0x14d, 0x151, 0x153 are the EE variants |
| `Map.cpp:3392` | `RULES_3ED`: other check for tracking |
| `EffectQueue.cpp:2458` | `ENHANCED_EFFECTS`: other saving throw for evasion |

There is no `IsPST` in this part.

- **FirstApply:** 6477 and 7167 (use up the stored spells), 6791 (wing buffet starts its clock), 7649 (handed on to the inner effect), 8535 (learn the spell).
- **Timing mode:**
  - 6451 needs an absolute `Duration`; 7156 and 7366 subtract the time of the game from it.
  - 6915 makes a permanent death effect, which acts in the next run.
  - 7226 ends the stored sequencer; 7277 changes 1 into 9; 7365 see P6.
  - 7645 copies timing and duration.
  - 8491 sets 4 with an absolute duration, so the effect sleeps and comes back.
- **State in the effect itself, so it is saved:**
  - 0xe8: parameters 4 and 5 (last target and time); 0xeb: parameter 4 (time)
  - 0xef: parameters 1 and 2; 0x103: parameter 3 (levels taken); 0x133: parameter 2
  - 0x13f: parameter 3 (see P13); 0x14a: parameter 1 (counter); 0x14d: parameter 1
- **PrevStats:** 459 reads `GetSafeStat`, so the value of the last run. 0x137 too, which is harmless.

## 4. Defects of C++

`blood/AGENTS.md` has none of these; I searched it by topic, not line by line. Related: D902 and D907 (end of bonus slots), D956 (the same mix-up of songs as U1).

### Plain

| Nr | Line | What it does | What it should do, and why |
|---|---|---|---|
| P1 | 7486 | RemoveProjectile looks at the first projectile of the area again and again, as `piter` never moves | look at each one: the loop runs over the count of all. Reached by BG2 (`clearair`) |
| P2 | 6662 | the conditions 16, 17 and 18 of 0xe8 (own death, any death, turned) never hold: they set `condition`, and `condition = (entry != nullptr)` overwrites it with false | hold when their trigger is there, as the cases at 6610-6624 say |
| P3 | 6573, 6578 | "within 4" and "within 10" measure the distance to `actor`, the target of the spell. With target "myself" it is always 0 | measure to `nearest`: the comment says `[ANYONE]`, case 14 at 6604 does it, and so did these two until commit f069b61fa |
| P4 | 7320, 7954 | variable names are cut after 9 bytes, as the key is built from `Resource` (9 bytes) and not from `VariableName` | the whole name: 7308 joins the four parts for this, and `fx_local_variable` (5549) uses `VariableName` |
| P5 | 7317 | the variable of IWD becomes `RETURN_TO`, by the same cause | `RETURN_TO_LONELYWOOD` |
| P6 | 7365 | ScreenShake compares the timing with `FX_PERMANENT` (2, a return value). A permanent effect takes `Duration - GameTime`, below 0, so nothing shakes | compare with `FX_DURATION_INSTANT_PERMANENT` (1), and then shake for one round |
| P7 | 7156 | the end of an item for days is the rest in ticks, cut to 16 bits (one day is 108000 ticks). `CheckExpiry` (`Inventory.cpp:2229`) reads an hour + 255 | the hour of the end + 255. The comment says "needs recalculating into days", and `ResolveExpiry` (`Inventory.h:177`) shows the format |
| P8 | 8081 | concealment is `Parameter1 & 0x64`, a mask of bits: 20 gives 4, 50 gives 32 | the percentage itself, at most 100, as it is compared with a d100. The reader has the same mask (`Actor.cpp:7540`), **and Blood copied it: `attack.blood:326`** |
| P9 | 7583 | 0x116 returns `FX_PERMANENT` but changes only the modified stat, so a permanent one is gone after one run | stay (`FX_APPLIED`, like 0x120 and 0x131), or change the base (its flag `SPECIAL_UNDO` hints at that). `EffectQueue.h:32` says that `FX_PERMANENT` is for a changed base |
| P10 | 8103, 8111 | uncanny dodge: `high = stat >> 8` is not shifted back, so 0x100 with a bonus of 1 gives 1 and the special bits are lost | `(stat & ~0xff)` with the value: the comment at 8095 calls them bits to keep |
| P11 | 8102 | uncanny dodge reads the value of the last run, so at 8113 a bit or bonus stays after its effect has ended | read `Modified`, as the other opcodes do |
| P12 | 7994-8005 | GenerateWish: after the start of the table it tests only the last row. If that does not fit, it takes the row before it untested, and with one row that does not fit it asks for row -1 | go once around all rows, and do nothing if none fits. Not reached with the shipped tables, whose last row (0 to 25) fits everybody; it needs another table |
| P13 | 8197, 8199 | ItemUsability sets its marker and never takes it back, so a later change of the creature does not count, and the marker is saved | set it to 0 or 1 in each run |
| P14 | 8445 | without `smtables.2da` a null pointer is used. The file is not in this repository | do nothing |
| P15 | `Map.cpp:3480` | `GetRandomEnemySeen` draws from an empty list if nobody is near: an index out of bounds (0x14d) | nobody |
| P16 | `Map.cpp:3398` | tracking in the second edition succeeds if d100 + difficulty is **above** the skill, so more skill is worse | the other way round: the comment at 3388 gives +5% for each point of wisdom. How the difficulty counts is not certain |
| P17 | 8385-8390 | SlowPoison makes poison stronger: for type 2 the damage for each second is multiplied by 7 and the time by 8 | less damage in the same time. That it is wrong is certain, the right numbers are not: `fx_set_poisoned_state` (1982) reads parameter 1 as damage for each second, and the comment at 8378 seems to mean an interval. **Ask the user** |
| P18 | 7153 | 0xff on a familiar without a member in slot 1 uses a null pointer (the same as 4003) | nothing, or the familiar keeps it |

### Unsure

| Nr | Line | Question |
|---|---|---|
| U1 | 7055 | outside of IWD2 the count of songs uses 5 (`IE_SPL_SONG`, a kind of spell) as a book. There is no such book, so old songs are never removed. The result is the same, as the last effect wins; only the list grows |
| U2 | 7426 | a repeating effect is refused if **any** other one ends earlier, also with another file. The comment says "a similar one". Two different ones cannot run together |
| U3 | 6666 | the comment says half a round, the code has half a second (7 ticks) |
| U4 | 7599 | `STAT_MOD_VAR(IE_FORCESURGE, MOD_ABSOLUTE)` passes 1 as the value and parameter 2 as the kind. It looks swapped, but gives 1 for the kinds 0 and 1 |
| U5 | 7644 | the comment says "a new chance to roll percents", the code copies the old roll |
| U6 | 8070 | weather 3 is fog in the comment, but 3 is the bits of rain and snow, so it snows |
| U7 | 7538 | the target must have exactly `EA_ENEMY`. So an enemy with this effect jumps to its own side |
| U8 | 8589 | 0x153 without a range changes nothing. Perhaps 0 means no limit |
| U9 | 8486 | the EE delay is `IsVariable * 10` ticks in 16 bits. The unit is not explained, and it wraps above 6553 |
| U10 | 8501 | the text says that the charge dissipates, but the effect stays |
| U11 | `Map.cpp:3480` | one random neighbour is drawn and then checked for being an enemy, so among friends the charge usually hits nobody |
| U12 | 8533 | the bit of the eye goes into the base and stays when the effect ends without being used up. The IWD opcodes (`IWDOpcodes.cpp:1253`) do the same |
| U13 | 8361 | the loop also changes poison that has ended or is permanent, whose duration then wraps |
| U14 | 7220 | the sequencer does not restore `SpellResRef`, unlike 6704 and 7122. It also takes the first stored one, whichever was meant |
| U15 | 7852 | `weaponInfo` has null pointers until the weapon is set. A 0x12d with a condition would crash then; whether that order can happen was not checked |
| U16 | 7885 | MassRaiseDead also moves living members from other areas, as `Resurrect` (951) moves before it asks for death |
| U17 | 7518, 8094, 8291, 8594 | null pointers: `Owner` or area missing. Not traced to a caller |
| U18 | 6451 | a permanent time stop, whose duration is below the time of the game, would wrap and last very long |

## 5. The three obligations

`design.md` is `openspec/changes/archive/2026-12-31-ws-11-world/design.md`. **It has only two of the three**, in 1633-1634:

> 1633: For WS-12, two defects of the opcodes that must not be copied. `fx_bonus_priest_spells` with 0x200 adds parameter 1, although its comment says that it doubles.
> 1634: `fx_bonus_wizard_spells` with 0x200 has no `return`, so it doubles the level and also adds parameter 1 to the tenth level, as 0x200 is bit 9 of the mask. The end of the effect here expects that one level is doubled and nothing else.

The other side, the end of these effects, is in the paragraph on `World.remove_equipping_effects` before it.
RestoreSpells is **not** in `design.md`. It is in `migration/blood/ws-11-world.md:56-64`, so the reference in `ws-12-effects.md:65-67` is wrong for it.

**Bonus slots.** Both are before the boundary, so they belong to an earlier stage.

| | Wizard, 0x2A, 2291-2319 | Priest, 0x3E, 2755-2783 |
|---|---|---|
| Defect | 2305-2310: no `return` | 2772: passes `Parameter1` where 0 doubles; no check of the level (2771) |
| Correct for 0x200 | double the level parameter 1 (index parameter 1 - 1) and nothing else; nothing outside of the levels | the same |

`Spellbook.add_slots(rules, kind, level, 0)` doubles, as in C++, and a level without slots of its own gets none. The other two cases are right: parameter 2 = 0 doubles
all levels below parameter 1, and a mask adds parameter 1.

**RestoreSpells.** `fx_restore_spell_level` (7256-7261) only calls `Actor::RestoreSpellLevel` (`Actor.cpp:9333-9356`), where the defects are:
1. 9346: any other type sets the mask `~0`. In `FindUnchargedSpell` (`Spellbook.cpp:814`) a set bit leaves a book **out**, so nothing is found. The mask for all is 0.
2. 9349: the loop goes down with `i` but asks for `maxlevel` each time. So a lower level is never tried.
3. Not noted so far: the masks `~2` and `~1` mean the books 1 and 0. In IWD2 these are cleric and bard (`Spellbook.h:58`), not mage and cleric. It matters only if a game reaches it: 0x105 and 0x103 are not in `effects.ids` of iwd2.

Correct result: from level parameter 1 down to 1, take the first level that has a used spell in the allowed books (type 0 wizard, type 1 priest, any other type all books), give back
this one spell, and return its level. In Blood: `find_used(without, .Some(i - 1))`, as its level counts from 0, then `recharge_at`.

The same function serves two more callers:
- SpellTrap (7235), with the levels it has taken and type 0. Today it gives nothing back unless a used spell has exactly this level. The corrected function gives one spell at most;
  whether several should come back is open.
- The short rest (`Actor.cpp:9378`, type -1), in Blood `World.refresh_actor`. `ws-11-world.md:62` asks for a decision on the order of books and levels first. One function for all three is the natural place.

## Not checked

- Statements about the original games (IESDP) are not in the repository, so U2, U7, U8, U9 and the numbers of P17 are open.
- Nothing was run, so no defect has a line of output yet.
- "missing" rests on names in a grep. A function under an unexpected name can have been overlooked.
