# Review 1 of stage 1, first part (slices 1 to 3: list, resistances, queue), `ws-12-effects`

State: the diff `316d82264..62b44ace9` of `blood` is read. Nothing was built or run: all findings come from reading the code, the C++ sources, the generator and the committed vectors.
Slice 4 (services) is not part of this. The wrong versions wait for it.

Blood files without a folder are below `blood/world/`. `EQ` is `gemrb/core/EffectQueue.cpp`.

## Findings

### 1. `test`, medium: no test sees how `apply_all` walks through a list that changes

- `blood/fx/queue.blood:164` to `182`, C++ `EQ:436`. T744 (`effects_tests.blood:754`) has a copy of the loop in the test and never calls `apply_all`. No handler of slice 3 changes the list, so T735 and T736 do not reach it either.
- A loop with `next += 1`, or one that takes its length before it starts, passes all tests of slices 1 to 3. T743 of slice 4 is planned with effects that come at the end only.
- Case: the list `[A, B]`, and the handler of `A` adds `N` in front, as `Inserted` does from stage 2 on. With `next += 1`, `A` works twice in one refresh and its stat is counted twice.
- Right: a test through `World.refresh_effects`, whose handler changes the list of the same actor through the service: one effect in front, one at the end, and one behind it that ends. T743 can get these cases, or a test with a layer of its own.

### 2. `impl`, low: `apply_all` passes over an effect if a nested call shortens the list

- `queue.blood:179` and `180`: if the effect has left the list, `next` stays. That is only right if nothing before it has left or joined.
- Case: `[X, B, C]`, where `X` has ended. The handler of `B` ends `B` and reaches `Effects.clean_up` of the same actor. The list is `[C]`, `next` is 1, and `C` does not work in this refresh. If the handler also adds two in front, the list is `[M, N, C]`, and the walk visits `N`, which it should not.
- C++ would go on from an erased element (`EQ:436`, `446`), so there is nothing to compare with. Nothing reaches it today: only `tick.blood:67` and `84` call `clean_up`, outside of a refresh.
- Right: remember the numbers of the effects behind the current one, or say at `clean_up` in `services.blood` that no handler may call it, not even through others.

### 3. `impl`, low: the loops over an area also reach somebody who has gone to another area

- `queue.blood:258` and `313` only ask whether the actor still exists. C++ takes each one from the list of the area at that moment (`EQ:518`, `541`, `563`, `610`, `628`, `2315`), so whoever has left is not met. R335 and T737 say "an actor that leaves meanwhile is passed over".
- Case: kind 4 (all) in `ar0100` with `a` and `b`. `b` comes first, and what his effect starts moves `a` to `ar0110`. Blood still gives `a` the effect. `affect_in_range` even compares his place in `ar0110` with the center and the walls of `ar0100`. The same holds for the party (kind 3) and somebody who has just left it.
- Not reached by the three opcodes of stage 1. It needs a handler that moves others.
- The test (`effect_queue_tests.blood:378`) only has an actor who was deleted.
- Right: for the kinds with an area `actor.core.area` has to be the area still, for the party `party_slot != 0`. Test with an actor who is in the list of the loop and moves.

### 4. `impl`, low: during the handler the list still has the old timing

- `queue.blood:149` and `177`: the timing that `apply_effect` changes is written back only after the handler. In C++ the handler works on the entry of the list itself (`EQ:1217`, `1255`).
- Case: an effect with the end 1000 at the time 1000, whose handler takes off a thing. `inventory.blood:527` refreshes the same actor (C++ `Inventory.cpp:207`). In C++ the inner refresh finds the timing 11 and passes over it. In Blood it finds 0x1000 with an end that is over, and the handler runs a second time, for example for a second thing of the same name.
- Rule 2 under "Data model" in `design.md` leaves this to each handler. It is easy to forget, and the queue can do it for all.
- Right: `apply_all` or `apply_effect` writes the effect back before `dispatch` if it is in the list. If it stays with the handlers, rule 2 should name the timing as the reason.

### 5. `test`, low: the order of the actors in `add_effect` is not visible

- `queue.blood:256`, C++ `EQ:517`: the last actor comes first. In T737 no effect draws random numbers, and the texts of all actors are the same (`$1 - `), so the loop can run in any order. Wrong version `q8` should survive.
- It counts as soon as an effect draws for each target: dice, the d20 of the magic resistance in IWD2, or opcodes with a roll.
- Right: one case with an effect that has dice, kind 4 or 3, and the parameter 1 of each actor. This needs a new section, or a Blood test with the rolls from a copy of the random numbers.

### 6. `test`, low: that a familiar is known by his base is not visible

- `queue.blood:261`, C++ `EQ:629` (`GetBase`). `put_stats` sets the base and the value of now together, and so does `Put` of the generator. Wrong version `q10` should survive.
- Case: a charmed familiar has another allegiance for now. C++ still leaves him out of kind 5.
- Right: a familiar whose value of now is `EA_ENEMY`, and somebody else whose value of now is `EA_FAMILIAR`.

### 7. `test`, low: the kinds 3, 6 and 7 of somebody who is gone accept any result

- `effect_queue_tests.blood:401` to `409`: for these three the test only leaves out the check. So "nobody", "all" or only the second member pass as well.
- By `EQ:489` and the rules of D1016, a missing owner or target makes kinds 6 and 7 the party, so exactly the first two people have it, and nobody else.
- Right: ask for that.

### 8. `spec`, low: a school above 26 is a difference without a number, and IWD2 keeps the defect

