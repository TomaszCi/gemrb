# Review of stage 4, round 1

Two independent reviewers, on commit f65c07090. How each finding was settled is at the end.

# Review of WS-11 Stage 4, half A: movement and scripting, round 1

7 findings: 1 impl important, 2 test important, 3 test minor, 1 impl/spec minor. None critical.

**A1 [impl, important, CONFIRMED] The step length of the game is never loaded.**
Blood `blood/world/rules.blood:195` (default) and `:209` (`Rules.load`); C++ `gemrb/core/Interface.cpp:1571`.
`Rules.load` reads gemrb.ini but not `StepTime`, so `step_time` is 566 in every game. `gemrb/unhardcoded` has 425 for bg1, 472 for pst and 637 for iwd, how and iwd2. In BG1 everybody walks a third too fast, in IWD 11% too slow, and random walks and running away use the wrong step too. design.md:384 itself says that 566 is only the value without the key. A temporary test with `StepTime = 1` in gemrb.ini still got 566. The vectors use the demo, so they cannot notice it.
Fix: `rules.step_time = ini.int("resources", "StepTime", 566)` in `Rules.load`, with a test that has the key.

**A2 [test, important, CONFIRMED] Most of `random_walk` has no test.**
Blood `blood/world/movement.blood:165-237`; C++ `gemrb/core/Scriptable/Movable.cpp:840-911`.
The only caller in the tests (`movement_tests.blood:1073`) passes `can_stop` false and an action without numbers. So the wait outside of the viewport, the coin flip with RandomTurn and the order of the queue behind it, the counted walks (`int0`, `int1`) and the way home after 10 walks are never checked. Wrong versions m1, m2 and m10 pass all tests. T586 names walks at random. The code itself agrees with C++ by reading, and a temporary test of the wait, the turn and a count of 3 passed.
Fix: test `can_stop` true inside and outside of the viewport, a counted walk, and the 11th walk.

**A3 [test, important, CONFIRMED] Three rules that stop a walker, or let it go on, have no test.**
- Blood `movement.blood:446-447`, C++ `Map.cpp:655-668` and `Actor.cpp:6708`: held actors, actors in a stopped time and those with STATE_CANTMOVE do not walk (m4).
- Blood `movement.blood:578`, C++ `Movable.cpp:437-464`: an actor near its goal does not give up while it is outside of the range that was asked for (m8). C++ explains at length why: otherwise an attacker stops too far away and drops its action. Situation: size 2, asked range 10, an enemy next to the goal. The right code backs off, the wrong one abandons the walk.
- Blood `movement.blood:502`, C++ `Movable.cpp:495`: walls do not stop anybody in a cutscene or dialog (m5).
The present code is right in all three: temporary tests passed on it (held, STATE_CANTMOVE, range, cutscene; stopped time only read), and those for m5 and m8 failed on the wrong versions.
Fix: one small test for each on a drawn map.

**A4 [test, minor, CONFIRMED] `set_stance` has no test.**
Blood `movement.blood:339-352`; C++ `Movable.cpp:49-93`.
Swapping slash and jab (m3) or letting the dead stand up again (m15) goes unnoticed. The draw of the attack kind matters for the order of random numbers in stage 7.
Fix: a table of chances, seed and result, plus one dead actor.

**A5 [test, minor, CONFIRMED] Three branches of the scripting have no test.**
- Blood `scripting.blood:293`, C++ `Scriptable.cpp:546`: the queue pauses while the actor moves (m12). The MoveToPoint of the tests stays the running action, so another check ends the loop first. An action that starts a walk and releases itself is missing.
- Blood `scripting.blood:115`, C++ `Game.cpp:601`: a member of the party who is held or dead when the time runs out is not selected (m13).
- Blood `scripting.blood:382`, C++ `Scriptable.cpp:916`: `more_flags` is never passed (m14).
Fix: add one case for each to the tests of T582, T583 and T584.

**A6 [test, minor, CONFIRMED] `clear_path` may keep IF_NORETICLE unnoticed.**
Blood `movement.blood:263-277`; C++ `Movable.cpp:952` (m9). After a scripted walk without a reticle, the flag would stay for good.
Fix: assert the flag after `clear_path` with and without `reset_destination`.

