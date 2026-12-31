# Review 2 of stage 13 (corrections of round 1), `ws-11-world`

State: `git diff 8043c05ec..0a897863e` and the code it touches are read. The wrong versions ran on `0a897863e` after the gate.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. The findings come from reading and from the committed vectors. Only the wrong versions and the two times of T572 were run.

## Findings

### 1. `test`, low: the new check of the paths never sees a path in the long run

- `tick_tests.blood`, `world_fault` (the loops over `paths.waiting` and `paths.found`) and `check_long_run`.
- `Paths.mode` starts as `.Immediate` (`world.blood:45`), and nothing in T629 changes it. Then `ask_for_path` fills and empties the list inside of the call (`movement.blood:143`), so every 500 ticks both are empty.
- "T629 the check of the long run finds what is wrong" proves the check with entries that it makes itself. The part "paths that wait" of the 20000 ticks is still not checked.
- Right: `.Queued` in T629 or in a part of it, and a check at a moment when requests are open. `search_paths` answers them at the end of a tick.

### 2. `test`, low: no backoff ends in the turn in which the actor leaves

- `blood/e2e/WorldVectorsTick.h`, `Leavers`, C++ `Map.cpp:530` to `535`.
- The only case has `a%backoff=3`, which does not get to 0 in the turn of `ar0100`. So the new path that is searched from the turn of the old area is not shown.
- The code is right by reading: `renew_path` searches in the new area, and `ask_for_path` ends early for one without an area.
- Right: the same case with `a%backoff=1`.

### 3. `test`, low: the new filter for songs accepts each kind of song in `ar0110`

- `tick_tests.blood:389` to `398`. If the current area is a master area, the number of a song is replaced by the first place in the list that has it.
- `ar0110.are` has no list of songs (its offset is 0), so all numbers are equal and the first place always fits. A wrong kind of song would pass in the groups with `:Masters=1`.
- The sections in areas with songs still show the kind.

### 4. `spec`, low: two signatures in `design.md` were not those of the code

- `World.draw_list` takes the area too (`draw_list.blood:97`), and so does `run_actor` (`tick.blood:81`).
- The orchestrator has corrected both. The correction is not committed yet.

## The findings of round 1

| Finding | State |
|---|---|
| 1, a step in the old area | settled. `tick.blood:97` to `99` does what `Map.cpp:530` to `539` and `659` do. The new area comes behind the old one and before it. Backoff 0, no area at all, and the way through `World.tick` are right |
| 2, an area loaded in a tick | settled, for a master area and another one |
| 3, spawn points come back | settled: out of sight, in sight, too near, and without members |
| 4, who says that nobody can leave | settled, for both orders of the queue |
| 5, `leave_area` | settled |
| 6 and 7, texts | settled |
| 8, remembered numbers | settled for the check itself, but see finding 1 |
| 9, taken along before his turn | settled, for both orders of the areas |
| 10, the roll equals the chance | settled for rain, lightning and snow, each also with one less |
| 11, the view in a cutscene | settled, also for a dialog |
| D1003 | settled. The test has another area and none, both queues, and one who stays and is still judged. The row is in `blood/AGENTS.md` and `proposal.md` |

The new tests assert what their names say, except for findings 1 to 3.

**Documents.** The names, visibility and signatures in "World" of `blood/AGENTS.md` and most line numbers of C++ in the plan files were compared with the code. Nothing wrong besides finding 4. The numbers for the time and memory of T629 were not measured again.

## Wrong versions

15 were tried: 14 caught, 1 survived. The tests passed without a change. The survivor is equivalent and needs no test.

| Name | File | What | Result |
|---|---|---|---|
| r2-step | `tick.blood` | who has left takes a step in the old area | caught |
| r2-backoff | `tick.blood` | the backoff of one who has left does not count on | caught |
| r2-hibernate | `draw_list.blood` | a picture judges one who is in another area (D1003) | caught |
| r2-lightning | `rest.blood` | a roll that equals the chance brings no lightning | caught |
| r2-snow | `rest.blood` | a roll that equals the chance brings no snow | caught |
| r2-snow-rain | `rest.blood` | snow is rolled also with rain (rule 37) | caught |
| r2-option | `rest.blood` | it rains although the option "Weather" is off | caught |
| r2-order | `tick.blood` | the highest `y` runs first (rule 1) | caught |
| r2-trap-off | `tick.blood` | a trap that is switched off works (rule 22) | caught |
| r2-exit-off | `tick.blood` | an exit that is switched off does not work (rule 22) | caught |
| r2-in-trap | `tick.blood` | `in_trap` is the index without the 1 (rule 23) | caught |
| r2-exit-id | `tick.blood` | who is on the way to one exit uses every exit (rule 25) | caught |
| r2-slot-1 | `tick.blood` | the view follows nobody if only others are selected | caught |
| r2-target | `draw_list.blood` | who attacks somebody rests (rule 35) | caught |
| r2-iwd2-hit | `combat.blood` | the chance to hit starts from the base stat in IWD2 too | **survived**, equivalent |

`r2-iwd2-hit` changes nothing: in the third edition `number_of_attacks`, which runs just before, writes the same number to `to_hit.base` and to the base stat `IE_TOHIT` (`stats.blood:336` to `339`). The changed code reads it back from there.

**Rules that are still not tried**

- 28: regions run after containers, and spawns last. 29: `game.core.ticks` goes up before the areas.
- `IF_JUSTDIED` of a helpless one; the row of the bestiary with `ONE_BYTE_ANIMID`; `MC_ENABLED` of an enemy in IWD2; bodies in `hibernate`; the other reasons in `may_rest`; the fade without rain; `WB_INCREASE_STORM`.

## T572: a search across `ar0100`

| | Median of one search | Runs |
|---|---|---|
| Blood, `blood bench -k world_T572` (`-O3`) | **0.34 ms** (0.33 to 0.36) | 5 |
| C++, `PathFinder::FindPath` of `libgemrb_core.so` (`RelWithDebInfo`, `-O2`, LTO) | **0.17 ms** (0.169 to 0.174) | 6 |

- Blood needs about twice the time of C++. No target is written down for this search.
- The same search: tile 97,30 to tile 2,92, circle size 2, distance 0, `PF_SIGHT`, the same 9600 flags and the same three actors. Both give the same three nodes: `1128,630:3 216,1074:3 40,1110:3`.
- C++ was timed with a small program outside of the repository, which calls the library of the gate: 0.5 s to warm up, then the median of 50 samples of 100 searches.
- The machine was not quite alone: about 14 % of the processor was busy with other work. The medians of the runs differ by 11 % in Blood and 3 % in C++.

## Verdict

Clean for this stage: 4 findings, all low, none high or critical. Nothing has to be corrected before the end, and the gate does not have to run again. Findings 1 to 3 go to "Open points" of `migration/blood/ws-11-world.md` and the open task in `tasks.md`. Finding 4 is corrected. No wrong version needs a new test.

With T572 measured, these say otherwise and need the numbers: `migration/blood/02-test-parity.md:156` ("no result is written down yet") and `migration/blood/ws-11-world.md:17` ("Not measured").
