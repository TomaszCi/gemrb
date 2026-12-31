# WS-12 Effects and opcodes

## Why

The world of Blood refreshes its actors, fights, casts and wears things, but no effect does anything: the service `Effects` of `gemrb.world` has only the layer `Effects.Off`.
WS-13 (scripts), WS-15 (GUI scripts) and WS-16 (main loop) need spells and magic items that work. The plan of the workstream is `migration/blood/ws-12-effects.md`.

## What Changes

- `gemrb.fx` gets the effect queue and the opcodes as plain functions. They take `mut World` and an id, and name the services they need, also `Effects` itself.
- `gemrb.world` gets the names of all opcodes (an enum, filled by name from `effects.ids`), a number for each effect in a list, and the questions and removals of `EffectList` that are missing.
- `gemrb.formats` gets the reader for the lists of texts of PST (`SrcMgr.*`).
- Seven stages, one after the other: the queue; `FXOpcodes.cpp` in three parts; `IWDOpcodes.cpp`; `PSTOpcodes.cpp` with what WS-11 left; the ticks with effects and the tests with game files.
- Only stage 1 is planned in slices, and only its requirements are in the specs of this change. Each later stage adds its own before its tests.

## Known differences from C++

The C++ engine keeps these defects. Blood has the correct result, and each number gets its row in `blood/AGENTS.md` together with its section or test, not before (T625 refuses a row without one).
Lines are those of `gemrb/core/EffectQueue.cpp` if no file is named.

Stage 1, found by reading all of `Effect.*`, `EffectQueue.*`, `EffectMgr.h` and `SrcMgr.*`. "Run" says whether C++ can show its result.

