# Survey of FXOpcodes.cpp, lines 1 to 6447, for the planner of WS-12

Read-only: nothing was built or run. Every defect is found by reading. Lines without a file name are in
`gemrb/plugins/FXOpcodes/FXOpcodes.cpp`. "Missing" means that no function with a fitting name was found in `blood/world`.

## 1. Boundaries and shared parts

### Boundaries
- **980** is right: `fx_ac_vs_damage_type_modifier` (0x00) starts there.
- **3762 / 3763**: 3743-3760 is `fx_remove_item` (0x70). 3762 is only the comment `// 0x71`, and `fx_equip_item` (0x71) is 3763-3777. So 0x71 belongs wholly to stage 3. Stage 2 is 0x00 to 0x70, and the cut is better between 3761 and 3762.
- **6447** is only the comment `//0xe7 Timestop`; `fx_timestop` is 6448-6454. Stage 3 ends with 0xe6 (`fx_dispel_secondary_type_one`, 6441-6445). 0xe7 belongs to the other agent's part.
- Stage 2 has 115 handlers, stage 3 also 115 (functions, not opcodes).

### Handlers out of number order
| Opcode | Function, line | Stage by line |
|---|---|---|
| 0x6d | `fx_hold_creature_no_icon` 5325 (note at 3679) | 3 |
| 0x74 | `fx_cure_invisible_state` 2450 | 2 |
| 0x2f | also `fx_cure_invisible_state` 2450 | 2 |
| 0x7e, 0xb0 | `fx_movement_modifier` 4088 | 3 |
| 0xaf, 0xb9 | `fx_hold_creature` 5352 | 3 |
| 0xf1 | `fx_set_charmed_state` 1141 | 2 |
| 0x118 | `fx_turn_undead` 3683 | 2 |
| 0xfb | `fx_hold_creature_no_icon` 5325 | 3 |
| 0x64, 0xb2-0xb5, 0xdb | `fx_generic_effect` 3558 | 2 |

The numbers come from the comments and from `effects.ids`; they differ per game (`0x49` is DamageBonusModifier in BG1 and PST, DamageBonusModifier2 in the Icewind Dales).

### Helpers
| Helper | Users | Stage that needs it first |
|---|---|---|
| `HandleBonus` 876 | 1775-1779, 2143-2179; 4227-4231, 6222-6226 | 2, also 3 |
| `HandleMainStatBonus` 895 | 1283, 1348, 1536, 1723, 2359, 2480 | 2 |
| `Resurrect` 942 | 1614, 2133; 7885 | 2, also the other part |
| `HandlePercentageDamage` 958 | 1954, 3169, 3497 | 2 |
| `GetSpecialHealAmount` 1592, `power_word_stun_iwd2` 2376 | 1635; 2421 | 2 |
| `MaybeTransformTo` 3700 | 3739; 4009, 4670 | 2, also 3 |
| `fullstone` 862, `SetGradient` 864 | 6296, 6304; 8035 | 3, also the other part |
| `PlayRemoveEffect` 934 | 5836, 5850, 5927, 5953, 6280, 6351, 6395, 6409, 6423; 8026 | 3, also the other part |
| `PolymorphStats` 4357, `CopyPolymorphStats` 4382 | 4434, 4451 | 3 |
| `GetFamiliar` 5609 | 5719, 5784 | 3 |

Handlers that call handlers: 3220 calls slow 2247; 3917 calls 5085; stage 3 calls stage 2 at 6022 (stun 2397) and 6272 (sleep 2205). `fx_damage_bonus_modifier2` 3024 is also called near 8158.
**No boundary has to move for a helper**, as stage 2 comes first. `SetGradient`, `fullstone` and `PlayRemoveEffect` stand before 980 but are only needed from stage 3 on, so they can wait.