- `combat.blood:780` gives no bonus for these schools. C++ shifts by 32 and more (`Actor.cpp:617`), which is undefined and gives the bonus of another school on this machine, as the comment of the test says (`resistances_tests.blood:306`). There is no D number and no row in `blood/AGENTS.md`, against the part Oracle of `stage.md`.
- `combat.blood:879`, from WS-11, has `(school + 5) & 31` for the same shift in the saving throws of IWD2, so it copies the defect. Case: a mage of IWD2 with the bit 1 of `IE_KIT` and an effect of the school 28 gets +2.
- Right: one number for both, and `combat.blood:879` with the same limit.

### 9. `spec`, low: "fits nobody" turns around in a row that negates

- `blood/fx/targets.blood:75`, D1016. A row of the kind 0x104 (not one of two rows) over a count of summoned creatures is true for a target without an area, as the inner row is false. The same holds for a stat of 256 or more, and for rows that name each other: with the limit of 8 steps the answer depends on how many of them negate.
- The row in `blood/AGENTS.md` says "such a row fits nobody". The test (`resistances_tests.blood:541`) only asks that it ends.
- C++ ends in all of these cases, and no `splprot.2da` of the repository has them. Right: a sentence that this is about the row itself, and an expected value in the test.

### 10. `spec`, low: what happens to an effect that waits is not said

- `queue.blood:136` to `144`. An effect that must not stack waits, but its time goes on, and it can end without ever having worked or told its text. This is C++ (`EQ:1215`, `1251`), and D1006 only says that it waits.
- Two effects without a source also count as the same source, as the empty names are equal, in both engines.
- Right: a sentence in the row of D1006, and two cases in the test: the second one ends before the first, and two effects without a source.

### 11. `test`, low: a chance from a stat that does not exist is not tested

- `blood/fx/resistances.blood:40`, C++ `EQ:1154` and `Actor.cpp:453`: 256 and more gives 0, so only the random value 0 works. T731 and T735 only use `IE_STR`. The code is right.
- Right: one effect with 100 as the lowest and 256 as the highest chance.

## Do the tests undo or filter too much?

- **D1147 in T732: no.** The text of a second call is added only if a sequencer goes on, and the line then has to be that of C++. T747 shows that Blood itself says nothing.
- **D1145 in T733: no.** The halves are made by the rule of C++, only without a saving throw. T745 shows what Blood does.
- **D1146 in T728: no.** It asks again only after an effect without a source ended alone. T746 has the single call.
- **D1013 in T728: no.** Only a roll that equals the chance is undone, and the test asks first that Blood ended it.
- **D1016 in T737** (`known`): Blood has to reach nobody in these cases, and more than 10 of them have to come.
- **D1009:** `first_apply` is asked for in the cases that wait, so a queue that forgets it fails there.
- **The numbers at the end of `effect_queue_tests.blood`** keep a section from losing its cases.
- **D1018** is only tested through `World.cause`. The caller, `combat.blood:707`, gives the victim as the target, which I read.

## Compared with C++ by reading, without a finding

- `apply_effect`: order of the checks, the first application, hostility, `prepare` with all timings in both kinds of games, `triggered`, the last refresh of an effect that ends, what each result does to the timing. An unknown opcode aborts and stays in the list, as in C++.
- `add_effect`: caster, source, level, containers, all kinds of targets, places that are set already, `Target` after kind 4. An area as the owner has itself as its area in both. `add_all`, `affect_in_range`.
- `resist`, `is_out_of_level`, `resists_magic`, `saves` with evasion, `opcode_immunity`, `specialist_bonus` up to the school 26.
- `is_targeted` with all kinds of rows, `compares`, `relation`, `count_summons`.
- All of the new functions of `EffectList`, `dispel`, `dispels`, `read_text_list`, `random_text`, `effect_rules`, `fatigue` with all kinds of changes.
- The corrections with 0: half of 0 (D1005), a length of 0 (D1017), the text 0 and a protection of 0 (D1008), weights of 0 (D1015), a rest of 0 seconds (D1010, one tick).
- The six places with `made_effect`: target, chance, timing and place are those of C++. The other places that build an effect by hand set them too: `rest.blood:640`, `casting.blood:570`, `items.blood:349` and `413`, `spells.blood:523`, `attack.blood:417`.
- Views: none is used after a call of a service.

## Wrong versions

30 for slices 1 to 3, not run: `/tmp/claude-1000/s/155001076691/scratchpad/mutants-stage1-a.txt`. Each old text occurs once in its file at `62b44ace9`, and each name of a first test exists there. 10 are left for slice 4.
By reading, `q8` and `q10` should survive (findings 5 and 6). The walk of finding 1 is not in the list: it is worth a try only after its test exists.

## Not checked

- Slice 4, and all that goes through the live service: apart from D1018, the corrections were followed only to the functions of the queue, not through `Effects.apply` of a game.
- The 513 names and flags one by one. T726 compares them with the sources of C++.
- `World.saving_throw`, `attacked_by`, `matches_ids`, `class_level`, `any_caster_level` and `xp_level` themselves, which are from WS-11.
- Whether the sound of a text of `efftext.2da` plays. `Message` has no field for it, and the host is WS-16.
- Whether the vectors reach a wall between the center and an actor in `affect_in_range`. The area has walls there, and `q13` tries the kind of line.
- Rules without a wrong version: D1006 for effects that are in the list, D1007 to D1009, D1012, D1014, D1016 to D1019, D1145 to D1148 (all have a test of their own), antimagic, magic resistance of worn effects and of one's own spells, druids against fire, what a saved game keeps, the order of an effect, the last row of `efftext.2da`, the unknown timing.

## Verdict

Not clean yet: 11 findings, one medium and ten low. No difference from C++ was found that the three opcodes of stage 1 can show. 2, 3 and 4 are for the opcodes of the next stages, and are cheapest to correct now.