| Id | C++ behaviour | Blood behaviour | Run |
|---|---|---|---|
| D1004 | taking back a permanent change uses `0xffffffff - p`, which is `-p - 1`: undoing +3 takes 4 away (1467) | it takes back `p` | yes. Committed lines have this result, the tests undo it |
| D1005 | a saving throw halves the first parameter without a sign, so half of -10 is 2147483643 (1064, 1071, 1075) | half of -10 is -5 | yes |
| D1006 | of two effects in a list that must not stack, each sees the other, so neither works (1251) | the first one works. A new one waits as long as there is any | yes |
| D1007 | the text of an effect that does not work because of D1006's rule is shown, with its sound, in each refresh (1244) | the text comes when the effect starts to work | yes |
| D1008 | a protection from a text is compared with the first parameter of the effect and not with the text, and a parameter of 0 fits any protection (1245) | the text that would be shown is compared | yes |
| D1009 | the effects that start again after loading start again in each refresh: they are resisted again, a delayed one never comes, one with a delay and a length gets a length far too long (437, 1145) | they only get `first_apply`. Resistances, hostility and durations are done once | yes |
| D1010 | a creature summoned by an effect with a delay practically never vanishes, as the end is taken for a length (397) | it vanishes when the effect ends | yes |
| D1011 | in PST a summoned creature vanishes 15 times too early, as its time in seconds is counted as ticks (397, 1187) | it vanishes at the right time | yes |
| D1012 | removing "only the first spell" a second time before the next clean up finds the spell that has ended already, and removes nothing (1661) | effects that have ended are passed over | yes |
| D1013 | a dispel at the same level works in 49 of 100 cases, and the comment says 50 (1730) | 50 of 100. A 1 always fails and a 100 always works, as before | yes |
| D1014 | the evasion of `splprot.2da` asks for the saving throw against polymorph, that is will, where the comment says reflex (2464) | reflex | yes |
| D1015 | the weights of a list of texts are shifted by one: the first text comes for only one number, and the end of the list ends the program. Weights whose sum is the length of the list are ignored (`SrcMgr.cpp:47`) | each text has its own weight. An empty list, or weights of 0, give no text | in part |
| D1016 | these end the program or read outside of a list: an opcode of 512 or more in a list (437, 696, 715, 1451, 2340, 2360), a timing that does not exist (1226), an effect without a target that must not stack (1251), no caster, no target or no area for the target kinds (494 to 640), somebody who leaves during the loop over an area or the party, an unsummon effect where `effects.ids` does not have it (396), a stat outside of the list, a target without an area or a row that names itself in `splprot.2da` (2418, 2426, 2450, 2504) | the effect ends or nobody is met. The loops take their ids before they start and skip who is gone | no |
| D1017 | a very long duration wraps in 32 bits, so the effect ends at once (`Effect.cpp:183`, 1194) | it stays at the highest number | yes |
| D1018 | the malus of a sneak attack without a spell of its own, which the victim shall have according to the comment, hits the attacker (`Actor.cpp:9701` to 9709) | the victim has it | no |
| D1019 | a row of `splprot.2da` for the moral alignment compares the whole true neutral alignment of nobody (0x22) with the part for good and evil of the target (2425), so without a person as owner the target never has the same | nobody counts as neutral, so a neutral target has the same | yes |
| D1145 | "half damage after a failed save" and improved evasion also halve if the effect has no saving throw (1070 to 1077) | they halve only after a saving throw that failed | yes |
| D1146 | with "only the first spell" an effect without a source does not stop the search, so the next spell ends too (1666, 1681) | such an effect is a spell of its own | yes |
| D1147 | a sequencer of BG2 that is resisted tells "magic resisted", but it works (989, 1109) | it works without the text | yes |
| D1148 | an effect whose number has no name in `effects.ids` ends the program when it is resisted or saved against, as the log writes a null name (755, 759, 990, 1067) | it is resisted like any other | it ends C++ |
| D1149 | the effects of a thing that somebody puts on count twice until his next refresh, as `Actor::AddEffects` applies them and then refreshes without a reset (`Actor.cpp:2702` to 2718) | they count once | yes |
| D1150 | an effect that casts a spell when somebody has a thing is still alive while it casts, so a spell that refreshes him makes it cast again without an end (`FXOpcodes.cpp:5469` to 5471, 1255) | it has ended before it casts | it ends C++ |
| D1151 | a school above 26 shifts the bit of the kit by 32 or more, which gives the bonus of another school (`Actor.cpp:617`) | such a school has no specialists, also in the saving throws of IWD2 and when a spell is learned | undefined |
| D1152 | a specialist learns the spells of his own school worse and all others better: the 15 is added to a roll that fails if it is too high (`Actor.cpp:6458` to 6467) | his own school is 15 easier, all others are 15 harder | yes |

Reserved for the later stages. They come from the surveys and were only read. The planner of the stage confirms each one, its test coder shows it in a run, and one that proves wrong is dropped with a line here.
Numbers without a description are free.

| Stage | Numbers | Used so far | Where they are described |
|---|---|---|---|
| 1 | D1004 to D1019 | to D1019 | above |
| 2 | D1020 to D1044 | to D1035 | `design.md`, "Stage 2" |
| 3 | D1045 to D1069 | to D1056 | `design.md`, "Stage 3" |
| 4 | D1070 to D1094 | to D1090 | `design.md`, "Stage 4" |
| 5 | D1095 to D1114 | to D1102 | `design.md`, "Stage 5" |
| 6 | D1115 to D1134 | to D1123 | `design.md`, "Stage 6" |
| 7 | D1135 to D1144 | none | |
| 1, more | from D1145 | to D1152 | above |

## Out of scope

- A live layer of `Effects`. Effects, scripts and GUI scripts need each other in a circle, which Blood refuses, so WS-16 ties them in one place.
- GameScript (WS-13) and Python (WS-15). Opcodes use `Scripts` and `GuiRules` through their services.
- Changes of the C++ engine, except for tests and vectors.
- Icewind Dale, Icewind Dale II and Planescape: Torment are ported, not verified with game data.

