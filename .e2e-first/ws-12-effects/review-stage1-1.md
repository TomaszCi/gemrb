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

# Second part (slice 4)

State: `git diff b938822f1 4bf2afe29 -- blood` is read against C++, the spec (T739 to T743), the generator and the tests. The findings come from reading. What was run is under "Wrong versions".
`IF` is `gemrb/core/Interface.cpp`.

## Findings of slice 4

### 12. `impl`, low: ApplyEffectItem without an owner casts for the game, and not for nobody

- `blood/fx/basics.blood:41` gives `owner ?? .Game`. C++ passes the null on (FX:5470, `IF:3661`).
- Case: a projectile that hits along a line, whose caster has left the area (`projectile.blood:839` gives no owner, `Projectile.cpp:1045` and `1088`), brings ApplyEffectItem, and the target has the thing. Three results differ:
  - Spells that are thrown back: C++ has no caster, so the list works on the target (`IF:3718`, open point 26). In Blood the game is somebody, but no actor, so nobody gets it (`fx.blood:29`).
  - Effects for the caster: C++ drops them (`Spell.cpp:285`) without a draw. Blood applies them to nobody (`fx.blood:48`) and draws one number, and more for dice. All later draws move.
  - The effects have the number of the game as their caster and its place as their source (`queue.blood:219`), in C++ 0 and no place.
- Right: `apply_spell` takes an `Option<ScriptableRef>`, as `apply_queue` and `World.spell_effects` do. The opcodes of stages 2 to 5 that call `ApplySpell(…, Owner, …)` need it too. Test: ApplyEffectItem through `apply_queue` without a caster, on somebody who throws the spell back.

### 13. `impl`, low: a nested refresh reaches ApplyEffectItem again without an end

- `basics.blood:39` and `40`: the comment knows that the spell can refresh the target, but `put_back` writes the effect back alive. The inner refresh finds it, he still has the thing, and it casts again, until the stack is full.
- C++ has the same (FX:5469 to 5471: the timing changes only after the handler, `EffectQueue.cpp:1255`), so it ends the program there. That is a defect by the rules of `stage.md`, without a number.
- Case: the spell of ApplyEffectItem makes a thing and puts it on. `inventory.blood:520` refreshes him inside of the walk. Not reached by the three opcodes of stage 1, but as soon as one that equips has its handler (stage 3 or 4).
- Right: the effect goes back as ended before the cast, as it ends in any case, with a D number. A test can refresh in the layer behind ECAST, as T743 does with `CAST_CHANGES`.

### 14. `spec`, low: a level below 0 gives other effects than in C++, and no row says so

- `fx.blood:44` with `spells.blood:110`: a level below 0 counts as 0, so the first ability works. In C++ `GetHeaderIndexFromLevel` gives -1 (`Spell.cpp:64`), and `ApplySpell` then applies the effects of the spell itself (`Spell.cpp:198` to `212`), without a crash.
- D951 speaks of casts and of `ApplySpellPoint`, where C++ crashes. `ApplySpell` does not.
- Case: ApplyEffectItem with the parameter 1 of 0xffffffff and ESIMPLE: C++ gives FATIGUE 1 and MARK 8 for the party, Blood FATIGUE 2, MARK 6 and MARK 7. The script action ApplySpell can have such a level too (`Actions.cpp:6512`).
- Right: decide it. Either C++ (`ability` is `.None` below 0), or a sentence in the row of D951. T739 only has the levels 0 to 12.

### 15. `test`, low: what `add_equipping` does with the stats has no test

- `fx.blood:88` to `100`. By reading it is right for all that was asked, see below. But the tests only look after the refresh, and no thing of `make.py` depends on it.
- Case for the base stats: magic resistance 0 in the base and 100 from an effect in the list, and EHELM, whose FATIGUE 32 can be resisted. C++ resets first (`Actor.cpp:2705`), so it is never resisted (open point 27). T741 sets base and value together.
- Case for the old stats: a thing with an effect on a stat that has a reaction. The refresh has to compare with the stats before the thing (`Actor.cpp:2717`). FATIGUE has no reaction, so this can wait for the first such opcode in stage 2.

### 16. `test`, low: ApplyEffectItem without the name of a thing is not tested

- `basics.blood:37`, C++ `Inventory.cpp:309`: an empty name takes any thing, also the fist. The code is right. T743 always has RUBY.
- Right: two cases, somebody with any thing and somebody with none.

## What was asked, without a finding