**A7 [impl and spec, minor, READ] Parts of Movable.cpp and Scriptable.cpp are left out without a note.**
design.md gives both files to stage 4, and neither the code, design.md, tasks.md nor log.md lists these as open:
- `HandleAnkhegStance` (`Movable.cpp:964`): in C++ an ankheg gets the stance hide or emerge and a wait of 15 ticks when it starts or stops. `accept_path` and `clear_path` do neither. The type of the animation comes with stage 11.
- `ModalStateCheck` in `DoStep` (`Movable.cpp:421-425`): a step ends the modal state if the actor has this effect. Only bgee and bg2ee have the opcode.
- `ClearActions` with action 70 (`Scriptable.cpp:443-445`) clears the target of the dialog.
- `GetMostLikelyPosition` (`Movable.cpp:26`), which `GSUtils.cpp:1073` and `:1109` use, and `GetNextFace` (`Movable.cpp:132`), which `Actor.cpp:8440` uses.
- `SetStance` (`Movable.cpp:66-71`) stops the casting sound when the stance leaves CONJURE.
Fix: add them to "Boundaries" or tasks.md with the stage that takes each.

## Wrong versions tried

Each alone, against all 46 tests of movement_tests and scripting_tests, and restored.

| | Wrong version | Caught |
|---|---|---|
| m1 | random walk goes on outside of the viewport | no |
| m2 | a counted random walk never ends | no |
| m3 | slash and jab swapped | no |
| m4 | held, time-stopped and STATE_CANTMOVE actors walk | no |
| m5 | walls stop actors in cutscenes too | no |
| m6 | bumped actors never give up going back | yes, both walks of T586 |
| m7 | a failed search is not reported | yes, a walk of T586 |
| m8 | the range asked for is ignored near the goal | no |
| m9 | `clear_path` keeps IF_NORETICLE | no |
| m10 | no way home after 10 random walks | no |
| m11 | nodes behind the actor stay in a new path | yes, a walk of T586 |
| m12 | actions go on while the actor moves | no |
| m13 | a held member of the party is selected again | no |
| m14 | `send_trigger_to_all` ignores `more_flags` | no |
| m15 | the dead change their stance | no |

3 of 15 caught. The places were chosen because they looked weak, so this is no rate for the whole stage. The 12 others applied together also pass all 289 tests of blood/world.

## Checked without findings

- movement.blood and scripting.blood against C++ function by function: branches, order of draws and triggers, floats, signs, apart from A1 and A7.
- All 24 GoogleTests of T585 are there and assert the same, with both parameters, and the disabled one as an expected failure.
- Temporary tests, all passed with --guard: Scripts.run and Scripts.execute remove the running actor or its area, and the calls after it; the area goes while a search waits, in both modes, followed by each kind of order; a negative "Bored Timeout".

## Not done

- path_finder, paths, search_map, fog and area_queries were read where movement and scripting use them, not compared again line by line with C++.
- The C++ code was not run, and the generator WorldVectors.h was read only for the walks.
- No wrong versions of the queued search or of D830. The log lists some that were caught.
- Edwin, `OverrideActions`, `IdleActions` and `nextBored` are listed as open, so they were skipped.

# Review B, round 1: doors, locks, containers, regions, texts over heads

No critical finding. The code follows C++ branch by branch, and every part of T587, T588, T589 and T563 has an asserting test. One important finding is about a test helper that hides production errors. The others are minor.
C++ was read, not run. CONFIRMED means that I ran the Blood side.

**B1. test, important, CONFIRMED. `OldTiles` replaces production code in three games that do not need it, and hides errors.**
- Blood: `door_tests.blood:41-140` (the branch is in `OldTiles.set_door_open`, and also `OldTiles.set_position`). C++: `Door.cpp:200` (BlockedOpen), `Map.cpp:1978` (JumpActors).
- The claim "20 of 221 door steps of IWD2, the rest is pure production code" does not hold. Counted with a print in the helper:

| Game | open/close steps | of them through the helper | `set_position` steps through the helper |
|---|---|---|---|
| demo | 106 | 7 | 5 |
| bg2 | 111 | 0 | 1 |
| pst | 97 | 14 | 12 |
| iwd2 | 115 | 13 | 15 |