### Static and shared state
| State | Lines | Remark |
|---|---|---|
| `EffectRef` caches | 783-851, 4657 | process-wide; `World.rules.opcode(name)` replaces them |
| `default_spell_hit` | 43, 856 | set, never used |
| `reverse` | 3089 | feature cached at the first blindness; stale if the game type changed |
| `PolymorphStats` | 4371-4376 | `polystat.2da`, cached for the process |
| `castingGlows`, `castingHits` of `gamedata` | 4563-4567 | **written** by the handler, see defect 13 |
| constant tables | 2608-2610, 2880, 3793, 4148, 4710-4711, 4999, 5412, 6232 | constants |
| `target->polymorphCache` | 4421-4437 | per actor |
| `target->overColor` | 4540 | per actor |
| `game->familiarBlock`, `FamiliarOwner` | 5685, 5794-5801, 6042 | per game |
| dictionary `ActionLevel`, `Type` | 6101-6119 | read by the GUI scripts |

## 2. What the groups need

The world has the service `Effects` (`services.blood:10`), which WS-12 fills, and `Creatures.create`, `Scripts`, `GuiRules`. `World.cause` (`combat.blood:74`) creates and applies an effect by name.

### Stage 2
| Group | Lines | Needs | In `blood/world` |
|---|---|---|---|
| armor class, attacks, to hit | 980, 1039, 2551 | shield and weapon slot; boni of `ArmorClass` and `ToHitStats` | fields in `stats.blood`; `HandleFxBonus`/`SetBonusInternal` **missing** |
| main stats | 1264, 1344, 1526, 1719, 2340, 2476 | dice, `GetSpellAbilityDie` | `World.draw`; table **missing** |
| saves, resistances, skills, lore, luck, morale | 1804-1864, 2066-2125, 2139-2181, 2686-2752, 3325-3464, 3540 | stats only | `World.adjust_stat`, `adjust_base` |
| damage, poison, disease, regeneration | 1372, 1921, 3151, 3478 | Damage, Game time, max. constitution effect | `World.damage` |
| hit points, resurrection | 1609, 1645, 2128 | move between areas, Resurrect | `World.move_between_areas` (`party.blood:585`), `World.resurrect` |
| death, kill type | 1418, 2583 | Damage, Die, sounds GORE and GORE2, GUI script `DeathWindowPlot` | `World.die`, `World.matches_ids`, event `.Window(.Death)` |
| berserk, charm, panic | 1078, 1141, 1868 | best weapon, displayed strings, war cry, actions RunAwayFrom and RandomWalk, party selection | `World.equip_best_weapon`, `speak`, `select_actor`, `Scripts.compile` |
| haste, slow, silence, sleep, stun, blind, feeblemind, deaf | 1548, 2184, 2205, 2247, 2397, 3056, 3126, 3278 | icons, spell states, feats, stance effect | `Actor.has_feat`, `has_spell_state`; adding icons and setting spell states **missing** |
| cures | 1066, 1131, 1360, 1515, 2437-2467, 2799, 2938, 3117, 3141, 3263, 3299 | removal from the list | `EffectList.remove_opcode`, `remove_parameter2` |
| cure petrification | 2322 | JoinParty, SetScript | `World.join_party`; SetScript **missing** |
| invisible | 1736 | effect in the EE | `World.cause` |
| colors, blur, transparency | 1295-1341, 2491-2522, 2808, 2837 | color changes per part | `CharacterAnimation.change_color`, `pulse`; `HackColorEffects` **missing** |
| sparkle | 2274 | Map | `World.sparkle` |
| bonus spells | 2291, 2755 | spell book | `Spellbook.add_slots` |
| remove curse, create and remove item | 2029, 3713, 3743 | item file, inventory, drop, quick slots, sounds, strings | `World.unequip_item`, `take_item`, `add_item`, `drop_slot`, `destroy_items`, `new_item`; `MaybeTransformTo` **missing** |
| dispel | 2645 | caster level, random draw per effect | `World.any_caster_level`; `RemoveLevelEffects`, `DispelEffects`, `RollDispelChance` **missing** |
| summon, unsummon | 2876, 2900 | creature file, 2DA, VVC, DestroySelf | `Creatures.create`, `World.spawn_creature`, `destroy_actor`; `SummonCreature`, `CreateUnsummonEffect` **missing** |
| animation id, sex, ids, name, portrait, AI script | 2525, 2947, 2970, 3306, 3586, 3649 | avatar, script slot | `World.set_animation`; SetScript **missing** |
| xp, gold, reputation | 3594, 3603, 3657 | Game | `World.add_gold`, `set_reputation`, `share_experience` |
| turn undead | 3683 | Actor::Turn, spell "panic" | `World.turn_undead` |
| markers | 3317, 3558, 3565, 3572 | nothing | - |