- **`add_equipping`.**
  - Armor class, to-hit, spell states, bonus spells, icons and the song: C++ resets them before, Blood leaves them, except for the spell states. Both reset them all again in the refresh that follows at once (`inventory.blood:520`, the only caller), before anybody reads them.
  - The old stats: `modified` gets its old value, so `reset_stats` hands the refresh the same stats that C++ keeps in `prev`. The armor class in it is the natural one in both, as `sum_armor` comes before the copy.
  - An effect that changes a base stat: `base` is not put back, only `modified`, so the change stays, and the refresh starts from it. Its reaction runs at once and in the refresh, as in C++.
  - A nested refresh sets `previous` to nothing, like `PrevStats` in C++, and the outer one still compares with the stats before the thing.
  - Somebody who is gone, before or after `add_all`: nothing happens. Somebody who dies through a thing keeps this in his base.
- **`effect_from_file`.** `attack.blood` now gets the levels and the saving throw flags of the file in order (`normalize`), as `EFFImporter` does. It did not before. The kind of target is set after it, as in `EffectQueue.cpp:2040`. -1, 0 and the place are those of C++.
- **Protections are asked once on each way:**
  - worn things and spells: the effects on oneself by `apply_list` in `item_effects`, `begin_cast` and `spell_projectile`. The others of a thing or of a cast are not asked, as in C++ (`Actor.cpp:2708`, `Scriptable.cpp:1398`)
  - `World.cause` and `turn_undead`: all their callers are `ApplyEffect` in C++
  - projectiles: `target_of` asks for the whole list, `apply_list` again for those that are not for the target. C++ asks twice there too (`Projectile.cpp:352`, `514`). Explosions ask nobody, their children ask in `target_of`. Lines ask once
  - `apply_spell`: once for each part, also behind the success spell of a projectile
- **`begin_cast`** without effects of the spell itself: the draw and the saving throws are those of `Scriptable.cpp:1395` to `1402`. The glow comes first, then the effects on oneself, and the place is taken after them.
- **`undo_spell`**: only the first ability, only permanent effects with `SPECIAL_UNDO`, no resistances, 0 and negative numbers. `levels.blood:503` still ends the effects itself before the call, which is not needed any more, and harms nothing.
- **`apply_queue`, `apply_copy`**: all four answers, and all fields of `Actor.cpp:11669` to `11674`.
- **The walk with a nested spell**: effects at the end, in front and ended ones have cases in T743, through `World.refresh_effects`. With this the missing test of finding 1 exists for two in front and one that ends. That an effect behind leaves the list during the walk (finding 2) still has none.
- **D1004 and D1149 in the tests**: T740 replaces only the number that C++ has wrong, and asks for 12 such lines. T741 refreshes before each line, as the generator does, and a test of its own shows D1149.

For the planner of stage 5, not of this slice: in C++ `projectileImmunity.clear()` (`Actor.cpp:2677`) leaves a list of the length 0, `AddProjectileImmunity` then writes outside of it (`10506`), and `ImmuneToProjectile` always says no (`10498`). So the shield of `IWDOpcodes.cpp:2527` never works. Blood only reads the list so far. Read, not run.

### 17. `test`, low: no test sees that taking back a change cannot be resisted

- `fx.blood:78`, C++ `EffectQueue.cpp:1470` (resistance 0). `s3` survived: the effects of EUNDO0 to 5 have a chance of 100, no saving throw and cannot be resisted.
- Case: a permanent FATIGUE 3 with a saving throw or with `RESISTED`, on somebody who then gets a magic resistance of 100. Undoing has to take the 3 away.

### 18. `test`, low: the kind of target of effects from SetMeleeEffect and SetRangedEffect is not compared

- `attack.blood:497`, C++ `EffectQueue.cpp:2040`. `s8` survived: `all_effects_text` (`fights_tests.blood:473`) does not write the kind of target. The line moved in this slice.
- A player would notice it: with the kind 1 of a file, a poisoned weapon has its effect go the way of those that are not for the target (`Projectile.cpp:505`).
- Right: a Blood test that asks for the kind 2 in the projectile. The committed vectors stay.

### 19. `test`, low: that undead can resist being turned is not tested

- `modal.blood:367`, C++ `Actor.cpp:5470` (`ApplyEffect`). `s10` survived. The slice changed this caller, but "T739 what the rules cause can be resisted" only tries `World.cause`.
- Right: the same test with `turn_undead`, on somebody who is immune to the projectile 0.

# Wrong versions

