# Review 1 of stage 2 (slices 1 to 4: stats, states, harm, things), `ws-12-effects`

State: the diff `62dc8e43c..5469f001e` of `blood/fx`, `blood/world` and `blood/e2e/WorldVectorsOpcodes.h` is read against `FXOpcodes.cpp` 862 to 3761 and `EffectQueue.cpp`.
Slice 4 (things) is the diff `5469f001e..2ed23571e`, read against `FXOpcodes.cpp`, `EffectQueue.cpp`, `Interface.cpp` (SummonCreature), `Inventory.cpp` and `Actor.cpp`.
Nothing was built or run: all findings come from reading. Already decided: finding 1 becomes D1158, and the color order of a weapon's glow (`Item.cpp:238`) becomes D1159.

Blood files without a folder are below `blood/fx/`, tests below `blood/world/`. `FX` is `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`, `EQ` is `gemrb/core/EffectQueue.cpp`.

## Where a nested refresh comes from

Only the inventory refreshes the target inside of a handler (`inventory.blood:527`, `534`, C++ `Inventory.cpp:207` and `RemoveSlotEffects`).
`World.damage`, `die`, the reactions to stats and `undo_spell` do not. In slices 1 to 3 only `berserk` (`equip_best_weapon`) and `dispel` (`take_item`) reach one today.
In slice 4 these are `create_magic_item`, `remove_item` and `remove_curse`. Taking a thing off refreshes only if it has equipping effects, but putting a weapon on always refreshes (`Actor.cpp:2717`).
An effect that is added directly (timings 0, 1, 9) is in no list while its handler works, so a nested refresh does not meet it. Only one that waited in the list runs again.
The other calls of `keep` are precautions, but for `end_older_cast`, where `undo_spell` reads the list.

## Findings

### 1. `impl`, medium: a dispelling with a delay that takes a magic weapon dispels twice

- `harm.blood`, `dispel`: `take_item` and then the `match kind & 3`. C++ FX:2645 to 2683, `Inventory.cpp:352`.
- With the timing 4 the effect is written back as `PERMANENT` before its handler. `take_item` empties the slot and refreshes the target if the weapon has equipping effects, or if another weapon comes into the hand.
  This refresh runs the same dispelling again. The slot is empty, so it goes on to the effects, and then the outer one dispels as well.
- For a player: each effect of the target gets two rolls. A dispeller of the same level ends 75% of them and not 50%, and all later random numbers move. With the timing 7 the entry is over, so nothing happens twice.
- C++ does the same, so this is a defect of the kind of D1150 without a number. The vectors have such cases (timing 4, `wsword` has an equipping effect), so they hold the double roll in place.
- Right: a number (D1158 is free) and, as `apply_effect_item` does, end the effect and `keep` it before `take_item`. The cases then leave the vectors for a known difference. Or an open point that says "keep".

### 2. `test`, medium: the test of the berserk does not see the write-back that it is there for

- `opcode_harm_tests.blood:520`, for `states.blood`, `berserk` (`first_apply = 0` and `keep` before `equip_best_weapon`). C++ FX:1086.
- It uses the timing 7. The queue has ended the entry when the handler runs, and a nested refresh passes over it, with or without the write-back.
- The timing 4 alone is not enough: nothing is in use at the start, and when the refresh of the new weapon comes, its number is set already, so `equip_weapon_slot` returns at once. The same holds for the vectors "opcodes of states".
- The write-back matters if the weapon in use has equipping effects and a better one waits: `wield` takes the effects of the old one off, which refreshes while the old number still stands.
- Case: the timing 4, `w0:wsword` in use, a better weapon for melee in `w1`. Without the write-back the new one is put on twice, and its self-applied effects work twice.
- Right: this case, with the count of `EQUIPS`. Wrong version `a12` shows if it works.

### 3. `test`, low: no test has a refresh inside of the other handlers that write back

