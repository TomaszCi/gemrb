# Review 2 of stage 1 (the last one), `ws-12-effects`

State: `git diff 4bf2afe29 ad0eac498` is read against C++, the spec and the tests, and the code of `git diff origin/blood-migration ad0eac498 -- blood` once as a whole. All findings come from reading. What was run is under "Wrong versions".

Blood files without a folder are below `blood/world/`. `EQ` is `gemrb/core/EffectQueue.cpp`.

## Findings

No high finding, and none that a game with the three opcodes of stage 1 shows.

### 1. `impl`, low: somebody who joins the party during a loop still gets an effect that is not for the party

- `blood/fx/queue.blood:261` to `263`. C++ `EQ:541`, `563` and `610` call `GetActor(i, false)`, which passes over whoever is persistent at that moment (`Map.cpp:178`, `2061`; `Actor.cpp:6359`). Blood asks `is_kept` only when the list is made (`area_queries.blood:180`). The new check looks at the area, and he is still there.
- Case: kind 5 (all but the party) with `c` and `d`. The effect on `d` makes `c` join. In C++ `c` gets nothing, in Blood he does. The same for the kinds 6 and 7.
- Right: for these three kinds `is_here` also asks `!actor.is_kept()`.
- Cost of leaving it: none until a handler changes who is in the party. Then one condition and one case in the test of T737.

### 2. `spec`, low: the place for the later effects of a block, if an earlier one moves the target

- `queue.blood:324`, `fx.blood:95` and `casting.blood:294` give the place from before the block. C++ passes a reference to the place of the actor (`const Point& destination`, `EQ:657`, called in `EQ:2331`, `Actor.cpp:2708`, `Scriptable.cpp:1398` and `1400`), so an effect after a move has the new place.
- Case: a cast whose own effects are a teleport and then one without a place, for a target that is set. C++ gives the second one the new place, Blood the old one.
- `ApplyEffectQueue` takes a copy (`Interface.cpp:3714`), so spells through `apply_spell` are the same in both. It may be chance in C++: unsure, so it belongs to the open points.
- Cost of leaving it: only the place of an effect after a teleport in the same block. The planner of the stage with the teleports (3 or 4) should decide.

### 3. `spec`, low: after a refresh inside of a handler the later effects count twice for one refresh, and no row says so

- `queue.blood:173` to `183`, C++ `EQ:431` with `Actor.cpp:2668` and `2720`. Both engines do the same: the inner refresh resets the stats and applies the whole list, then the outer loop goes on behind the effect that caused it and adds the rest again.
- Case: the list ApplyEffectItem, FATIGUE 5 for a while, and the spell refreshes him. The fatigue is 10 until the next refresh. T743 for D1150 has only effects that cast, and looks at the base, so it does not show this.
- Open point 23 is only about an effect that the spell adds.
- Right: a row under "Open points" beside 23, "keep".
- Cost of leaving it: the coder of a later stage takes the double value for an error of the port.

### 4. `spec`, low: two texts still say that only the caller writes to the list

- `queue.blood:101`: "`fx` is a copy, the caller has the list". Now `apply_effect` writes to it as well, in line 150.
- `openspec/changes/ws-12-effects/design.md:34`: "The queue writes `fx` back after the handler". It does so before it, too. Rule 2 in line 39 stays right: it is about what the handler itself changes in `fx`.
- Cost of leaving it: the planner of stage 2 reads this paragraph and may plan `put_back` for the timing by hand. That is not wrong, only needless.

### 5. `spec`, low: the scenarios of learning do not know D1152

- `openspec/specs/blood-actors/spec.md`: T696 says that the result is that of C++ "but for D934", and T605 has no exception. Both undo D1152 now. The change has the number only in `proposal.md`, without a requirement or a scenario. T739 does not name spells without a caster or with a level below 0 either.
- Right: a delta for R313 (T696) and R252 (T605), and half a sentence in T739.
- Cost of leaving it: when the change is archived, the main spec says something that the code does not do.