- With the helper switched off, demo, bg2 and pst still match C++ on all 400 steps. Only iwd2 differs (between #101 and #200).
- Failing situation: if `mark_those_in_the_way` (`door.blood:97`) marks only the first actor, a door pushes one of two actors who stand in it. All 23 tests of T587 pass. With the helper off, pst reports it.
- Fix: use `OldTiles` only for iwd2, correct the numbers in log.md, and add a direct test with two actors in one door.

**B2. test, minor, CONFIRMED. The colors of most messages are not checked.**
- Blood: `lock.blood:226`, `lock.blood:350`, `door.blood:217`. C++: `Highlightable.cpp:236`, `Highlightable.cpp:194`, `Door.cpp:321`.
- The vectors run without a color table, so every color is red. The wrong color for "lockpick failed", "trap found" and "door bashed" passes all tests of T587 and T588.
- Fix: one direct test with colors set, for each of these messages.

**B3. test, minor, CONFIRMED. Four more behaviours can be removed unnoticed.**
- Turning to the lock when bashing: `lock.blood:312`, C++ `Highlightable.cpp:152`.
- Familiars who are far away stop the party from travelling: `region.blood:72`, C++ `InfoPoint.cpp:75`. `is_everyone_near` has a test for it, `check_travel` does not.
- Actors outside of their schedule do not hold a door: `door.blood:95`, C++ `Door.cpp:214`.
- The extra strength of 18: `Rules.strength_bonus` in `rules.blood`, C++ `Interface.cpp:3968`. The vectors leave IE_STREXTRA at 0.
- Fix: one assertion each.

**B4. impl, minor, CONFIRMED (Blood side). The lock difficulty of a door is not cut to 16 bits.**
- Blood: `door.blood:210` and `door.blood:216`. C++: `Highlightable.cpp:134` and `:171` take an `ieWord`, `Door.h:80` holds an `ieDword`.
- A door with 0x1000A and a skill of 50: C++ compares with 10 and opens, Blood compares with 65546 and refuses. This needs an odd area file.
- Fix: `door.lock_difficulty.to_u16().to_i32()` in both calls, or list the difference.

**B5. impl, minor, CONFIRMED (Blood side). Taking a whole item weighs the container again, which C++ does not do.**
- Blood: `container.blood:147`. C++: `Inventory.cpp:327` (KillSlot), where a HEAP only erases the slot; only a part of a stack calls CalculateWeight.
- Two rubies with ACQUIRED (0x10) go into a chest and the first is taken: the second keeps 0x10 in C++ and loses it in Blood. The weight of the container also stays old in C++. I found no visible effect, as the bit is not saved and a creature that takes the item gets it again.
- Fix: call `weigh` only for a part of a stack, or list it as a deliberate difference.

**B6. spec, minor, CONFIRMED (Blood side). Two improvements over C++ are not in the list of differences.**
- An item whose file is missing: C++ keeps the picture that the slot had before (`Container.cpp:125`), Blood empties it (`container.blood:118`). With RUBY, RUBY, NOSUCH on a pile, taking the first leaves 2 pictures in C++ and 1 in Blood.
- `Ticks2Ms` (`Interface.h:117`) multiplies in 32 bits and wraps after 4294967 ticks, about 40 days of game time. A text that shows at that moment then vanishes and stays pending in C++. Blood uses 64 bits (`overhead.blood:33`) and goes on.
- proposal.md says that a difference which is not listed is a defect of the port.
- Fix: list both, or repeat C++.

**B7. impl, minor, READ. The weight of an actor stays old when a door uses up the key.**
- Blood: `lock.blood:276` empties the slot. C++: `Inventory.cpp:327` (KillSlot) calls CalculateWeight, which sets IE_ENCUMBRANCE.
- Nothing in Blood reads the weight of an actor yet, and the open items for stage 9 name only keys in bags.
- Fix: add it to the open items of stage 9.

## Wrong versions tried

| Wrong version | Tests run | Caught |
|---|---|---|
| "lockpick failed" in the usual color | T587, T588 | no |
| "trap found" in the usual color | T587, T588 | no |
| "door bashed" in the usual color | T587 | no |
| no turn to the lock when bashing | T587, T588 | no |
| `check_travel` without familiars | T588 | no |
| actors outside of their schedule hold a door | T587 | no |
| no extra strength | T587, T588, T566 and the tests with "rules" in their name | no |
| no weighing after a whole item is taken (as C++) | T588 | no |
| only the first actor in a door is pushed | T587 | no, but pst catches it without `OldTiles` |
| `jump_actors` leaves the old mark | T587 | yes, 3 tests |
| `jump_actors` looks only at the first actor of the area | T587 doors of the games | yes |

I chose places that looked weak, so this is no measure of the whole suite.

## Not done

- The C++ generator was not built or run. B4 to B6 compare a Blood run with the C++ source.
- No wrong versions of `overhead.blood`; it was compared by reading only.
- The functions of earlier stages that this code calls (`adjust_position`, `actors_in`, `distance_from`, `cursor_at`) were taken as correct.
- `SetOrientation` of C++ also plays the sound of the armor (`Movable.cpp:95`). `World.face` does not. I took this as part of the sounds of stage 8, but design.md does not say so.

# Settled by the orchestrator, under the approval of recommended options

- A1 to A6, B1 to B3: tests first, then the fix of A1.
- B4, B5: Blood follows C++.
- B6: listed as D843 and D844, to confirm by a run of the C++ code.
- A7, B7: noted in `design.md` with the stage that takes each.
