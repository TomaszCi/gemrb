# Review of stage 4, round 2

The same two reviewers, after the fixes of round 1. Neither holds the stage back. How the rest was settled is at the end.

# WS-11 Stage 4, half A (movement and scripting), review round 2 of 2

**Verdict: nothing left that I would hold the stage for.** A1 to A7 are resolved. One new minor finding about the wording of D830 and one test gap that belongs to it.

## Round 1 findings

| Finding | State | Evidence |
|---|---|---|
| A1 StepTime never loaded | resolved | `blood/world/rules.blood` reads it like `Interface.cpp:1571`, default 566. Without that line `T566 the length of a step` fails |
| A2 `random_walk` without tests | resolved | m1, m2, m10 are caught |
| A3 rules that stop a walker | resolved | m4, m5, m8 are caught. The two halves of m4 are also caught one at a time (h1, h2) |
| A4 `set_stance` without a test | resolved | m3, m15 are caught |
| A5 three scripting branches | resolved | m12, m13, m14 are caught |
| A6 `clear_path` and IF_NORETICLE | resolved | m9 is caught |
| A7 parts left out without a note | resolved | design.md, "Stage 4, objects", names all of them with their stage |

## New findings

**A2.1 [spec and test, minor, C++ side READ, test gap CONFIRMED] D830 does not say that queued C++ searches for a waypoint look for neighbours around the end of the path.**
- C++: `PathFinderScheduler.cpp:1026` passes `payload.source` as the centre of the neighbour circle, but `actorSMPos` as the mark to clear. For a waypoint, `source` is the last node of the path (`Movable.cpp:626`).
- Blood: `blood/world/paths.blood:120` uses `asked_at`, the place of the actor, for both.
- Situation: an actor walks a long path, and another stands beside it. The player adds a waypoint. C++ clears the shared tiles and does not paint the neighbour again, because it is more than 144 pixels from the end of the path. Blood paints it again, so the search can give another path.
- Blood is right here, and it does what the immediate search of C++ does. Only the list of differences is incomplete: D830 speaks of the radius and the schedule, not of the centre.
- No test sees the choice: with `request.source` as the position in that line (q9), all 93 tests of movement, paths and search_map pass.
- Fix: add the centre to the text of D830, and one `add_waypoint` case with a neighbour beside the actor to the D830 test.

## The new tests

I compared them with the C++ source, and found none that passes for the wrong reason.
- Constants agree with the headers: IE_ANI_DIE 5, TWITCH 9, slash 11, backslash 12, jab 13 (`CharAnimations.h`). STATE_SLEEP is in STATE_CANTMOVE but not in STATE_STILL (`ie_stats.h:132,137`), so that row tests the second condition alone.
- `who is held...` first asserts that the actor is walking, and afterwards that it walks again. It cannot pass because of an actor that never moved.
- `walls stop nobody...` has a row where the wall does stop the actor, and it checks the release of the action in both directions.
- The D830 test asserts that the right and the wrong map give different paths, so its rows can tell the two apart. Its "dead" row has no C++ line of its own and says so. `ClearSearchMapFor` does leave out the dead (GA_NO_DEAD).

## Lines that Stage 4 changed in the shared files (against d6b23312e)

- path_finder, search_map, fog, area_queries, game_state: helpers extracted, functions made visible, constants renamed. No change of behaviour found.
- paths: immediate and queued searches are split as in C++ (`PathFinderScheduler.cpp:766-786` and `:1020-1030`). Apart from A2.1 I found no difference that is not on the list.
- services: `Scripts.Off.execute` releases the action. Only the layer without scripts.

New problems from the fixes: none. The StepTime line is their only production change in this half.

## Wrong versions tried

Old ones, m1 to m15, with movement and scripting tests: **all 15 caught** (round 1: 3 of 15).

New ones, with movement, paths and search_map tests: 10 of 11 caught.

| | Wrong version | Caught |
|---|---|---|
| q1 | queued search clears the mark at the present place | yes |
| q2 | queued search clears in the live map too | yes |
| q3 | queued search clears nothing | yes |
| q4 | neighbours within a circle of 144 pixels | yes |
| q5 | no second search without blocking actors | yes |
| q6 | immediate search does not paint the actor again | yes |
| q7 | marks of the unscheduled painted again | yes |
| q8 | marks of the dead painted again | yes |
| q9 | neighbours around `request.source` | **no**, see A2.1 |
| h1 | only the STATE_CANTMOVE check dropped | yes |
| h2 | only the `is_immobile` check dropped | yes |

## Not done

- A2.1 was not run in C++.
- The unchanged parts of path_finder, search_map, fog and area_queries were not reviewed again.
- The door, container, region and strength changes belong to the other half.
- The full gate was not repeated.

# Review B, round 2: doors, locks, containers, regions, texts over heads

**There is no finding that I would not ship with.** B1 to B7 are resolved, except for one stale line in log.md. Three minor findings are left, all about tests or documents. I found no new problem in the production code.

C++ was read, not run. CONFIRMED means that I ran the Blood side.

## Findings of round 1