### 6. `test`, low: no test has a refresh inside of the handler of an effect that ends by its time

- This was the reason for finding 4 of round 1. `effect_queue_tests.blood:542` calls `apply_effect` directly and looks at the list after it. MARK does not change it, so what is there is what was written before the handler. It fails for the right reason, but the inner refresh itself only comes with ApplyEffectItem, which ends itself (D1150).
- Cost of leaving it: small. It fits to the test for "A handler that gives its effect a new timing" in stage 2, with the first handler that refreshes.

### 7. `impl`, low: a condition that is never false

- `learning.blood:45`: `kit != 0 &&`. `is_specialist` needs `World.kit_place` to find a row with `other.id & kit != 0`, which the kit 0 never does.
- Cost of leaving it: none.

### 8. `test`, low: no test sees that the place is taken after the effects for the caster

- `fx.blood:53` to `55`, C++ `Interface.cpp:3672`: `actor->Pos` is read after `GetEffectBlock` has applied the effects for the caster. `u11` survived. The code is right.
- Case: a spell on oneself that first moves the caster and then has an effect for the target. No handler of stage 1 moves anybody.
- Cost of leaving it: none before the teleports. A test layer that moves the caster could show it now, else the first teleport opcode does.

### 9. `test`, low: no test sees that a new thing is resisted without the old spell states

- `fx.blood:93`, C++ `Actor.cpp:2682`. `u15` survived. The code is right.
- Case: somebody whose worn things give him `SS_ANTIMAGIC` puts on a thing whose effect allows a saving throw. C++ has cleared the state, so he can save. With the state all checks are left out, and the effect always works.
- Cost of leaving it: none before an opcode sets spell states. One case beside "T741 what the wearer has on does not help him to resist the new thing" is enough, with the state set by hand.

## What was asked, without another finding

- **The write-back before the handler.**
  - A first application has the number 0 (`add_effect`, `undo_spell`), and `place_of(0)` is nobody, so nothing is written. Numbers from another list do not come through: `add_effect` and `copy_with` set 0, and only `apply_all` hands over a number, always of the list of the target itself.
  - `first_apply` stands as 1 in the list during the handler. In C++ too, as it changes after the handler (`EQ:1256`). Effects that start again after loading get it in each refresh anyway.
  - After a delay both the new timing and the new end are written, so an inner refresh does not start the delay again.
  - Between the copy in `apply_all` and the write-back nothing changes the list, as the resistances and `attacked_by` are only for a first application.
  - An effect without a handler, without a target or one that waits returns before it. `apply_all` writes it.
  - If the inner refresh ends the effect, it stays ended, as in C++.
- **Who is passed over.** The party by its list and not by the area, so a member in another area still gets the effect, as in C++ (`EQ:594`). Everybody in `actors` of an area has it as `core.area`, as only `move_actor` sets both, and `remove_area` ends both. The caster himself may leave: the area stays the one of the start, as `map` in C++.
- **`apply_spell`.** Without a caster `effects_of` drops the effects for him before any draw (`Spell.cpp:285`), and the rest works on the target if it is thrown back. A level below 0 takes the effects of the spell itself, before the question for simple durations, as `GetHeaderIndexFromLevel` does. The effects get the negative level as caster level in both. All other callers pass the caster that C++ passes. `payload` falls back to the target, as `Projectile.cpp:457`.
- **The limit of the schools.** All three places use `specialist_kit`. The school 0 is asked for by the callers, except in the saving throws of IWD2, where C++ also shifts by 5. The kit 0x4000 is left out only in `specialist_bonus`, as in C++.
- **D1152.** The sign is right: a roll above the chance fails. Kits of the class kind (0x4000 to 0x7fff, so bards and wild mages of BG2) are no specialists here (`Actor.cpp:664`), so the correction does not make learning harder for them. `teach_spell` has one caller in the code (`rest.blood:748`), without `LS_STATS`. The first one with it is the opcode Spell:Learn (`FXOpcodes.cpp:4800`) in stage 3: its vectors need the same undo.
- **The undo of D1152 hides nothing.** `roll + 15 > chance` of C++ is exactly `roll - 15 > chance - 30`, and the draws are the same. If the port took the wrong sign, no bonus, or somebody else for a specialist, the two limits would lie 15 or 30 apart. T696 for D1152 also has numbers without any undo (162 and 87 of 200).
- **The tests of round 1** can fail for the right reason: they compare lists, counts or stats that the correction changes, and T737 first asserts that the cast came once and that the person did leave. 6 limits this for T735.
- **The whole stage.** The functions that nothing calls yet (`affect_in_range`, `apply_copy`, `dispel`, `order_of`, `move_effect`, `set_sources`, `remove_detrimental`, `remove_expired`, `remove_non_permanent`, `remove_parameter2_and_resource`, `remove_level_effects`, `unsummon_effect`, `random_text`, `read_text_list`, `load_effect`) have tests and wait for the later opcodes. The lint names two needs of `dispatch` that are not used, `Scripts` and `Creatures`. That is the plan (`design.md`, "Services"). The rows D1004 to D1019 and D1145 to D1152 in `blood/AGENTS.md` say what the code does, and so does the row of the service `Effects`.

