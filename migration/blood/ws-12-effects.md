# WS-12 Effects and opcodes

**Depends on:** WS-11 (11e actor, 11f items). It starts after the [spike of WS-15](ws-15-gui-scripts.md#spike) · **Unblocks:** 13, 15

**Phases** (since 2027-01-01, see [03-phases.md](03-phases.md#what-moved-out-of-phase-1)): the stages 1 to 4 and 7 are phase 1, and
WS-13 starts after stage 7. Stage 5 (`IWDOpcodes`) is phase 3 and stage 6 (`PSTOpcodes`) phase 4, as no `effects.ids` of BG1 or BG2
names one of their opcodes. Until stage 6 the arm `not_ported` and its `shortcut:` stay.
The stages 5 to 7 port nothing that only the enhanced editions reach, and test with the original games only
([rule](03-phases.md#the-enhanced-editions-are-not-ported)). Stage 4 may finish as it is planned.

## Scope

| Source | Lines |
|---|---|
| `Effect.*`, `EffectQueue.*`, `EffectMgr.h` | ~2.8k |
| `SrcMgr.*` | 0.1k |
| plugin `FXOpcodes` (shared opcodes) | 8.7k |
| plugin `IWDOpcodes` | 3.4k |
| plugin `PSTOpcodes` | 1.3k |
| `damages.h`, `opcode_params.h`, opcode tables in `unhardcoded/*/effects.ids` style data | data |

## Design notes

- Opcode handlers are plain functions: `fn(mut World, mut Effect, target: ActorId) -> FxResult`, with `needs` for the services that
  they use. There is no `mut Engine` during an update.
- The registry is a `match` over the opcode (no plugin loading). A table of `fn` cannot hold functions that need services, which the
  compiler refuses ([report of the spike](python-spike/REPORT.md#4-what-follows)). Where the games differ in an opcode, the `match` asks for the game.
- Never keep a view of the world across a call of `Effects`, `Scripts` or `GuiRules`. The compiler refuses it.
- Handler order and timing modes must match exactly; effects apply on stat
  recalculation each tick.

## Tests

New, before porting: vectors of the C++ code for each opcode family on an actor of a fixture, as in
WS-11, and the Blood tests from their output. Differential traces with effect-list hash per tick.
For IWD, IWD2 and PST there are no game files, so `IWDOpcodes` and `PSTOpcodes` are ported, not
verified with game data.

## Split

By opcode number ranges (e.g. 0–99, 100–199, 200–299, 300+) and by game file;
handlers are independent once the queue core is done.

## Inherited obligations

Earlier workstreams left these to this one. The planner of this workstream reads the sources again, as the lists
grow until WS-11 is merged, and gives each item a requirement or a reason why it is dropped:

- `git grep -n 'shortcut:.*WS-12' -- blood` lists the places in the code that wait for this workstream. At the end
  of the workstream it gives nothing.
- The service `Effects` of `gemrb.world` has only the layer `Effects.Off`. This workstream writes plain functions that do its work and
  name the services they need, also `Effects` itself. It writes no layer that needs another live one: effects, scripts and GUI scripts need
  each other in a circle, which Blood refuses, so [WS-16](ws-16-interface-core.md#design-notes) ties the layers. Its tests provide a layer of their own that calls the functions.
  The functions are for `apply_all`, `apply`, `clean_up`, `apply_spell` and `apply_spell_at` with `launch_spell_at` and the limit of traps,
  `undo_spell`, `add_equipping` and `remove_equipping` ("World" in [blood/AGENTS.md](../../blood/AGENTS.md)). `EffectList` is
  extended here, not written again.
- Who calls them in a tick: `update_timer` calls `refresh_effects` for each actor of the current area, which is `Actor::RefreshEffects` and exists.
  This workstream has only what is inside of `apply_all`. The tick of an area calls `clean_up` before the scripts of
  each actor, also for those who are held, but not for those for whom the time stands still. It also calls it for bodies.
- Two results of C++ that the review of stage 13 of WS-11 found, points 12 and 13 of "Unsure" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md):
  - Plain: the penalty to hit of diseases in the third edition (`FXOpcodes.cpp:3214`) and of level drain (`6229`) is written only to the modified stat,
    and `ToHitStats::RefreshTotal` (`CombatInfo.cpp:207`) overwrites it before each attack. It is fixed here, with a D number.
  - Unsure: level drain takes away from `IE_TOHIT`, which helps the drained one in games where a lower value is better. Ask the user.
- The C++ engine keeps its defects (decided by the user on 2026-12-31), so the traces with effects undo D910 and the others that they reach in the test, see [Known differences](02-test-parity.md#known-differences).
- The differential ticks of WS-11 run with empty lists of effects ("Isolation" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md)). This workstream turns
  them on: the hash `fx=` of the trace, and the stats of a party that wears magic items.
- From the code: spells that an effect teaches when a creature is loaded (`world/actor_loader.blood`), the things,
  books and effects that a copy of a creature takes from its source (`world/death.blood`), puppets that vanish
  with their master (`world/stats.blood`), permanent changes of a modal spell (`world/modal.blood`), and the
  effect of the glow of a weapon.
- Two defects of the opcodes for bonus slots (`fx_bonus_wizard_spells`, `fx_bonus_priest_spells`) and
  `RestoreSpells` (`FXOpcodes.cpp:7259`, D1088 to D1090) are described in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md). They
  are fixed and noted, not copied (see [Known differences](02-test-parity.md#known-differences)).
- `SrcMgr.*` (lists of strings in `.src` files, 112 lines) had no owner. Its first user is an opcode
  (`FXOpcodes.cpp:4530`), so it is ported here, next to the tables of `gemrb.formats`. WS-13 uses it for two
  actions (`Actions.cpp:1714`, `1732`).
- At least one test with the tag `game`, see [Game data on the machine](README.md#game-data-on-the-machine):
  every SPL, ITM and EFF file of BG1 and BG2 is applied in both engines.

## Open points

### Unsure results of the queue

Each one looks odd in C++, but it is not certain that it is a defect. Blood does the same as C++ until the user decides, except for number 28 until stage 3 is done (see [Known differences](02-test-parity.md#known-differences)).
All of them come from stage 1 and from reading the code. Nobody has looked at how the original games behave. Lines without a file are those of `gemrb/core/EffectQueue.cpp`.
A result that turns out to be a defect gets a D number, a run of C++ and a test, and leaves this list. The later stages add their own points here.

| No. | What C++ and Blood do | Why it is unsure | Recommended |
|---|---|---|---|
| 1 | An effect with timing 6 uses one time as its start and as its end, so it ends in the refresh after the one in which it starts (1201 to 1218) | the timing is described as a delay with a duration | keep, until a game file with this timing is found |
| 2 | In PST the length of a delayed effect counts in seconds after its delay has counted in ticks (1211), and timing 5 counts in ticks (1187) | the comment at 1189 names timing 5 among those in seconds | keep, there is no PST data to check it |
| 3 | Undoing a permanent effect applies the opposite number, also for an effect that sets a value or a percentage (1467) | the old value cannot come back in this way. Nothing stores it | keep |
| 4 | Undoing a spell reads only its first ability (1446) | C++ writes a warning for spells with more of them | keep |
| 5 | Any value in `IsVariable` adds the caster level to the number of dice (698) | the same field has flags of damage effects, such as "save for half" (1047), so a flag also adds dice | keep (decided by the user on 2026-12-31) |
| 6 | If the lowest two bits of the second parameter are 3, a saving throw halves any effect with dice (707) | the rule reads like one for damage, but it holds for all opcodes with dice | keep |
| 7 | Antimagic on the target ends all checks, so the effect works without immunity, magic resistance and saving throws (1096, 1100) | antimagic should rather protect. The comment for the spell state speaks of level immunities that the spell adds | keep (decided by the user on 2026-12-31) |
| 9 | If an effect aborts its spell, the whole spell counts as resisted, also if effects before it have worked (678) | the caller cannot tell the two cases apart | keep |
| 10 | An opcode without a handler aborts the rest of its spell (1235) | one unknown effect stops effects that are known | keep, all known opcodes have a handler at the end |
| 11 | `CountEffects` also counts effects that have ended and wait for the clean up (2214) | the other questions about the list pass over them | keep, until an opcode shows a wrong number |
| 12 | `RemoveExpiredEffects` also removes delayed effects that have not started (1637) | a FIXME asks this too, and thinks it is right | keep |
| 13 | `RemoveLevelEffects` also ends worn and permanent effects (1658) | the comment says that whole spells are removed | keep |
| 14 | A dispel rolls for each effect and not for each spell, so a part of a spell can stay (1700) | a spell is one thing for the player | keep: a roll for each effect (decided by the user on 2026-12-31) |
| 15 | `RemoveAllDetrimentalEffects` ends every effect whose second parameter is above 5, also one that helps (1557) | the kind is unknown there | keep |
| 16 | The evasion of `splprot.2da` looks only at levels: a thief of level 7 outside of IWD2, where a monk never has it, and a thief of level 2 or any monk in IWD2 (2457 to 2472) | a FIXME asks to check for evasion itself | keep |
| 18 | In IWD2 the bonus of the effect itself is taken out of the bonus for the saving throw (1035) | a FIXME calls it a guess | keep, there is no IWD2 data to check it |
| 19 | The time after which a summoned creature vanishes is cut to whole seconds, so it can go up to 14 ticks early (402) | less than a second, and the field has seconds | keep |
| 20 | Copying an effect with `IsVariable` takes the name of the variable and not the resources (`Effect.cpp:75` to `80`), so the end of `Resource4` is lost. Blood does not have this field | both share their memory, and no use of the lost part is known | keep |
| 21 | The rows 80 and 81 of `splprot.2da` are named `near_enemies` and `not_near_enemies`, but they ask for the relation of owner and target, not for a distance | the names and the values do not fit each other. This is data, not code | keep |
| 22 | An effect that starts again after loading tells its text of `efftext.2da` in each refresh, as each one counts as its first application (437, 1244). Blood too | the text should come once. The `efftext.2da` of BG2 has no row for such an effect, so nobody sees it there. The files of the other games were not checked | keep, until a table has such a row |
| 23 | An effect that a spell adds during a refresh works twice in that refresh: when it joins the list, and when the loop reaches it (`Interface.cpp:3705`, `EffectQueue.cpp:436`; seen in the run, T743). With the next refresh it counts once. Blood too | a bonus is doubled for one refresh. The comment above `ApplyEffectQueue` knows the problem | keep (decided by the user on 2026-12-31) |
| 24 | Undoing a spell that sets a stat sets it to the negative number, so undoing "fatigue 3" gives -3 and not the value from before (`EffectQueue.cpp:1467`; seen in the run, T740) | the old value is not known any more. Blood does the same, without the error of D1004 | keep (decided by the user on 2026-12-31) |
| 25 | Undoing a spell tells the text of the effect again, as it counts as a first application (`EffectQueue.cpp:1470`; seen in the run, T740). Blood too | the text tells that the effect begins | keep (decided by the user on 2026-12-31) |
| 26 | A list that is thrown back without a caster works on the target, and the answer is -1 (`Interface.cpp:3718` to `3725`; read) | nobody is there who could get it, so it could as well do nothing. Blood does the same | keep (decided by the user on 2026-12-31) |
| 27 | The effects of a thing are resisted with the base stats of its wearer, as `Actor::AddEffects` resets them first (`Actor.cpp:2705`; read, not run). Blood too | it matters only for effects of worn things that can be resisted, with a bonus from another effect | keep (decided by the user on 2026-12-31) |
| 29 | After a refresh inside of a handler the effects behind it count twice until the next refresh: the inner refresh applies the whole list, and the outer loop then adds the rest again (431, `Actor.cpp:2668`, 2720). Blood too | a bonus is doubled for one refresh, as in 23 | keep |

Decided by the user on 2026-12-31: 8, 17 and the second part of 13 are defects and corrected in Blood, so they left the list. They are D1145 (half damage without a saving throw),
D1147 (the text of a sequencer) and D1146 (the first spell without a source). 5, 7 and 14 stay as in C++. No other one needs a decision now. 22 came later, with slice 3, and 23 to 27 with slice 4: these five stay as in C++, as the user decided on the same day.

### Unsure results of the opcodes up to 0x70

From the plan of stage 2, all read and not run. Lines are those of `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`. Blood does the same as C++ until the user decides.

| No. | What C++ and Blood do | Why it is unsure | Recommended |
|---|---|---|---|
| 30 | Poison of the kind "1 point every n seconds" waits n times the seconds of a round (1977) | disease (3172) and regeneration (3506) of the same kind count seconds. It makes such a poison about 6 times weaker in BG2 | ask the user, as a player notices it. Keep until then |
| 31 | A permanent berserk, panic or blur keeps its bit, but loses its icon and its spell states after one refresh (1090 to 1121, 1883 to 1915, 2824) | the bit alone does most of the work | keep |
| 32 | A permanent charm lasts one refresh (1259) | the comment says "don't stick if permanent" | keep |
| 33 | A death by stone or ice with a body that falls apart sets the state and takes it away at once (1456, 1470, 1491) | the pieces of the body may need the state, but the bits "are turned off on death" by a comment | keep |
| 34 | The envenomed blade of IWD2 adds its number to the constitution, a disease subtracts it (2003, 3191) | the data may hold a negative number | keep, there is no IWD2 data to check it |
| 35 | Damage "only with fists" is refused if the slot of the fist is empty, the comment says "not selected" (1385 to 1392) | the slot always has the fist for persons of a class | keep |
| 36 | A percentage of hit points is counted without a sign, so a negative one gives a very large number (1632, 1700, 1704) | a negative percentage has no meaning there. D1031 is about a negative base, which exists | keep |
| 37 | The five saving throws always add and ignore the kind of change (2139 to 2181) | other stats know "set" and "percent" | keep, until a game file has another kind |
| 38 | A slow on somebody with haste only takes the haste away, and slows him from the next refresh on. The icon of an improved haste is not looked for (2255 to 2258) | haste and slow should perhaps cancel each other | keep |
| 39 | A second slow ends at once while another one runs, also if it would last longer (2259) | the target is free again when the first one ends | keep |
| 40 | The cure of a stun removes the icons for "held" and "hopeless", and not the one for "stunned" (2443) | the stun shows its icon itself, so it goes with the effect | keep |
| 41 | A magic weapon is only dispelled with a second parameter of 3 or more, so not by the kinds 0 to 2 (2650) | the comment speaks of the high word alone | keep |
| 42 | A fade that is not permanent makes no progress, as each refresh starts from the base again (2842 to 2869) | it only moves by one step | keep |
| 43 | The last of seven kinds of a summoned creature is never used, as the test ends one earlier (2880 to 2891) | a comment calls the values uncertain | keep |
| 44 | The contagion of IWD2 has already lowered three abilities for this refresh when free action refuses it (3205 to 3212) | it lasts one refresh | keep |
| 45 | Gold for somebody outside of the party is gone with the next refresh (3606) | it changes only the modified stat and ends | keep |
| 46 | The second of two effects that change the sex ends itself instead of changing it back (2954) | two belts would give the first sex again, or not | keep |
| 47 | The power word that blinds in PST counts its length in ticks and leaves the timing as it is (3067 to 3080) | 150 to 390 ticks are 10 to 26 seconds, which can be meant | keep, there is no PST data to check it |
| 48 | In games with a fixed morale the opcode sets the base to 10 without asking who has morale (1855) | the other branch asks | keep |
| 49 | An effect that turns undead and has a duration turns again in each refresh (3697) | its files have no duration as far as known | keep |
| 50 | Two effects that set the chance to hit add up (2565) | a FIXME says that they should not | keep |
| 51 | A disease of a percentage has no minimum of 1 point, a poison has one (3167, 1954) | a small percentage does nothing | keep |
| 52 | Without `splstate.ids` there are only 192 spell states, so prone (249) and diseased (250) are never set (`FXOpcodes.cpp:2233`, 3256; `Actor.cpp:2290` to 2301) | the handlers set them in all games | keep |
| 53 | A stun by hit points shows the icon of Icewind Dale (44) in the refresh that rolls, also in BG2, and only that refresh sets `IE_HELD` (2391 to 2393; seen in the run, T748) | later refreshes show the usual icon and do not hold | keep |
| 54 | In PST the charm of a mage (source type 2) with an empty source would end all effects without a source (1269 to 1276; read) | no such effect is known in the data | keep |
| 55 | In IWD2 a malus to hit after a bonus is ignored (+3, then -2 gives 3), but in the other order they add up to 1 (`CombatInfo.cpp:21` to 45; read) | the order of two effects should not matter | keep |
| 56 | The kind 16 of the armor class replaces the natural one if the total is higher, also in games where a high armor class is good (1015; read) | in IWD2 it lowers a good armor class | keep |
| 57 | A charm whose file has a number of dice counts as one by an enemy from the second refresh on, also if a friend charms (1186; read) | the field is used as a memory, and the file can have a value there | keep, until a file has one |
| 58 | A charm with a delay whose caster is a door or is gone takes the target itself as its caster, as the refresh has him as owner (1178; read) | the target is no caster | keep |
| 59 | Only `State:Charmed` is counted to find the newest charm, so several effects of `ControlCreature` all work (1166; read) | both have the same handler | keep |
| 60 | `Cure:Sleep` does not end `State:Sleep`, and slowness does not end `State:Haste2` (1070, 2257; read) | these are second names of the same state | keep |
| 61 | A death by petrification sets the state, and the rule for all kinds but cold takes it away at once. The same with the frozen state of the kind 128 (1456, 1464; seen in the vectors) | the body does not look petrified | keep |
| 62 | The poison of an envenomed blade adds its amount to the constitution instead of taking it away (2003; seen in the run) | a poison should weaken, but a file can have a number below 0 | keep, until a file shows it |
| 63 | Whoever is raised in another area faces in the direction of the second parameter, which is the kind of change for `CurrentHPModifier` (951; read) | the number means something else there | keep |
| 64 | If a poison of a percentage hurts in its first application, this part is not taken off the total (1956 to 1962; read) | one part too much | keep |
| 65 | A disease of the kind "seconds" with the amount 0 hurts in each refresh (3172; read) | the amount is the pause, so 0 is no sensible value | keep |
| 66 | A change of the party's reputation of the kinds 4 and up with a number below 0 gives the highest reputation (3666 to 3672; read) | D1043 corrects only the kind 3 | keep, until a file has such a number |
| 67 | Gold by a percentage is counted in 32 bits and wraps with much gold (3622; read) | 43 million gold with 100 per cent are needed | keep |
| 68 | `SummonCreature` takes the experience (`IE_XP`) of a creature from the level and not its value (`Interface.cpp:1836`, with a FIXME there; read) | creatures of a file mostly have no experience, so only one comes | keep. Monster summoning (4130) gives its first parameter as the level. T797 compares it with C++ |
| 69 | A magic weapon for two hands beside a shield destroys what was in the magic slot, although the spell fails (3721 to 3729; read) | the spell should change nothing | keep |
| 70 | In PST a charm or a blur of a spell that has a delay ends the other effects of its own cast when it starts (1269 to 1276, 2816 to 2823; read) | D1034 ends the older ones only when the effect starts, and with a delay those of its own cast are older | keep, until a file has such a spell |
| 71 | In the refresh in which an older charm ends, it still works beside the newest one (1167; read) | only the newest one should work | keep, it lasts one refresh |
| 72 | The rolled length of a blindness is only written as its duration, so it does not count with the timings 1, 4 and 9, and with 7 it ends after one refresh (3068 to 3086; read) | `stun` sets the timing too (2389) | keep |
| 73 | If the refresh of a new magic weapon ends the effect that made it, the effect still becomes an `Item:Remove`, as its entry has ended before (D1160). In C++ it would stay ended (3713 to 3738; read) | otherwise the weapon would stay for good | keep |

### Unsure results of the opcodes 0x71 to 0xe6

From the plan of stage 3, all read and not run. Lines are those of `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`. Blood does the same as C++ until the user decides.

| No. | What C++ and Blood do | Why it is unsure | Recommended |
|---|---|---|---|
| 74 | `Item:Equip` takes its second parameter as the number of a slot of the inventory, and hands it on for a weapon as the number of a weapon slot (3763 to 3771) | `SetEquippedSlot` counts from the first weapon slot, and `QuerySlotEffects` from the first slot | keep |
| 75 | The kinds of the protection from weapons from 14 on leave the mask and the value at 0, which fits every weapon (3922 to 3980) | an unknown kind should rather protect from none | keep |
| 76 | A thing that is made for a time for a familiar goes to the member 1, but its removal looks at the familiar, so it stays. For others all things of this name go at the end, not only the new one. The removal also reads the number of charges as its flags if the second parameter is not 0 (4002 to 4021) | the end should take what the effect has made | keep |
| 77 | `Item:CreateInSlot` writes over what is in the slot: effects of an old worn thing stay, and those of the new one do not start (4665) | a worn thing should have its effects | keep |
| 78 | `FreeAction` ends the effects of the number 0xb0 and not those of 0x7e, although both are a movement modifier (5146) | one of the two could be forgotten | keep |
| 79 | A pause of a target for good lasts one refresh, as the handler gives `FX_PERMANENT` after it has set only the modified stat (5162) | the same form as the confusion (D1045), but no file is known that pauses for good | keep |
| 80 | A second mirror image gives only its number of images to the first one. Its time and its kind are lost, except for a permanent one (3903 to 3913) | the longer one of the two could count | keep |
| 81 | The roll against the detection of illusions is made with the luck of the hidden one, and a good luck lowers it, so that he is found more easily (4903) | luck should help him | keep |
| 82 | `PowerWordKill` works below its limit, and `PowerWordStun` up to its limit (5991, 6011) | both spells are described in the same way | keep |
| 83 | The level drain takes points from six skills, but not from opening locks (6232) | the comment says "all" | keep |
| 84 | `RandomTeleport` does not reach as far to one side as to the other, as the rolls start at 1 (6337) | one cell at most | keep |
| 85 | The color of `Reveal:Magic` is called blue in a comment, but 0xff00 is another one in the order of these bytes (6378) | the original has not been looked at | keep |
| 86 | `Protection:SecondaryTypeDec` sets the overlay of a bounce (6399) | the other protections that count have none or their own | keep |
| 87 | `PlayVisualEffect` starts again in each refresh, so its test for later ones never works, and a picture that is over starts anew (6129 to 6160) | the test looks as if it should end the effect | keep |
| 88 | `ApplyEffect` draws the chance of its inner effect in each refresh. Outside of the enhanced editions what the inner effect has rolled is also rolled anew (5405, 5414) | a bonus with dice changes in each refresh | keep |
| 89 | `Spell:Learn` gives no experience without a flag, while its comment says that it does (4793) | the comment or the flag is the wrong way round | keep |
| 90 | The length of a `CastingGlow` is its duration less the time of the game. With a delay the duration is over by then, and the glow has the length 0 (4589) | a glow with a delay is not seen | keep |
| 91 | The death of a familiar hurts the member 1 and not its owner (5750) | the protagonist is its owner in most games, so nobody notices it | keep |
| 92 | `DisplayString` with a list does not ask for the protection from a text, and a protection with the number 0 fits every text (4530, 4554) | as with the protection from a string of stage 1 (D1008) | keep |
| 93 | `DisableCasting` of everything leaves out the spells of a class: 14 and not 30 (4710) | the comment says "all" | keep |
| 94 | `Spell:Remove` of a number of spells below 0 takes all, after counting down about 4 billion times in C++ (5281). Blood stops when nothing is left | only the time differs | keep |
| 95 | The protection from a spell stops the rest of its own spell only if its source is the protected one (5896 to 5959) | the order of the effects in a file then matters | keep |
| 96 | Which of the two rolls of `RandomTeleport` comes first is open in C++ (6337) | another compiler can swap them. Blood takes the order of the run | keep |
| 97 | Base morale of the neighbours of somebody who is imprisoned falls or rises as if he had died (6050, `Actor.cpp:5566`) | he is not dead. D1063 only stops the repetition | keep |
| 98 | A casting level below 0 that is multiplied by a percentage becomes very high in C++, as the arithmetic has no sign (5590, 5597) | a penalty should stay one | keep |
| 99 | An overlay with a picture of its own shows the usual picture if it is set at once, as its effect is not in the list yet (`Actor.cpp:1289` to 1322) | from the next refresh on it would be its own | keep |
| 100 | `DetectAlignment` reads its color in another order of bytes than the other handlers (3789) | red and blue may be swapped in one of them | keep, compare with the original game |
| 101 | An `ApplyEffect` whose inner effect ends the outer entry, and then goes on itself, would bring the outer entry back (`basics.blood`, `end_entry(…, true)`) | no opcode up to 0xe6 does this | settled: such an entry stays live with a mark, and a nested refresh passes it over, so what ends it wins as in C++ (stage 4, slice 2, T812) |
| 102 | Three effects of broken files have no end, in both engines: `ApplyEffect` with a file that names itself (5378), a spell that casts itself at once on its caster (4771), and a familiar of Throne of Bhaal with an old marker and a script name that leads to its own file (5786) | the program ends | keep, a limit for the depth would be a difference |
| 103 | A creature file with a page for innate spells, whose effect teaches one while it is loaded, loses the slot of the taught one (`CREImporter.cpp:754`, which stops a debug build) | the spell is known but not memorized for good | keep |

### Unsure results of the opcodes from 0xe7 on

Numbers in brackets are lines of `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`. They were only read. Blood does what C++ does until the user decides otherwise.

| No. | What C++ and Blood do | Why it is unsure | Recommended |
|---|---|---|---|
| 104 | Outside of IWD2 the count of the songs looks for a book that does not exist, so old songs stay in the list (7055) | the comment says that they are removed. The last one wins, so only the list grows | keep |
| 105 | A repeating effect ends if any other one in the list ends earlier, also one with another file (7426) | the comment says "a similar one". Two different ones cannot run together | keep |
| 106 | A contingency for a trigger waits half a second between two casts at the same target (6666) | the comment says half a round | keep |
| 107 | ForceSurge sets the value 1 and takes its second parameter as the kind of the change (7599) | the two look swapped, but the kinds 0 and 1 both give 1 | keep |
| 108 | The inner effect of a curse gets the roll of the outer one (7644) | the comment says "a new chance to roll percents" | keep |
| 109 | The weather 3 has the bits of rain and snow, so it snows (8070) | the comment calls it fog | keep |
| 110 | TeleportToTarget jumps to somebody whose allegiance is exactly that of an enemy (7538) | an enemy with this effect jumps to its own side | keep |
| 111 | AlterAnimation of the enhanced editions without a range changes nothing (8589) | 0 could mean no limit | keep |
| 112 | The delay of a static charge is 10 ticks for each unit in `IsVariable`, in 16 bits (8486) | the unit is not explained, and from 6554 on it wraps | keep |
| 113 | Without a victim a static charge tells that it dissipates, but it stays and loses one charge (8501) | the text says that it is over | keep |
| 114 | A static charge draws one neighbour and then asks whether it is an enemy, so among friends it mostly strikes nobody (`Map.cpp:3480`) | "random enemy seen" sounds like a draw among enemies | keep |
| 115 | The bit of an eye goes into the base and stays when the effect ends without being used (8533) | the opcodes of the Icewind Dales do the same (`IWDOpcodes.cpp:1253`) | keep, look at it again in stage 5 |
| 116 | SlowPoison also changes poison that has ended or still waits (8361) | with D1086 only the frequency changes, so nothing wraps any more | keep |
| 117 | Sequencer:Activate takes the first stored sequencer, whichever was meant, and in C++ the owner forgets the spell that he was casting (7213 to 7224) | a second sequencer waits for the next time. 6704 and 7122 give the name of the spell back, so Blood does it here too, with D1172 | keep |
| 118 | MassRaiseDead also moves living members from other areas to its place (7885, 951) | raising could leave the living where they are | keep |
| 119 | A time stop without an end has a duration below the time of the game, which wraps, so it lasts very long (6451) | no file is known that does it | keep |
| 120 | A contingency casts with the power of its effect as the level, and a sequencer with the level of the caster (6698, 7220) | the power is the level of the spell, so a fire shield of a high mage casts like a low one. Another call that stands there as a comment does the same | keep, compare with the original game |
| 121 | FloatText of the kind 2 never speaks alone, as it needs the bit that one of the kind 1 sets (8420) | the kind 2 could be meant to speak by itself | keep |
| 122 | SlowPoison leaves the kinds 6 (snake bite) and 8 (envenomed blade) as they are (8368). Both do nothing by the frequency: they hold the target or take constitution in each refresh, and do no damage (1994, 2008). A poison of the kind 7 with the time 0 and one of the kind 3 with the amount 0 hurt in each refresh, whatever their frequency is | the decision of the user says "weaker" for all poison | keep |
| 123 | AlterAnimation always adds a projectile, also for the number 0 (8594) | the comment calls it optional | keep |
| 124 | State:Set with the number 64 sets the luck of the damage to 255 in all games, also where this number is no state (8347) | the number is that of a state of IWD2 | keep |
| 125 | Giving back spells for a spell trap gives back one spell, of at most the level that it has taken (7235) | the comment says "recall spells" | keep |
| 126 | A concealment of n percent misses in n - 1 of 100 blows, and 100 percent still hits with a roll of 100 (`Actor.cpp:7541`) | the roll from 1 to 100 is compared with "less than" | keep, the committed fights have it |
| 127 | CriticalHitModifier uses its second parameter both for "only with this weapon" and as the kind of the change, so a bonus for one weapon sets the stat and does not add to it (7855, `Actor.cpp:3449`) | the same number has two meanings | keep |
| 128 | SevenEyes shifts its bit by a number of the file without a limit (8534): from 7 on it is the bit of no eye, and from 32 on the result is not defined. Blood sets nothing from 28 on | no file of a game has such a number | keep |
| 129 | A name with a space at either end never matches in Usability:ItemUsability, as the name is trimmed and the text is not (8180, `Actor.cpp:325`). Blood trims neither, so it matches | not meant, and nobody can see why a thing is refused | keep as in Blood |
| 130 | A cast on a trigger that is refused within half a second clears its marker (6662 to 6666), so the next trigger casts again inside the same half second. Only the conditions 16 to 18 keep the marker (D1071) | the comment wants to keep two mages with fire shields from killing each other at once | keep |
| 131 | A contingency that answers a hit is used up also if all its spells fail for their range (6683 to 6710) | the spells are lost without a cast | keep, compare with the original game |
| 132 | An image of the kind Mislead whose source has no class script gets the name `Nonem`, as `GetScript` gives "None" for it (6858). No such script exists, so it has none (seen in the vectors) | not meant, but nobody can see it | keep |
| 133 | The armor class of an image is 0 and its bonuses, as only the importer of creatures sets the natural one (`Actor.cpp:10707`, `CREImporter.cpp:941`; seen in the vectors). So in BG2 an image is hard to hit, and in IWD2 easy | the image should have that of its source. Mirror images and the older copies of Blood have it too | keep |
| 134 | SlowPoison also slows a wound of IWD2 (8361, `IWDOpcodes.cpp:2383`) | the decision of the user (D1086) spoke of poison, and it is used for wounds in the same sense: one point every n seconds gets 8 times as many seconds, and its end stays. The kinds 0 and 1 stay as in C++ | keep |
| 135 | StaticCharge uses up a charge also if no enemy is near or there is no area (8489 to 8503). The last one then waits once more with 0 charges and ends without a strike. Its delay is ten times a number in 16 bits, so it wraps from 6554 on (8486) | the text says that the charge dissipates, and no file has such a delay | keep |
| 136 | RemoveEffectsByResource adds its second parameter to a byte (8208, `EffectQueue.cpp:1476`), so 244 to 255 mean a real timing and not one of the three kinds | no file of a game has such a number | keep |
| 137 | If the spell of a contingency or a fire shield refreshes its caster, all effects behind it in the list work twice in this refresh: in the nested one, and when the loop outside goes on (`EffectQueue.cpp`, ApplyAllEffects). Blood has the same order, and D1093 is only about the entry itself | a bonus counts double until the next refresh. To stop the outer loop would change every nested refresh | keep |
| 138 | Who looks for tracks once sees the marks until he leaves the area. `SetTracker` (`GameControl.cpp:94`) has one caller, only the drawing takes the tracker back (572), and the end of Reveal:Tracks does not. In Blood `control.tracker` stays too | the effect has a duration | keep |
| 139 | With two weapons a bonus to critical hits for a kind of weapon (D1180) is that of the hand of the blow before, as the stat comes from the last refresh (`Actor.cpp:7456`, 7558). So a bonus for the left weapon never counts with two attacks a round | D1180 says that the bonus works again with its weapon, which holds from the next refresh on. Nothing but tests calls `perform_attack` before WS-13 | keep, look at it again in WS-13 |
| 140 | No test has a projectile that is removed by its spell for a hit, or by the spell with its own name (`projectile.blood`, `payload` and `apply_default`). The wrong versions `k03` and `k04` survived | by reading the code is right | a test, task 2.4.16 |
| 141 | `update_children` (`explosion.blood`) takes over an end that no child can cause | the call does nothing | the call can go, task 2.4.16 |
| 142 | CutScene2 sets the cutscene mode also if the game has no action StartCutScene, and then nothing ends it. No such game is known, and `action.ids` of BG1 and BG2 is not in the repository | C++ runs the script without the name | look into the four files when they are there (stage 7), task 2.4.16 |
| 143 | Two repetitions (`ApplyEffectRepeat`) with ProjectImage inside on the same master: the image gets the one that is not working, and goes on making images itself, so their number grows with time. In C++ already one has no end (D1094) | read, not run. No such file is known | keep |

## A handler that gives its effect a new timing

Done in stage 2, slice 1 (T748, T749): the queue marks an effect that it ended itself for its time (`is_over`), and only such an effect takes a live timing back. This is how it was:

`apply_effect` (`blood/fx/queue.blood`) writes an effect back to its list before the handler runs, so that a nested refresh does not run an ending effect twice. `EffectList.put_back` keeps an effect ended once it has ended in the list. So an effect whose time is over in this refresh stays ended, also if its handler sets a live timing.

In C++ the handler has the effect itself, and its timing counts: the effect lives on (`EffectQueue.cpp:1217` and after). Handlers that set their own timing are for example `power_word_stun_iwd2` (`FXOpcodes.cpp:2389`), `fx_kill_creature_type` (2589), `MaybeTransformTo` (3706), the maze (6085), `fx_cloak_of_fear` (`IWDOpcodes.cpp:1217`) and `fx_call_lightning` (3084).

The test uses the stun with the second parameter 2 and the timing 7. The handler then runs for the first time in the refresh in which the time is over, and gives the effect a rolled end. In C++ the target stays stunned until that end. In Blood it is free after one refresh.

Right: if `apply_effect` itself ended the effect and the handler gave it a live timing, that timing goes back to the list. An effect that somebody else ended during the handler stays ended. The plan is in `design.md`, "Stage 2", slice 1.

## Left from the second review of stage 1

All are done, the last two in stage 3. Finding 8 was number 28 of the open points: the place of a moved target is that of C++ now (T801). Details are in `.e2e-first/ws-12-effects/review-stage1-2.md`.

| Finding | What to do | When |
|---|---|---|
| 1 | Somebody who joins the party during a loop over the kinds 5 to 7 is passed over in C++, but not in Blood: `is_here` in `queue.blood` also asks `is_kept`, with a case in T737 | stage 2, slice 2 (T774), as the cure of a petrified one joins the party in IWD2 |
| 6 | A test with a real refresh inside of the handler of an effect that ends by its time | stage 2, slice 1 (T749) |
| 7 | `kit != 0 &&` in `learning.blood` is always true there and can go | stage 2, slice 1 |
| 8 (`u11`) | A test that the place of the target is taken after the effects for the caster | stage 3, slice 4 (T801) |
| 9 (`u15`) | A test that the old spell states do not count when a thing is put on | stage 2, slice 1 (T773) |
| `s5` of round 1 | A test that the refresh compares with the stats before the thing | stage 2, slice 1 (T773), with ConstitutionModifier |
| | The committed `learned spells` hold the result of C++: vectors for Spell:Learn need the undo of D1152 | stage 3, slice 5 (T795) |

## Left from the second review of stage 2

All are done in stage 3. They were gaps in tests. Details are in `.e2e-first/ws-12-effects/review-stage2-2.md`.

| Finding | What to do | When |
|---|---|---|
| 1 | A test with two waiting effects that do not stack, whose handler refreshes the target | stage 3, slice 1 (T799) |
| 2 | In the test of D1161 the base number of attacks is taken from the old weapon, so a wrong one would not show | stage 3, slice 1 (T799) |
| 3 | A case for a delayed magic weapon for two hands that a shield refuses | stage 3, slice 1 (T799) |
| `c08` of round 2 | A test that of two equal poisons or diseases the last one works and not the first (D1025, D1026). The wrong version survived | stage 3, slice 1 (T799) |

## Left from the second review of stage 3

All are gaps in tests, and by reading the code is right. Details are in `.e2e-first/ws-12-effects/review-stage3-2.md`.

| Finding | What to do | When |
|---|---|---|
| 3 (`f13`) | In BG2 somebody puts on arrows and then a dagger: the type of the arrows does not count (D1170). Their mark stays, and only the question for IWD2 keeps them out | done in stage 4, slice 1 |
| 4 (`f14`) | FamiliarMarker with a caster in the party and another member as the summoner: the caster is the owner (D1067) | done in stage 4, slice 1 |
| 5 (`f15`) | Bounce:SpellDec and Protection:SpellDec that reach 0: their end with the sound, and the spell that gives the protection from itself | done in stage 4, slice 1 |
| 6 (`f06`) | A dimension door for somebody without an area does not change their place (D1068) | done in stage 4, slice 1 |