### Stage 3
| Group | Lines | Needs | In `blood/world` |
|---|---|---|---|
| equip | 3763 | inventory | `World.equip_item` |
| detect alignment, reveal | 3789, 3853, 3877 | strings, color, Map | `Area.fill_explored`, `World.explore` |
| mirror images | 3885, 5085 | dice, overlay | `World.set_overlay` |
| weapon immunity, protections, bounces | 3922, 5806-5958, 6346-6429 | overlay, sound EFF_E02, removal animation | `EffectList.is_immune_to_weapon`, `check_immunity` |
| inventory items | 3992, 4015, 4665 | item file | as in stage 2 |
| dimension door, teleport | 4026, 6328 | position, random draw | `World.jump_actors` moves out of doors; for one actor **not matched** |
| knock | 4061 | door or container by position | `World.door_at`, `container_at`, `unlock_door`, `unlock_container` |
| movement, casting and attack speed | 4088, 5555-5606 | stats | `World.adjust_stat` |
| monster summoning | 4130 | MONSUMxx and ANISUMxx 2DA | `SummonCreature`, `GetResRefFrom2DA` **missing** |
| confusion, aid, bless, chant, holy, luck | 4188-4325, 4495 | dice, icons, colors | as in stage 2 |
| petrification, imprisonment, maze | 4328, 6026, 6057, 6066 | LeaveParty, died trigger, RemoveActor, `intmod.2da`, cutscene, GUI script | `World.leave_party`, `remove_actor`, `ability_field`; the area part of maze **not matched** |
| polymorph | 4400 | creature file, `polystat.2da`, magic slot | `Creatures.create`; the rest **missing** |
| force visible, stance | 4461, 4508 | puppet | puppets are a `shortcut:` in `stats.blood:350` |
| display string | 4522 | **SrcMgr** 4530, `GetListFrom2DA` 4546, sound | `World.set_head_text`; SrcMgr and list **missing** |
| casting glow, spell hit, visual effect | 4561, 4610, 6129 | glow tables, `shtable`, VVC on actor and map | `World.casting_glow`, `load_scripted_animation`, `Actor.add_scripted_animation`, `World.add_animation`; `shtable` **not matched** |
| icons, disabled buttons and casting | 4649, 4675, 4706, 5232 | event flag, string | event `.Refresh`; adding icons **missing** |
| cast spell | 4747, 4804 | ForceSpell actions, direct cast | `World.cast_directly`, `cast_directly_at`, `Scripts.compile` |
| learn, add, remove spell; identify; select spell | 4793, 5251, 5265, 4828, 6099 | spell book, GUI event, 2DA, dictionary | `World.learn_spell`, `Spellbook.forget`, `World.identify` (for a shop); select spell **missing** |
| find traps | 4846 | doors, containers, regions, actors near, `dstable.2da` | `World.detect_trap`, `detect_secret_door`, `actors_near`, `cure_invisibility` |
| replace and remove creature, area change | 4943, 5202, 5499 | Die, party, creature file, area | `World.die`, `leave_party`, `add_npc`, `remove_actor`, `actor_of_resource`, `move_between_areas` |
| movie, sound | 4989, 5305 | events | a private `World.play_movie` in `rest.blood:122` |
| overlays | 4997-5082 | overlay | `World.set_overlay` |
| cures, pause, magic resistance, hold | 5111-5188, 5325, 5352 | list, icons | as in stage 2 |
| damage animation | 5239 | animation | `World.play_damage_animation` |
| apply effect, on item | 5378, 5466, 5478 | EFF file, dice each tick, item in inventory | `Effects.apply_spell`, `World.count_items`; EFF file **missing** |
| local variable | 5545 | variables | `core` of the actor |
| familiar | 5609-5803 | creature by alignment, NPC list, VVC, strings | `World.move_familiars`, `add_npc`; making one **missing** |
| power words, min HP | 5963, 5972, 5998, 6250 | hit points, dice, Die | `World.die` |
| level drain, cure | 6208, 6362 | stats | see section 5 |
| stoneskin | 6276 | color gradient, dice | `CharacterAnimation.set_colors` |
| dispel by school or type | 6315, 6321, 6433, 6441 | `mschool.2da`, `msectype.2da`, strings | `RemoveLevelEffects` **missing** |
| reveal magic | 6373 | dispellable effects, color | `EffectList.has_dispellable` |