## Wrong versions

15 of 15 were run with `blood/e2e/mutants.py` at `ad0eac498`: 13 caught, 2 survived, 0 not run. 5 minutes (19:26 to 19:31 UTC), without the 8 minutes that the run waited for the lock.
The list is `/tmp/claude-1000/s/155001076691/scratchpad/mutants-stage1-round2.txt`, the output is `/tmp/claude-1000/s/155001076691/scratchpad/mutants-stage1-round2.log`. Each old text occurs once.
`mutants.py` does not write which test failed. The test named here is the one that ran first.

| Version | What is wrong | Result | First test, or why it survived |
|---|---|---|---|
| u1 | the list keeps the old timing while the handler works | caught | T735 |
| u2 | the list gets the new timing only if the effect ends | caught | T735 |
| u3 | ApplyEffectItem is alive while it casts | caught | T743 |
| u4 | ApplyEffectItem ends only in its own copy before it casts | caught | T743 |
| u5 | who has left the area still gets an effect for many | caught | T737 |
| u6 | who has left the party still gets an effect for the party | caught | T737 |
| u7 | who has left the area still gets the effects for a range | caught | T737 |
| u8 | the level 0 also gives the effects of the spell itself | caught | T739 |
| u9 | without an owner ApplyEffectItem casts for the game | caught | T739 |
| u10 | a list that is thrown back without a caster does nothing | caught | T739 |
| u11 | the place of the target is taken before the effects for the caster | **survived** | missing test, finding 8. With the three opcodes it is equivalent, as none moves anybody |
| u12 | the school 26 has no specialists | caught | T733 |
| u13 | the sign of D1152 as in C++ | caught | T696 |
| u14 | the other schools are not harder for a specialist | caught | T605 |
| u15 | the old spell states count when a thing is put on | **survived** | missing test, finding 9. No opcode of stage 1 sets a spell state |

## Not checked

- Nothing was run but the wrong versions: not the guarded run, the oracle and the gate, which belong to the orchestrator. The survivors of round 1 ran beside this review: their log says 6 caught of 6 (`s5` waits for stage 2).
- The new section `spells without a caster or a level` of the generator was read, but not compiled or compared with its lines.
- The 513 names and flags of `opcodes.blood` one by one (T726 compares them).
- Whether findings 2 and 3 are what the original games do.
- Rules still without a wrong version: `remove_equipping` with -1, `effect_from_file` with the levels -1 and 0 and its `normalize`, the chance and levels in `apply_copy`, `undo_spell` with only the first ability and only `SPECIAL_UNDO`, the protections of worn things on oneself and of `World.cause`, a row of `splprot.2da` that negates, and the time of an effect that waits.