- `keep` in `stats.blood` (`roll_dice`, `strength`, `dexterity`, `end_older_cast`, `most_hit_points`), `states.blood` (`invisible`) and `harm.blood` (`poison`, `disease`, `regeneration`).
- Without `keep` all but `end_older_cast` do the same today, see above. A later stage that refreshes from a reaction would not notice a lost one.
- `end_older_cast` matters now: a charm or a blur of a spell in PST that waits in the list with a delay would end itself through `undo_spell`. The tests of D1034 only add effects directly, and these are not in the list yet.
- Right: one case with a delay in the test of D1034. For the others a sentence in `design.md` is enough. See also finding 4.

### 4. `spec`, low: a charm of a spell in PST that has a delay ends the effects of its own cast

- `stats.blood`, `end_older_cast`, C++ FX:1269 to 1276 and 2816 to 2823. D1034 says "only when it starts". An effect with a delay starts long after the others of its cast are in the list, and all of these have its source name.
- For a player: the other effects of the spell end when its charm begins. In C++ they do as well, in each refresh.
- Right: an open point, or end only what is older than the cast.

### 5. `impl`, low: in its last refresh an older charm works beside the newest one

- `states.blood`, `charm`, the lines behind "only the newest one works". C++ FX:1167.
- The older one is over, so `order_of` does not count it and does not find it: its place is behind all live ones, and `order_of < count` is false. With one live charm `count` is 1 anyway. So both work in this refresh.
- For a player: the allegiance has two reactions in one refresh (the selection, the color of the circle), and `SS_DOMINATION` or `IE_THRULLCHARM` of the older one stay for it. The older one is only visible when the kinds or the sides differ.
- C++ lets the older one work too. D1036 corrects only the newer one, and the vectors leave this refresh out ("never in the same refresh").
- Right: `.Permanent` for a charm that is over while a live one exists, or a sentence in the row of D1036.

### 6. `spec`, low: a permanent slowness on somebody with haste stays and slows him for good

- `states.blood`, `slow` returns `speed_result` = `Applied` after it has taken the haste away. C++ FX:2255 to 2271: `FX_PERMANENT`, so it only takes the haste away and is gone.
- It follows from D1035 together with the open point 38, but no text says it. The test of T757 (`opcode_states_tests.blood:509`) looks only at the base, in the first moment.
- For a player: a permanent slowness that cancelled a haste in C++ now also halves attacks and speed until it is cured.
- Also new with "stays in the list": several permanent hastes or invisibilities add up (2 to the physical speed, 4 to hit each). In C++ a second permanent haste left only its bit.
- Right: decide it and write it down with a case in T757.

### 7. `spec`, low: the rolled length of a blindness does not count for one with a delay

- `states.blood`, `blind`, C++ FX:3068 to 3086. Only the duration is written, not the timing. `stun` next to it sets `UNTIL_TIME` (FX:2389).
- With the timings 1, 4 and 9 the blindness lasts for good, although a length was rolled. With 7 it is over after one refresh.
- As in C++. D1024 is tested only with the timing 0. Right: an open point.

### 8. `spec`, low: the texts of the change are behind

- `proposal.md`: D1024, D1034 (blur), D1035 to D1038, D1040 and D1155 say "read", `blood/AGENTS.md` says "seen in the run".
- `proposal.md:127`, "Numbers of stage 2", ends with D1153 and the open point 51. The stage has D1157 and 65.
- `proposal.md:80`, "Those of stage 2 were confirmed by reading only", is not true any more.
- D1157 has no row in `blood/AGENTS.md`, no line in `BLOOD_ONLY` and no test. `log.md` plans the test for slice 4. The row and the line have to come with it.

### 9. `test`, low: gaps in the vectors of the states

- Permanent hastes, slownesses, invisibilities and blindnesses (timings 1 and 4) get the timing 9 in the vectors. The timing 1 is tested in BG2 and BG2 EE only (`opcode_states_tests.blood:462`), the timing 4 nowhere, and IWD2 and PST not at all.
- `show_own_icon` with an icon above 127 (`harm.blood`) has no case.

### 10. `impl`, medium: a delayed Item:CreateMagic of a weapon with equipping effects never ends