| Finding | State | Evidence |
|---|---|---|
| B1 `OldTiles` | resolved in the tests, log.md still has the old numbers (B2.3) | see below |
| B2 colors | resolved for the three that I named | the wrong colors for "lockpick failed", "trap found" and "door bashed" are caught |
| B3 four behaviours | resolved | no turn to the lock, no familiars, actors outside of their schedule, no extra strength: all caught |
| B4 16 bits | resolved, follows C++ | taking the mask away is caught |
| B5 weighing | resolved, follows C++ | weighing after every take is caught |
| B6 two differences | resolved as documents, D843 and D844 | both descriptions fit the C++ source; both still wait for the C++ run |
| B7 weight after a key is used | resolved as an open item for stage 9 | design.md, "Stage 4, objects" |

## B1: the claim holds
- I counted 115 open/close steps in iwd2: 113 by production code alone, 2 with the helper. The test now asserts the 2, and 0 for the other games.
- No `set_position` step replaces anything any more. The helper calls production code and then only forgets the old tile.
- The two steps are both openings of the same door:
  - In the first, two actors stand in the door and both are pushed. C++ paints the first one again on its old tile when the second one leaves.
  - In the second, C++ finds one actor by its old tile, and nobody stands there any more.
- In both steps production code still does the triggers, sounds, tiles and search map of the door. Only the push is replaced.
- An error in that push is seen elsewhere. "Only the first actor is pushed", which nothing caught in round 1, now fails in "T587 a door moves everybody who stands in it" and in the pst vectors. I know of no error that only these two steps would show.

## New tests
- I compared each new test of this half with the C++ source, and the expected values are right: the 16 bits, 100 as the lock that nobody can pick, extra strength only for 18 and not in IWD2, the middle of the own tile after a push, and a HEAP that only erases the slot.
- None passes for the wrong reason as far as I can see. Each fails for the wrong version that it was written for.

## Findings

**B2.1. test, minor, CONFIRMED. The color of the messages about disarming is not checked.**
- Blood: `lock.blood:250`. C++: `Highlightable.cpp`, TryDisarm, which uses the default LIGHTGREY.
- Failing situation: with GOT_XP for "disarmed" and "disarm failed", all tests of T587 and T588 pass. The code itself is right.
- Fix: two more assertions in "T587 the colors of the messages about locks and traps".

**B2.2. test, minor, CONFIRMED. Two branches of the texts over heads have no test.**
- `fix_head_text` with an index other than 0 (`overhead.blood:96`, C++ `OverHeadText.cpp:89`): always moving the first text passes all tests of T589. No caller in C++ passes an index.
- The check `index < len` in `set_head_text` (`overhead.blood:73`): without it all tests pass. It matters when a third text is added with `shown` false while others show; C++ reads past the end of its list there. The only C++ caller that passes false is `AREImporter.cpp:656`, for a region, whose texts are never added to others.
- Fix: one assertion each, or drop the index of `fix_head_text`.

**B2.3. spec, minor, READ. log.md still says "20 of the 221 opened or closed doors of IWD2".**
- `.e2e-first/ws-11-world/log.md:34`. It is 2 of 115 now.
- Fix: add a line with the right numbers.

## Problems brought in by the fixes
- None found. `Container.take` has three callers. `take_from_container` is the C++ `RemoveItem`. `gather_piles` and `sort_pile` take whole items and add them again, which weighs the target, as in C++.
- After a whole item is taken, the weight of a container is old, as in C++. Nothing outside of `container.blood` reads it. Stage 9 should know this.
- `StepTime` in `rules.blood` has the same key and default as `Interface.cpp:1571`. The rest of the changes to movement and scripting belongs to the other reviewer.

## Wrong versions tried

| Wrong version | Round 1 | Now |
|---|---|---|
| "lockpick failed" in the usual color | missed | caught |
| "trap found" in the usual color | missed | caught |
| "door bashed" in the usual color | missed | caught |
| no turn to the lock when bashing | missed | caught |
| `check_travel` without familiars | missed | caught |
| actors outside of their schedule hold a door | missed | caught |
| no extra strength | missed | caught |
| weighing after every take (the old code) | - | caught |
| only the first actor in a door is pushed | missed | caught, 2 tests |
| `jump_actors` leaves the old mark | caught | caught, 4 tests |
| `jump_actors` looks only at the first actor of the area | caught | caught, 2 tests |
| difficulty of a door with 32 bits (the old code) | - | caught |
| "disarmed" and "disarm failed" in the color of experience | - | missed (B2.1) |
| overhead: the second text waits for the usual one | - | caught |
| overhead: nothing shows after one of several texts is hidden | - | caught |
| overhead: `show` starts the last text, not the one asked for | - | caught |
| overhead: `fix_head_text` always moves the first text | - | missed (B2.2) |
| overhead: no check of the index after a text is hidden | - | missed (B2.2) |

By mistake, two of my batches first ran at the same time in rev_b and restored each other's files. I threw away every result from that overlap and ran those versions again one after the other. The table has only clean runs. rev_b is restored.

## Not done
- The C++ generator was not built or run, so D843 and D844 are still to confirm.
- The full gate was not repeated.
- The functions of earlier stages that this code calls were again taken as correct.

# Settled by the orchestrator

- A2.1: the text of D830 names the middle of the circle, and a test was added.
- B2.1, B2.2: tests were added. They came after the last round, so no reviewer has seen them.
- B2.3: `log.md` has the right numbers.
