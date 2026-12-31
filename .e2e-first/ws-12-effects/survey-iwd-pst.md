# WS-12 survey: IWDOpcodes, PSTOpcodes, leftovers of WS-11, stage 7

All of this comes from reading code. Nothing was built or run.
Paths: `IWD` = gemrb/plugins/IWDOpcodes/IWDOpcodes.cpp (3372 lines), `PST` = gemrb/plugins/PSTOpcodes/PSTOpcodes.cpp (1256),
`FX` = gemrb/plugins/FXOpcodes/FXOpcodes.cpp, `EQ` = gemrb/core/EffectQueue.cpp, `Actor.cpp` = gemrb/core/Scriptable/Actor.cpp.
Blood files without a folder are in blood/world. Opcode numbers are hexadecimal below 0x200 and come from gemrb/unhardcoded/*/effects.ids; those from 400 on are decimal (IWD2).

## 1a. IWDOpcodes (stage 5)

Shared or static: `effectnames[]` 157-286, `EffectRef` statics 289-311 (these cache an opcode; one more is local at 1597), registration 313.
Helpers: `ApplyDamageNearby` 319-341, `HandleBonus` 345-360 (copy of FX:876), `HandleSaveBoni` 362-370, `UndepleteSourceInnate` 3197.
Tables of names of 2DA files: 527, 585, 650, 729. `eamods` 1035 (FX has another one at 2880), `resref_sof1/2` 1463, `FatigueRef` 2903.
Other shared state: only the cache of `core->GetListFrom2DA`. Cleave changes the token/dictionary entry "EnableRollFeedback" for a moment (2954-2957).

| Group | Opcodes and lines | Needs from outside |
|---|---|---|
| AC, stats, skills | ACVsDamageTypeModifierIWD2 0 377; DrawUponHolyMight 84 421; IronSkins da 436; FadeRGB e8 472; skills 12a-131 1943-2006; Prayer2 f4 615; Curse2 f5 637; Recitation f9 750; RecitationBad fa 771 | AC/to-hit HandleFxBonus, colours |
| Damage | ColdDamage ea 484; ChillTouch ec 496 (iwd, how); ChillTouchPanic ec 507 (iwd2); CrushingDamage ed 518; VampiricTouch f1 552; BurningBlood f7 673; BurningBlood2 695 (in no effects.ids); LichTouch fb 784; BlindingOrb fc 803; SoulEater 115 1355; VitriolicSphere 119 1703; MaceOfDisruption 11c 1732; RodOfSmithing 123 1813; BleedingWounds 416 2383 | damage, draws, saving throws, summon (SoulEater), CheckIWDTargeting (RodOfSmithing) |
| Summons | IWDMonsterSummoning f0 532; AnimateDead f3 588; SummonMonster2 f6 653; SummonShadowMonster f8 731; SummonCreature2 103 1037; SummonPomab 106 1081; SummonAlly 410 2171; SummonEnemy 411 2179 | SummonCreature, 2DA (GetResRefFrom2DA, `pomab`), one draw, VVC, unsummon effect |
| Auras | SalamanderAura ff 854; UmberHulkGaze 100 920; ZombieLordAura 101 976; CloakOfFear 109 1196; ShroudOfFlame 116 1408 (iwd, how); ShroudOfFlame2 116 1467 (iwd2, spells effsof1/2); BeholderDispelMagic 125 1851; HarpyWail 126 1880; JackalWereGaze 127 1913; AreaEffect 417 2424 | actors of the area, PersonalDistance, GameTime, spells SPIN164/166/179, sound EFF_P111, draws |
| Undead, control | ControlUndead 107 and ControlUndead2 425 1124; TurnUndead2 118 1566; TurnUndead3 0x25 1646 (the comment says 511); Control2 412 2188; SlipperyMind 445 3008 | strings, sound ACT_06, LuckyRoll, triggers, Die, Panic, Turn, saves, feat, spells EffTU1-4 |
| Seven eyes | 10c-112 1249-1336; RemoveSevenEyes 113 1340 | LearnSpell with spin126-132 (`GameData.h:32`). FX has the same as fx_seven_eyes 8533 |
| Changes of the list | RemoveEffects fe 834; AvatarRemoval 104 1071; SuppressHP 11a 1721; CutScene 121 1801; AnimalRage 117 1508; Restoration 447 3029 | variable GEM_ACTIVE, SeeCore, FaceTarget, remove detrimental effects |
| IWD2 states and buffs | 400 2013; 401 2028; 403 2043; 404 2071; 405 2093; FireShield 406 2103; 407 2129; 408 2139; 409 2153; VisualEffectIWD2 413 2235; Overlay2 f2 2286; ResilientSphere 414 2345; 415 2358; 418 2479; 419 2500; EntropyShield 421 2517; 422 2539; 423 2554; Aegis 426 2576; 427 2627; 431 2699; 432 2720; 433 2741; DamageReduction 436 2844 and 443 2968; 437 2854; 438 2882; Tenser 444 2977; 446 3016; 448 3052; 450 3107; 451 3140; Bane 452 3178 | spell states, icons, overlays, colours, VVC, immunity to projectiles (list from 2DA), draws (Tenser). Many looks only with ENHANCED_EFFECTS |
| IWD2 with spells and fights | EffectsOnStruck 429 2645; ProjectileUseEffectList 430 2666; PersistentUseEffectList 434 2779; DayBlindness 435 2793; BarbarianRage 440 2904; Cleave 442 2924; CallLightning 449 3066 | trigger, ApplySpell, projectiles, IsDay, AreaType, CheckIWDTargeting, skill, SeeCore, PerformAttack, GetRandomEnemySeen (a draw), strings |
| Modal feats | PowerAttack 453 3203; Expertise 454 3231; ArterialStrike 455 3265; HamString 456 3302; RapidShot 457 3338 | personal stats, strings, spell charge, BackstabResRef (ARTSTR, HAMSTR) |

## 1b. PSTOpcodes (stage 6)

Static: `effectnames[]` 53-80, EffectRefs 688-705 and 1070-1071. Helpers: `SetRGBMod` 138, `ColorBoundInfringed` 426, `DamageLastHitter` 707-733, `ConvertTiming` 735-743.
Shared state outside: FadeColor of the WindowManager and the fades of `core->timer`.

| Group | Opcodes and lines | Needs from outside |
|---|---|---|
| Movement, status | RetreatFrom 6e 88; SetStatus ba 119; StopAllAction cf 1144; IronFist d0 1156; HostileImage d1 1170 (C++ only logs) | run away, stop time |
| Pictures | PlayBAM1 bb 151; PlayBAM2-5 bc-bf 218; MultipleVVC c5 635; ChangeBackground 0xc7 676 (the comment says c6) | VVC with blend/fade/twin, one draw for a random place, VEF, Map::SetBackground |
| Screen | FlashScreen c2 378; TintScreen c3 447-598; MoveView cd 1108 | fades with a colour, sound, viewport |
| Hit points | TransferHP c0 321; Embalm ce 1119 | damage, 1d6+1 |
| Spells | SpecialEffect c4 602 | DirectlyCastSpell ADDER, BALL, RDEAD |
| Overlay | c9 745-1020, 18 kinds | ApplyEffectCopy, draws (RAND(3,12), RAND(10,30), Roll), cells of the actor (HasVVCCell, GetVVCCells), sound magic02, GetSpellAbilityDie (clssplab.2da), LastHitter, last damage |
| Bless and others | Bless 82 1027; Curse cb 1050; Prayer cc 1073; DetectEvil d2 1177; JumbleCurse d3 1206; SpeakWithDead d4 1237 | all actors of the area, AffectAllInRange, text over the head, get hit, variable GLOBAL Speak_with_Dead |

Neither file uses SrcMgr (its one user among the opcodes is FX:4530) or the GUI scripts. The script system is used only through SeeCore (IWD:1556, 2940), ID_Alignment, SetVariable and triggers.

## 1c. What Blood already has

| C++ | Blood |
|---|---|
| Damage, GetHit, Die, DestroySelf | damage.blood:85, :365; death.blood:54, :281 |
| LuckyRoll, Roll/RAND, saving throw, ids match | combat.blood:86; movement.blood:70 `World.draw`; combat.blood:787; :155 |
| Turn, Panic, SetModal | modal.blood:337, :386, :70 |
| PerformAttack, AttackedBy, CheckCleave | attack.blood:247, :63; damage.blood:423 |
| Actors nearby, distance | area_queries.blood:161, :170, :134 |
| ApplySpell, ApplySpellPoint, ApplyEffects | service `Effects`, services.blood:7-24 (only `Off` exists) |
| DirectlyCastSpell, GetSpellDistance | casting.blood:502; spells.blood:379 |
| Projectile by number, launch | projectile_server.blood:38; projectile.blood:89 |
| LearnSpell, forget, recharge | spellbook.blood:383, :337, :296 |
| VVC: load, once, blend, fade, twin, owned by effect | scripted_animation.blood:137, :450, :536, :542, :550, :531; on an actor actor_drawing.blood:94 |
| VEF | compound_animation.blood:46, :125 |
| Overlays | overlays.blood:21, :30, :38 |
| Colour of a figure, locked palette | character_animation.blood:934, :905, :817 |
| Icon on the portrait | stats.blood:490, :497, both `priv` |
| Skill with bonus | lock.blood:91 `skill_of` |
| Text over the head, trigger, face, run away | overhead.blood:54; scripting.blood:370; lock.blood:102; movement.blood:162 |
| IsDay, stop time, viewport, fade to/from black | rest.blood:66, :184; timer.blood:144, :88, :102 |
| Variables | spawns.blood:224; death.blood:389 (`priv`) |
| Spell states | read stats.blood:575, cleared :416 |
| Immunity to projectiles | field actor.blood:324, cleared stats.blood:414, read effects.blood:253 |

Missing (grep by likely names found nothing, so a function under an unexpected name is possible):
- `Interface::SummonCreature` (Interface.cpp:1704) with the limit of summons, `CountSummons`, EA changes. spawns.blood:148 `spawn_creature` is `Map::SpawnCreature`, which is something else.
- `GetResRefFrom2DA` (Interface.cpp:4121), `GetListFrom2DA` (4156), `CreateUnsummonEffect` (EQ:390), `ApplyEffectCopy` (Actor.cpp:11665).
- `AffectAllInRange`, `CheckIWDTargeting` (EQ:2382, splprot.2da), removal of all detrimental effects.
- A setter for spell states (it takes an index, Actor.cpp:10391) and one for immunity to projectiles.
- `HandleFxBonus` of AC (CombatInfo.cpp:154-170) and to-hit (278-294). The fields exist (actor.blood:100-125).
- `SeeCore` (GSUtils.cpp:606; needs the objects of scripts, WS-13), `GetRandomEnemySeen` (Map.cpp:3471).
- `HasVVCCell`/`GetVVCCells`, `Map::SetBackground` (the fields are at area.blood:242-243, nothing reads them), a colour of the fade other than black.
- `GetSpellAbilityDie`, LastHitter.

Several of these (ApplyEffectCopy, spell states, SummonCreature, CheckIWDTargeting, HandleFxBonus) are probably needed by the base plugin too, so they should come before stage 5.

## 2. Shortcuts that WS-11 left

The repository does not say what stages 1 to 4 contain (.e2e-first/ws-12-effects/log.md names only stage 1, "probe of the pattern"). So the stage is given as "base", with the lines in FX.

| Place | Missing in Blood | C++ | Needs | First stage |
|---|---|---|---|---|
| actor_loader.blood:142 | The books of the file replace those after the refresh by the items. A spell taught in that refresh is lost. Join them instead | CREImporter.cpp:917-929 | Spell:Learn 93 (FX:4793), a second learner FX:5258, fx_seven_eyes FX:8533, IWD:1249-1336 | base; seven eyes of IWD in 5 |
| death.blood:238 | `CopySelf` only as (true, false): no things, personal stats, books or effects. `copy_inventory` (inventory.blood:1305) and `copy_spellbook` (spellbook.blood:447) exist but are not called | Actor.cpp:10707-10763; AddEffects 2702-2718 | ProjectImage ec (FX:6836-6887), level drain, ApplyEffectCopy. death.blood:213 keeps the plain mode | base |
| stats.blood:350 | Two parts: (a) the puppet ends with its master; (b) `CheckPuppet`: the master becomes invisible or held, and the image ends if casting is interrupted | (a) FX:6890-6905; (b) Actor.cpp:2638-2667, called 2769-2772 | PuppetMarker ed, only in the effects.ids of bg1 and bg2 among the games looked at (bg1, bg2, iwd2, pst) | base, with ec |
| modal.blood:69 | `set_modal` calls only `remove_source` (:80). It must also call `Effects.undo_spell`, so it gets `needs Effects`, and so do its callers | Actor.cpp:6603-6613; EQ:1424-1473 | all opcodes with EFFECT_SPECIAL_UNDO (table FX:405-778; none in IWD or PST), ModalStateCheck (FX:8652) | base, once the stat opcodes exist |
| fights_tests.blood:39-46 | The test layer undoes only FATIIMM (opcode 5d) | EQ:1438-1471 | the real `undo_spell` and FatigueModifier (FX:3424). Also the layer `Undoing` and the notes at stats_tests.blood:138, 727, 884 | base |
| glow of a weapon | Blood builds the effect already (items.blood:397-418, T608). Only the opcode is missing | Item.cpp:98, 232-243 | Color:PulseRGB 9 (FX:1324). PST maps 9 to Color:PulseRGBGlobal, so C++ finds no opcode there | base. D883 is about the missing palette picture |

Also open: spellbook.blood:569 (a shortcut), PolymorphCache (design.md:1402), GetTrapLimit (design.md:1694, FX:7081, 7487). design.md is openspec/changes/archive/2026-12-31-ws-11-world/design.md.

## 3. Stage 7

How the effects are off today, C++ (blood/e2e/WorldVectors.h):
- `Isolate` 565-576 removes the scripts and replaces every `fxqueue`. `DemoArea` 609-617 calls it, `CreatureOf` 628-629 empties the queue too.
- Replaced functions write down instead of applying: `AddAllEffects` 315, `RemoveEquippingEffects` 327, `Interface::ApplyEffect` 332-334.
- `waitingDamage` 300-303, 320 keeps the damage of opcode 12 until the end of the tick (5044-5045 in `GameTick` 5039-5060).
- `QuietTicks` 5063-5073 makes T627, `OrderedTicks` 5080-5151 makes T628; the file is opened at 6513.

Blood (blood/world/tick_tests.blood): layer `Wounding` 824-845 above `Noted` (fights_tests.blood), `trace_events` 880-899 adds the cures that C++ applied without an opcode, `take_hits` 902-919 undoes D910, `game_tick` 922-937, `demo_files` 862, T627 965-969, T628 1064.

To turn them on:
1. C++: a flag with which the replaced functions call the originals, the queue is kept, and `waitingDamage` is not used.
2. Blood: a test layer that calls the functions of WS-12 instead of `Noted`/`Wounding`. ws-12-effects.md:45-49 wants the layer in the tests only.
3. New sections with new names. Committed lines stay as they are.
4. A fixture. The demo has no effects.ids and no spells or things with effects, so the party needs an effects.ids and own ITM/SPL files in the test resources.
5. Print the hash of the effects of each actor. Undo known differences (D910 and the new ones of WS-12) between ticks (ws-12-effects.md:58).
6. Both engines must apply in the same order and draw the same numbers. Each fix in section 4 that changes draws or damage needs its undoing.

The hash `fx=`: `HashEffects`, gemrb/core/Trace.cpp:336-357 (FNV, `Hash64` 40-73), written at 406. Format: blood/AGENTS.md:212.
- It covers all fields but `Resource`, which it reads through `VariableName` (they share memory). The widths are those of the C++ types.
- Blood has `first_apply` in `gemrb.formats.Effect` (blood/formats/effect.blood:62), and caster, random value, spell level and second delay in `LiveEffect` (effects.blood:19-25).
- There is no field for `Resource4` in Blood, and the shared memory of the names must be rebuilt for the hash.
- `HashEffects` is a static function, so the generator of the vectors cannot call it. It has to be exported or copied.

Game files:
- None can be read in this container: `/game` does not exist, and no `chitin.key` of BG1 or BG2 was found. Only the demo and small test files are here.
- `/game` is mounted read-only only by the recipe `blood-dev-box-game` (orca.yaml:20, scripts/orca-vm/blood-dev-box/create.sh:27-30, lib.sh:47-48, folder from `BLOOD_DEV_BOX_GAME_DIR`).
- migration/blood/README.md:137-153 says BG1 is mounted and BG2 is on the host but not mounted. An open task is in ws-00-bootstrap.md:94.
- No test has the tag `game` yet, and no helper finds the files. Stage 7 has to define that, with a skip when the files are missing. `Key.open` (blood/res/bif_tests.blood:67) reads the archives.
- ws-12-effects.md:71-72 asks for every SPL, ITM and EFF file of BG1 **and** BG2 in both engines, so the mount of BG2 must be solved first.

## 4. Defects of C++

grep of blood/AGENTS.md found no entry for any of these. Certainty is from reading; no case was run.

### Plain

| Place | Does | Should do, and why |
|---|---|---|
| IWD:2348 | `SetSpellState(SS_HELD \| SS_RESILIENT)` sets state 23, which is SS_AID | Set 7 and 21 one by one. The function takes an index (opcode_params.h:84, 98, 100) |
| IWD:1579 | `Clamp<ieDword>(level + levelMod, 0, 50)`: a sum below 0 wraps and becomes 50, so a bad roll turns everything | Clamp as signed. TurnUndead3 does (1658) |
| IWD:1817 | `Roll(1,100) < 5` is 4 % | 5 %, as the comments at 1810-1811 and the name of the variable say |
| IWD:705 | `GameTime % round_sec`: every 6 ticks | `round_size`, as in the other auras. No effects.ids has this name, so nothing reaches it |
| IWD:1238 | CloakOfFear gives the effect to `target`, the carrier, once for each neighbour | To `victim`. The loop excludes the carrier on purpose (1233) |
| IWD:1420, 1449 | ShroudOfFlame keeps the number of rounds in Parameter1, so the first damage is that number and not 2d6 | Set it to 0 after the duration is computed |
| PST:1091 | `type ^= 1` stays for the next actors, so each evil one swaps bless and curse for all after it | Compute the type for each actor |
| PST:1133 | Embalm adds to the base hit points in every refresh (states are cleared each time, so the guard at 1122 does not help) | Only with FirstApply, as EnergyDrain does |
| PST:1249 | SpeakWithDead always returns FX_NOT_APPLIED, which ends it (EQ:1264-1267). The variable is set only if the duration is 1 tick | FX_APPLIED until the countdown ends |
| PST:897-898 | At the limit, the bonus becomes what is above the limit | `max(0, limit - strength)`, signed. The comment says "only up to a limit" |
| PST:369 | `SavingThrowType` is passed as `critical` of `Damage` | IsVariable comes before it (Actor.h:766, as in IWD:1454) |
| PST:176, 260 | Compares TimingMode with 0, but EQ:1176-1177 made it ABSOLUTE. Animations with a duration play once; 188 is unreachable | Compare with ABSOLUTE too |
| PST:735-743 | Duration becomes absolute with timing 0. Copies (770-932) are prepared again: (N*15+time)*15+time, almost endless. With timing 1, the time is not added and the overlay ends at once | Relative duration for the copies, absolute one for the overlay |
| EQ:1467 | Undoing uses `0xffffffff - Parameter1`, which is -p-1: undoing +3 takes 4 away | `0 - Parameter1`. **Committed vectors have this result** (`[refreshing in how]`, FATIIMM sets the base fatigue to -1), so the fix needs an undoing in those tests |

Permanent timing with FX_APPLIED: the effect stays in the queue, and HandleFxBonus/HandleSaveBoni/HandleBonus change the base again at every refresh.
IWD 630-632, 642-644, 765-767, 776-778, 1613, 2035, 2373, 2607, 2633, 2714, 2893, 2989-2993, 3022, 3057, 3191; PST 1040, 1060, 1135-1137. Should return FX_PERMANENT, or change the base only once. Whether game files use this timing here is unknown.

Reads without a check (a crash if it happens): IWD 1149 (no area), 1577 (caster gone), 2678 (no spell file), 1105 (empty table); PST 324, 624, 639 (no owner), 714, 1086 (no area), 483-484 (division by 0 if the duration ends now).

### Unsure (port as is, note as open point)

- PST:1040-1045 and 1060-1065: bless and curse do exactly the same, and Prayer passes the same Parameter1 to both. One sign looks wrong, unless files give a negative value to Curse.
- EQ:1467: undoing an effect that sets a value (Parameter2 = 1, as in FATIIMM) cannot give the old value back at all.
- IWD:1236: CloakOfFear uses the gaze of the umber hulk (confusion) for fear.
- IWD:1707-1716: VitriolicSphere: how often, no new roll for the target, dice added again for the neighbours.
- IWD:827: BlindingOrb, 1d6 seconds or rounds.
- IWD:1172-1183: the state of ControlUndead is set only at the first time, although states are cleared in each refresh.
- IWD:1591, 1593 use `<=`, 1687, 1692 use `<`. 1599-1606: the changed effect loses FirstApply.
- IWD:985, 1209: Eye of the Mind is checked on the carrier, not on the victim.
- IWD:928-929, 992-993: these auras overwrite their own Duration and never end.
- IWD:1249-1351: the base bit of the seven eyes is not cleared at the end, and RemoveSevenEyes leaves the effects.
- IWD:1937: JackalWereGaze returns APPLIED, the two similar ones NOT_APPLIED.
- IWD:2986: Tenser adds hit points before the maximum rises. IWD:2415: the icon shows only on ticks with damage.
- IWD:2590: the comment on Aegis promises a deflection bonus that is not there. IWD:3192: Bane lowers the morale break.
- IWD:2118-2120: FireShield with a permanent duration. IWD:2782-2786: interval in ticks.
- PST:364-371: TransferHP does nothing if the receiver is healthy. PST:188, 286, 947, 1003 subtract Ticks from a GameTime.
- PST:959-962: an overlay ends when its picture is missing, for example after loading.
- effects.ids of how and iwd2 map f7 to BurningBlood, while the comments want BurningBlood2.

Related numbers that exist: D883 (glow), D902 (bonus slots), D903 and D906 (learning in IWD2), D910 (morale), D913 (PST armor spell), D920 (the `*` of the backstab spell, see IWD:3288, 3325), D959 (loader), D971 (Bounce:SpellDec).

## Not checked

- Handlers of FXOpcodes, except those named here.
- Real game files: which timings and parameters they use with these opcodes.
- The contents of stages 1 to 4.