- `things.blood:54`, `create_magic_item`. C++ FX:3713 to 3738, `Inventory.cpp:1332` and 1360, `Actor.cpp:2717`.
- With the timing 4 the entry is `PERMANENT` in the list when the handler runs, with 3 and 5 it is live too. `keep` writes back only the parameters 3 and 4, so the entry stays live.
  `set_equipped` puts the weapon on and refreshes, this runs the same effect again, which puts the weapon on again, without an end. The program ends when its stack is full.
- C++ does the same. Its comment about the endless loop covers only weapons without effects.
- `design.md:663` ("safe, as the entry is still in the list") is wrong: that is what makes it run again.
- No test shows it: the generator gives this opcode only the timings 0, 1 and 9.
- Right: a number. End the effect and `keep` it before the slot changes, as `apply_effect_item` does (D1150), and give `fx` its own timing back before `becomes`. A test with the timing 4 and `WSWORD`, which has an equipping effect.

### 11. `impl`, medium: a delayed Item:Remove of a worn thing takes a second one (open point 70)

- `things.blood:90`, `remove_item`. It happens in C++ and in Blood.
- C++: `EQ:1213` makes the timing 4 `INSTANT_PERMANENT` in the list entry itself. The handler (FX:3746) calls `DestroyItem`, `KillSlot` empties the slot (`Inventory.cpp:344`), and `RemoveSlotEffects` (352) refreshes.
  The same entry runs again and destroys the next thing of that name. `EQ:1267` ends the entry only after the handler.
- Blood: `queue.blood:134` and 152 write `PERMANENT` into the list, 153 calls the handler. `inventory.blood:1108` (`take`), 866 (the slot is empty), 880 (`remove_slot_effects`), 534 (the refresh). `remove_item` writes nothing back before.
- Needed: the timing 4 (or 3, 5, 6), a thing in use with equipping effects (or a weapon whose place another one takes), and a second thing of the name. Each nested run takes one more while the last one refreshes. A thing in the backpack is the last.
  An empty name stands for any thing. Not with the timing 7, and not when the effect is added directly.
- For a player: this is how each timed Item:CreateMagic ends, as `becomes` gives the timing 4. With a second thing of that name, also in the backpack, both are gone, with two sounds and two messages.
- The vectors have no such case: of the 400, those with the timing 4 have one thing of the name, or things that do not refresh (worked out from the generator with its inputs). So the correction changes no vector.
- Right: a number of its own. End the effect and `keep` it before `destroy_items`. A test with `w0:wsword b0:wsword`, `w0` in use and the timing 4: one is left.

### 12. `test`, low: the new test of a percentage with a delay cannot fail

- `opcode_harm_tests.blood:539`, "T762 T763 a percentage that starts with a delay is split once", for `poison` and `disease` in `harm.blood`.
- It reads the parameters 1 and 5 after the refresh. The outer handler writes its own copy back at the end (`queue.blood:182`), so these are right also if the nested run has split a second time.
- Right: look at what the nested run leaves behind, such as the damage, the triggers or the draws. `a24` and `a26` show if it works.

### 13. `spec`, low: the text about a vanishing creature is wrong

- `design.md:664`: after `unsummon`, `apply_all` "finds no actor or one that is leaving, and stops". It does not ask for `IF_CLEANUP` (`queue.blood:165`), so the effects behind still work.
- C++ does the same (`EQ:436`), so the code is right. Right: correct the sentence.

### 14. `test`, low: gaps of slice 4

- `World.summon` with several creatures, the sides of or against the summoner, `marks` false and no target are reached by no test. Their callers come in stages 3 and 5.
- A delayed `RemoveCurse` with a name and empty slots. C++ cannot run it (D1030), Blood can.
- Another effect behind `UnsummonCreature` in the list (finding 13).
- For finding 8: D1157 now has its row, its line and its test.

## Do the tests undo or filter too much?