Missing for both stages: `CountEffects`, `GetEffectOrder`, `RemoveAllNonPermanentEffects`, `RemoveExpiredEffects`, `CreateEffectCopy`.

Random draws, whose order the parity tests must keep: 1280, 1532, 1829, 2347, 2382-2386, 2661, 3072-3076, 3084, 3234, 3999, 4216, 4532, 4548, 4870, 4908, 5402 (each tick), 6018, 6081, 6293, 6337; one per effect in a dispel (`EffectQueue.cpp:1728`); one in Turn (`Actor.cpp:5436`). Parameter 1 of Damage, CurrentHPModifier and MaximumHPModifier is rolled in `EffectQueue.cpp` near 770, not in the handler.

## 3. Results that depend on the game or the timing

| Feature | Lines |
|---|---|
| `RULES_3ED` | 901, 1082, 1406, 1763, 2213, 2326, 3210, 4471, 4859, 5182 |
| `REVERSE_TOHIT` | 879, 886, 3089 |
| `HAS_EE_EFFECTS` | 1751, 1773, 1971, 3083, 4117, 5296, 5390, 5411, 5442, 5449, 6271, 6291 |
| `ENHANCED_EFFECTS` | 1913, 2830, 3131, 3291, 3523, 4205, 4236, 4261, 4293, 5012 |
| `FIXED_MORALE_OPCODE` | 1855, 3614, 5392, 5451 |
| `PST_STATE_FLAGS` | 1269, 1740, 2455, 2816, 4465, 4577, 5094 |
| `IWD2_SCRIPTNAME` | 2425, 3012 |
| `IWD_MAP_DIMENSIONS` | 1898, 2350 |
| `GREY_DISABLED_CONTROLS` 2228, `BREAKABLE_WEAPONS` 4100 | |
| `IsIWDSpellBook` | 4682, 4717, 5255 |
| expansion is ToB | 5639, 5710, 5777 |
| `UseAsLibrary` (tests only) | 5335, 5339, 5913 |

There is no `IsPST` call in this part.

`FirstApply`: 961, 1086, 1174, 1198-1243, 1279, 1668, 1690, 1701, 1745, 1751, 1828, 1891, 1957, 1991, 2004, 2217, 2420, 3488, 3528, 3924, 4224, 4252, 4413, 4687, 4739, 5182, 5411, 5426, 5434, 5438, 5442, 5505, 5795, 6072, 6076, 6159, 6240.

Timing mode: every "base if permanent, else modified" stat handler and every user of `HandleBonus`; besides these 1000, 1006, 1055, 1090, 1558, 1658, 1745, 1883, 2195, 2224, 2352, 2562, 2571, 2589, 2789, 2824, 2841, 2928, 2999, 3097-3101, 3637, 3702, 3908, 4196, 4234, 4258, 5404, 5426, 6020, 6085, 6169, 6269.

Two rules of the queue explain many defects below. `EffectQueue::ApplyEffect` turns timing 4 into 1 before the handler runs. An effect with timing 1 ends only if the handler returns `FX_PERMANENT` or `FX_INSERT`; with `FX_APPLIED` it stays and runs in each refresh.

## 4. Defects of the C++ code

Of these, `blood/AGENTS.md` has a number only where one is named. I searched the table by words, so the planner should look once more before assigning a number.