## Decisions

The user switched to the mode `auto` on 2026-12-31: there is no stop after the plan, and in doubt the recommended option is taken and written here.

- **Order of the stages:** as the user gave it. No helper of the opcodes forces a boundary to move.
- **Moved to an earlier stage:** what WS-11 left goes to the stage in which its opcode exists, and not to stage 6: `modal.blood` to stage 2, `actor_loader.blood` to stage 3, `death.blood` and `stats.blood` to stage 4. Stage 6 only checks that nothing is left.
- **Helpers before IWD:** summoning, the lists from 2DA files, `HandleFxBonus`, the setters for spell states and for projectile immunity come with their first user in the base plugin (stages 2 to 4).
- **Level drain** (`FXOpcodes.cpp:6229`), stage 3: it makes hitting harder in all games. Both the lost change and the sign are corrected (D1056). In the second edition a hit is roll + defense > tohit, so a lower number is
  better there, and C++ lowers it. Saving throws and skills get penalties in the same function, so a bonus cannot be meant. The recommended option was taken for the user. It can be taken back in stage 3.
- **Concealment** (`FXOpcodes.cpp:8081`, `Actor.cpp:7540`, copied in `attack.blood:326`), stage 4, one number for both places (D1077): the value is a percentage from 0 to 100, not a mask with `0x64`. Stage 4 has the opcode that writes the stat first.
- **Opcodes:** an enum with all 513 names and a `match`, not a table of functions. The number of an opcode belongs to the game and the name to the handler: 117 of 415 numbers have different names in different games.
- **Opcodes that are not ported yet** stay in the list and change nothing. A `shortcut:` marks the one arm for them, and stage 6 removes it.
- **Effects are values:** a handler gets a copy with a number, and the queue writes it back. Before a nested call that could reach the same effect, the handler writes back itself and takes the effect again after it.
- **Proof of the pattern:** `ApplyEffectItem` (`FXOpcodes.cpp:5466`), as it casts a spell through the service while the queue runs. `FatigueModifier` (3424) and `Protection:Creature` (3556) come with the queue: one gives
  `Permanent` and can be taken back, the other stays. Without them neither the timing nor `undo_spell` could be compared with C++.
- **Where the tests are:** in `blood/world`, with `gemrb.fx` in its `test_deps`, and the sections in `world.txt` and `known_differences_world.txt`. The fixtures of the world, T625 and T626 then work as they are.
- **Numbers of stage 1:** requirements R329 to R338, scenarios T726 to T747, differences D1004 to D1019 and D1145 to D1152.
- **Findings 5 and 6 of stage 12 of WS-11** (tests for D989, D991 and D994) are done in stage 3, before the first opcode that casts for a wild mage, as D994 changes the random draws.
- **SlowPoison** (`FXOpcodes.cpp:8385`, D1086), stage 4, decided by the user on 2026-12-31: it makes poison weaker, with less damage in the same time.
- **Short rest** (`migration/blood/ws-11-world.md`), stage 4, decided by the user on 2026-12-31: the lowest level comes back first, and wizard before priest.
- **Unsure results of the queue**, decided by the user on 2026-12-31, with the numbers of `migration/blood/ws-12-effects.md`: 8, 13 and 17 are corrected in Blood (D1145 to D1147, tests T745 to T747, together with slice 3).
  7 stays as in C++: antimagic also skips immunity, magic resistance and saving throws. 14 stays too: a dispel rolls for each effect. 5 stays as well: any value in `IsVariable` adds the caster level to the dice, also for damage.
- **Findings of the review, round 1:** the table at the end of `.e2e-first/ws-12-effects/review-stage1-1.md` says what happens with each one.

## Open points for the user

1. BG1 and BG2 are not in this container (`/game` is absent). Stage 7 needs both: the recipe `blood-dev-box-game` mounts one folder, and `migration/blood/README.md` says that BG2 is not mounted yet.