- **T765:** `dispelled_by_cpp` undoes only a roll that equals the chance (D1013), and asks first that Blood ended the effect. It does not hide finding 1.
- **D1023:** the wanted lines are calculated from a copy of the dice, not from Blood.
- **D1021:** the limit is calculated, but the roll comes from the line of C++, so a wrong die would show.
- **D1022:** lines with one bonus and one malus at most, without -1 and before the end have to be those of C++.
- **D1029, D1035, D1037, D1038:** the result and the flag 4 (a changed state) are left out for the timing 1. This is explained, but no other test asks that a permanent state does not report a change in each refresh.
- **The vectors** keep some lines and a hash of every 100, so what a case holds cannot be read there. This review took it from the generator.

## Compared with C++ by reading, without a finding

- `is_over` and `put_back`: an effect that is over and gets a new timing, marks that stay, copies by a handler, an effect that something else has ended. `stun` and `kill_kind` are the only handlers with a new timing.
- Slice 1: `by_timing`, `in_list`, `strength_bonus`, `ability_bonus` with ties and a best one that is over, `strength`, `dexterity`, `charisma`, `armor_class`, `attacks`, `to_hit`, saving throws, lore, luck, morale, `most_hit_points`, `spell_failure`, `alchemy`, `spell_duration`, the immunities.
- `change_armor`, `set_deflection`, `add_to_hit` and `change_to_hit` against `CombatInfo.cpp:21` to 64 and the two `HandleFxBonus`.
- Slice 2: all states and cures, the seven eyes, `join_party` and `is_kept` (T774).
- Slice 3: damage, death, `raise`, `hit_points`, `poison`, `disease`, `regeneration`, `turn`, `is_repeated`, `share_per_second`, `ticks_between`.

- Slice 4: colors, tint, flash, transparency, sparkle, sex, ids, alignment, names, portraits, scripts, experience, gold, reputation, `bonus_slots`, `slots_change`, `take_bonus`, `put_away`, `create_item_in`, `needs_free_hand`, `set_position`, `summon`, `unsummon_effect`.
- Nested calls of slice 4 that are right: `remove_curse` with a delay (the nested run frees the other things, and the one in hand is not lost), `summon` (it refreshes only the newcomer, never the target), `unsummon`, and `animation_id`, which ends itself.

## Wrong versions

28 for slices 1 to 3, not run: `.e2e-first/ws-12-effects/mutants-stage2-1-a.txt`. 12 for slice 4, not run: `.e2e-first/ws-12-effects/mutants-stage2-1-b.txt`. In both lists each old text occurs once in its file at `2ed23571e`, and each name of a first test exists there.
By reading, `a07`, `a12`, `a15`, `a24` and `a26` should survive (findings 2, 3 and 12), and `b09` (finding 10). `b10` can survive.

There is none for a dispelling that writes itself back, as the code has no such line yet (finding 1). The same holds for `remove_item` (finding 11).

Rules without a wrong version:

- `keep` in `roll_dice`, `strength`, `dexterity` and `regeneration`: nothing can notice it today
- D1020, D1023, D1025 to D1029, D1031, D1035, D1037 to D1039, D1042, D1153 to D1157
- the seven eyes, all cures but that of the invisibility, petrification in IWD2, joining the party (T774)
- damage (fists, invulnerable, the trigger), the kinds of death, raising in another area, special healing, turning
- the limits of the dice of a blindness, the dice of luck and charisma, morale, lore, spell failure, alchemy, spell duration, the immunities
- slice 4: D1041, D1044, sparkles, sex, ids, names, portraits, scripts, experience, `put_away`, the sides and the arrival of summoned creatures, `unsummon`

## Not checked

- T772 and T773.
- Whether the wrong versions compile, and which ones the tests catch.
- Findings 10 and 11 in a run of C++ or Blood.
- Finding 1 in a run of C++. It needs one case with one mark, the timing 4 and the draws counted.

## Verdict

Not clean. The rules for nested calls hold for all handlers but `dispel` (finding 1), `create_magic_item` (finding 10) and `remove_item` (finding 11). Findings 2 and 12 need better cases. The others are texts, decisions and small gaps.