### Plain
1. **963-965** percentage damage: with less than 15 ticks left `seconds` is 0, an integer division by zero. With equipped or permanent timing `Duration` is no point in time and the subtraction wraps. Should: at least 1 second, and a rule for effects without an end. Users 1954, 3169, 3497.
2. **2350, 2368** strength: 2348 sets `Parameter2` to `MOD_ADDITIVE`, so the tests for 3 are never true. The limit of 18 and the exceptional strength, which the comments promise, never come.
3. **895-932** main stats in the third edition: `CountEffects` compares parameter 1, so boni of different size add up, against the comment that only the highest counts. A bonus set to 0 is not restored in the next tick.
4. **2661** dispel of a magic weapon: arguments of `RollDispelChance` are swapped (compare `EffectQueue.cpp:1710`), so a stronger dispeller has less chance.
5. **3084** blindness in the EE: the size of the die is not shifted by 16 bits (compare 6009), so it is 65536 times too large. Without `FirstApply` the duration is rolled anew in each tick.
6. **3158-3161** disease: with two equal ones both return early, so neither works. Poison (1937) uses the order for this.
7. **1936-1937** poison: the count is of equal poisons, the order is of all. With another poison in front, two equal ones both run, against the comment.
8. **3213** disease in the third edition: the penalty to the armor class is lost in the same refresh, as `SetWisdomBonus` and `SetDexterityBonus` (`Actor.cpp:2803`, `2806`) sum the class anew. The plan names only the chance to hit (3214).
9. **3214, 6229** chance to hit: see section 5.
10. **3151-3259, 3478-3535** disease and regeneration: the icon, and `SS_DISEASED`, are set only in ticks that do something, but each refresh clears them. Poison sets them first (1941-1946).
11. **Permanent effects that change the base in each refresh**, as they return `FX_APPLIED`: 3470 (its siblings return `FX_PERMANENT`), 1775-1779, 3097-3101, 4227-4234, 4258, 6222-6226, 2003-2004.
12. **4196** confusion tests timing 4, which the handler never sees. So a permanent confusion lasts one refresh. The same result for a permanent slow (2247-2271).
13. **4565-4567** casting glow: `animRef` is a reference, so the hit animation overwrites the shared table for the rest of the program. The index into `castingHits` is not checked, but both tables have one size (`SPLImporter.cpp:26`).
14. **3968-3973** weapon immunity 13: the mask stays 0, so it never protects. Each other pair sets the mask in both cases.
15. **6293** stoneskin in the EE: the number of skins is rolled again in each tick from its own result, so it grows.
16. **`STAT_BIT_OR_PCF`** (`EffectQueue.h:93`) starts from the base (`Actor.cpp:3449`), so each bounce (5809, 5817, 5826, 5840, 5863, 5872, 5943, 5956, 6412, 6426) deletes the bits of those before it, and 5041 those of 3578. **`World.adjust_stat` with `.BitOr` copies this** (`stat_changes.blood:112`), on purpose by its comment, so the port has to use something else here.
17. **2042** remove curse with a named item: an empty slot gives a null pointer.
18. **2570** to hit in percent: the product has no sign, so a base below 0 gives about 42949672. Same kind as **D926**, which names other places.
19. **2305-2317, 2770-2773** bonus spells with 0x200: already in the plan (archived design of WS-11). The end of such an effect is **D902**.
20. **4710** disabled casting in IWD2: by the comments 2 is mage and 3 is cleric (4695), and the bits are cleric 2 and mage 4 (4700-4701, also `Spellbook.py:270`). The table gives them swapped.
21. **3795** detect alignment: a parameter 2 from 6 on reads outside of the table.
22. **3996-3999** create item: if only the third name is set, the empty second one can be chosen.
23. **4883-4886** find traps: no check for a missing area.
24. **4449** polymorph of the look only: index 23 is `ANIMATIONID` in the shared `polystat.2da`, but the file of IWD2 has no `STREXTRA` and only 23 rows (0 to 22). So IWD2 reads behind the list.
25. **1269-1276** charisma in PST: without a check of `FirstApply` each tick removes all other effects of the same spell.