40 of 40 were run with `blood/e2e/mutants.py`: 33 caught, 7 survived, 0 not run. 10 minutes (18:01 to 18:11 UTC), without the time that the run waited for the lock.
The lists are `mutants-stage1-a.txt` (30), `mutants-stage1-b.txt` (10) and `mutants-stage1-all.txt` in `/tmp/claude-1000/s/155001076691/scratchpad`, with the output in `mutants-stage1-run.log`. Each old text occurs once at `4bf2afe29`.
`mutants.py` does not write which test failed. The test named here is the one of `first`, which ran first. That it is the one that failed follows from the short time of each (3 to 21 s), and was not checked one by one.

| Version | Result | Test, or why it survived |
|---|---|---|
| l1 | caught | T744 |
| l2, l4, l6 | caught | T625 (D1011, dispel, weights) |
| l3 | caught | T728 |
| l5 | caught | T727 |
| r1 to r4 | caught | T731 |
| r5, r6 | caught | T732 |
| r7 to r10 | caught | T733 |
| t1 | caught | T734 |
| q1 | caught | T625 (D1006) |
| q2 to q6 | caught | T735 |
| q7, q8 | caught | T737 |
| q9, q11, q12, q13 | caught | T738 |
| q10, a charmed familiar | **survived** | missing test, finding 6 |
| s1, s2, s9 | caught | T739 |
| s6 | caught | T742 |
| s3, undoing can be resisted | **survived** | missing test, finding 17 |
| s4, worn things help to resist the new one | **survived** | missing test, finding 15 |
| s5, the refresh compares with the changed stats | **survived** | missing test, finding 15. With the three opcodes of stage 1 it is equivalent, as FATIGUE has no reaction |
| s7, ApplyEffectItem without a name | **survived** | missing test, finding 16 |
| s8, the kind of target of a weapon effect | **survived** | missing test, finding 18 |
| s10, turning cannot be resisted | **survived** | missing test, finding 19 |

**Correction of finding 5:** `q8` was caught, so T737 does see the order of the actors, against what the first part says from reading. Finding 5 is void.

## Rules of slice 4 that were not tried

- `apply_spell`: that those for the caster come first, and that the place is taken after them. `apply_queue` without a caster, and the answers 0 and -1 one by one.
- `undo_spell`: only the first ability, only permanent effects, only `SPECIAL_UNDO`, and the number itself (D1004).
- `add_equipping`: the spell states. `remove_equipping` with -1.
- `effect_from_file`: the levels -1 and 0, `normalize`, the place, `first_apply`.
- `apply_copy`: chance, levels, resistance, an unknown name.
- The protections of worn things on oneself (`items.blood:396`) and of `World.cause`.
- `apply_effect_item`: the level, and `put_back` before the cast.

The first four groups and `World.cause` have lines or cases in T739 to T742 by reading, except for the spell states and `normalize`. `put_back` is equivalent today (finding 13).

## Verdict of the second part

Not clean: findings 12 to 19, all low. 12 and 13 change code, 14 needs a decision, and 15 to 19 are missing tests. No difference from C++ was found that a game with only the three opcodes shows, apart from 12 and 14 in rare cases.

# What happens with the findings

Decided by the orchestrator in mode `auto`. The user's decisions are not touched.

| Finding | Decision |
|---|---|
| 1 | done with T743 in slice 4 |
| 2 | no code: `clean_up` in `services.blood` and `queue.blood` says that no handler may call it for somebody whose effects are being walked. C++ would go on from an erased element there |
| 3 | corrected: whoever has left the area or the party since the loop began is passed over |
| 4 | corrected in the queue for all handlers: an effect that is in the list is written back before its handler runs. What is left for stage 2: see "A handler that gives its effect a new timing" in `migration/blood/ws-12-effects.md` |
| 5 | void, `q8` was caught |
| 6, 7, 11, 16 to 19 | tests |
| 8 | D1151: a school above 26 has no specialists, also in the saving throws of IWD2 (`combat.blood:879`) |
| 9 | a sentence in the row of D1016: "fits nobody" is about the row itself, so a row that negates it fits everybody. The test asks for the value |
| 10 | a sentence in the row of D1006, and two cases in its test |
| 12 | corrected: `Effects.apply_spell` takes an `Option` as its caster, and nobody stays nobody |
| 13 | D1150: ApplyEffectItem has ended before it casts |
| 14 | as in C++: with a level below 0 `apply_spell` gives the effects of the spell itself. D951 is only about casts |
| 15 | tests for the base stats (`s4`). The old stats (`s5`) show nothing before an opcode with a reaction, so this goes to stage 2 |