### Unsure
- 1977-1979: poison "per second" is multiplied by the seconds of a round, while disease (3172) and regeneration (3506) use seconds. Likely a defect; the comment does not decide it.
- 990: the check for a two-handed weapon asks `Inventory::GetWeaponSlot()`, which is always the first weapon slot (`Inventory.cpp:1243`), and not the equipped one.
- 1456, 1464, 1491: death by petrification sets the state and takes it away at once.
- 1632, 1700: percentages without a sign (kind of D926). 1654: `<= 0` on a value without a sign.
- 2139-2181: saves ignore parameter 2.
- 2247: slow on a hasted creature ends the haste and slows it in the next tick too; the comments say "or". 2258: the icon of improved haste stays.
- 2444: curing a stun removes another icon than the stun ones.
- 2620: an alignment without law bits reads outside of the table.
- 2842-2869: a fade that is not permanent makes no progress. 2880-2887: the seventh entry is never reached.
- 3211: a contagion that Free Action stops has already lowered the stats.
- 3606: gold of somebody outside of the party is gone in the next refresh. 3666, 3670: a loss of reputation may meet **D923**.
- 3769 uses an absolute slot, 3737 one relative to the first weapon slot.
- 4002-4005: `FindPC(1)` may be null. 4031: an unknown mode moves to 0,0.
- 3578, 4685: shifts by a negative number or by 32 and more.
- 4913: illusions of power 9 stay. 5148: removes 0xb0 and not 0x7e; the comment doubts it itself.
- 5991 has `<` and 6011 has `>` at the limit. 6022: parameter 2 is not cleared before the stun, 6271 does it for sleep.
- 6031, 6044: area may be missing. 6050: sends the died trigger in each tick.
- 6170: duration for timings 2 and 9. 6215: maximum hit points of 0 wrap.
- 6232-6235: lockpicking is not in the list, and the promised lower limit of 0 is not there.
- 6337: the range of the random jump is not symmetric. 6378: 0xff00 is called blue, but `FromBGRA` makes red without opacity of it. 6399: shows the overlay of a bounce for a protection.
- 1260, 5171: a permanent charm or pause lasts one refresh.

## 5. Level drain, diseases and the chance to hit

### What the code says
- **Second edition** (`ReverseToHit = 1`: bg1, bg2, bgee, bg2ee, iwd, how, pst): a hit is `roll + defense > tohit` (`Actor.cpp:7588-7600`). Projectiles fail if `roll + defense < toHit` (`11925`).
- **Third edition** (`ReverseToHit = 0`: iwd2): a hit is `roll + tohit > defense` (`7600`). Projectiles fail if `toHit + roll < defense` (`11927`).
- 6229 `STAT_SUB(IE_TOHIT, mod / 2)` runs in all games. 3214 `STAT_SUB(IE_TOHIT, 2)` runs only with `RULES_3ED`; in the others the same diseases call slow (3220). Both write only `Modified`.
- **Melee and ranged attack**: `PerformAttack` 7380 -> `GetCombatDetails` 7012 (called at 7474) -> `SetBaseAPRandAB` 6758 (at 7015) -> `ToHit.SetBase` 6766 in the second edition, 6788 or 6808 in the third -> `ToHitStats::SetBase` `CombatInfo.cpp:228` -> `RefreshTotal` 207. There `total` is the sum of base and boni, and line 211 writes it over `Modified[IE_TOHIT]`.
- The roll uses `GetToHit` 7097, which returns `ToHit.GetTotal()` 7167 or `GetTotalForAttackNum` 7185. Both read the field `total`.
- **Projectile roll**: 11919 calls `GetToHit` directly, which also sums anew.
- Direct reads of the modified value found: `pst/GUIREC.py:516`. Scripts can ask for the stat too.
- The other handlers use `target->ToHit.HandleFxBonus` (2559, 3098, 4234, 4258), which turns the sign in the second edition and becomes part of `total`.
- The comment at 6228 calls the line an estimate of the chance to hit "recalculated based on class". The lines above it make the saves worse in both editions.

### What I conclude
1. A lower value is a better chance to hit in the second edition, and a worse one in the third.
2. **By its sign, 6229 would help the drained creature in the second edition** and harm it in the third. 3214 has the right sign, as it runs only in the third.
3. **Neither line changes any roll.** The rolls never read `Modified[IE_TOHIT]`, so "overwritten before the attack" is true but not even needed for this. The wrong value is only visible, for example on the record screen of PST, until the next attack or refresh.
4. So point 13 of the open points is a real error of the sign, but without an effect on fights today. If only the overwriting were repaired and the sign kept, level drain would begin to help in the second edition.
5. Proposal: 6229 as `HandleFxBonus(-(mod / 2), false)`, 3214 as `HandleFxBonus(-2, false)`. Not permanent, as both effects stay in the list and run in each refresh. In the third edition such boni do not add up (`CombatInfo.cpp`, `SetBonusInternal`): several drains or a drain with a disease count only with the worst.
6. This changes the balance of all second-edition games: a drained creature would hit less often than in C++. That is for the user to decide.
