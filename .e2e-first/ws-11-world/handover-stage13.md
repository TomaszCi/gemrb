# Handover: the rest of stage 13 of WS-11

Written on 2026-12-31 at 09:35 UTC. The stage stopped here because the user asked for it, not because of a problem.
How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). This file has only the state and what is left.

## The prompt

```
/e2e-first the rest of stage 13 of ws-11-world (corrections of review round 1, then 2.13.10 to 2.13.12, 2.14 and 2.15).
First `git fetch origin`, then read `migration/blood/stage.md` and `.e2e-first/ws-11-world/handover-stage13.md` on the
branch TomaszCi/ws-11-stg13 and follow them. auto.

Branch: stay on TomaszCi/ws-11-stg13 and go on from its last commit. Do not move it to origin/blood-migration and do not
make a new branch: its commits are this stage. If this workspace has another branch, check out origin/TomaszCi/ws-11-stg13.

The rules for this stage:
- One agent at a time writes or runs commands. The second checkout starts with WS-12.
- "Left over from stage 12" in migration/blood/ws-11-world.md is a later task. Do not correct it here.
- If a tick differs because Blood corrected a defect of C++, do not bring the defect back and do not change the C++ engine.
  Record it as a known difference with its D number, and list which defects would need the same fix in C++.
- Run vectors_e2e.py and only.py with `ulimit -n 524288`.
- Safe removal, see "Commands" in stage.md: no rm -rf with a variable in the path. Put it into the brief of every agent.
  Build no watchdog for commands that wait.
- Do not archive the change and do not merge. Task 4.1 is mine.

In the last message, compare the time of each phase with stage 12: 568 minutes in all, 312 for the slices, 137 for
corrections after review round 1, 65 for the gate. The times up to now are in the handover.
```

## State

- All four slices are done: the tick of an area, the tick of the game with resting actors and weather, the traces, the checks.
- T627 is equal to C++ in all ticks. T628 is equal to the end, with only D910 undone by the test (tick 252). T629 passes: 22 MB after 2000 and after 20000 frames.
- Review round 1 is done: 11 findings, all low. 35 of 40 wrong versions were caught. The other 5 (a6, a23, b3, e1, f1) have tests now, and a run shows that these catch them.
- The tests for the corrections are written. **Two tests of `blood/world/tick_tests.blood` fail on purpose** until the code is corrected:
  - "T723 who leaves in his own turn takes no step in the old area" (line 583), finding 1
  - "T724 a picture skips those who have gone to another area (D1003)" (line 798)
- `blood check` is clean, and all other tests of `blood/world` passed. In one run of the whole package the test of D994 went over its limit of 30 s, and passed alone in 12 to 15 s. D840 and "T593 sober after a part of a rest" did the same in a copy. `blood/check.sh` has a limit of 180 s.
- The part `world` of `blood_vectors` equals `world.txt`, `world_ticks.txt` and `known_differences_world.txt` line by line. The whole `vectors_e2e.py` has not run since the last change of the generator. No committed line of these files has changed since `a7664fc0d` (0 deletions).
- The C++ build is in `build/blood-check/cpp` of the worktree `/home/dev/orca/workspaces/gemrb/ws-11-stg13`. In another workspace it has to be built again (8 min) before the gate.

## What is left, in this order

1. **Implementation coder, corrections of round 1.** Then all tests of `blood/world` pass.
   - Finding 1: after his turn, an actor takes no step if he is not in the area that runs (`Map.cpp:659`). The check belongs in `run_actor` of `tick.blood`, which has to know the area. It must not stand before the whole `advance_actor`: a backoff still counts down (`Map.cpp:530`).
   - D1003: `hibernate` of `draw_list.blood` skips whoever is not in this area any more, also one without any area.
   - Finding 5: `leave_area` in `world.blood:265` is `priv` again. The sentence under "Who else changes" in slice 1 of `design.md` goes too.
   - Tick nothing before the tests pass. Commit and push.
2. **Documents, task 2.14**, one agent without code. What belongs to it is in `tasks.md`. Do it before the gate, as T625 reads `blood/AGENTS.md`. `next-stage.md` still has the text for stage 13 and is replaced with what WS-12 needs, for example:
   - points 12 and 13 under "Unsure" in "Stage 13" of `design.md` (chance to hit of diseases and level drain)
   - `update_timer` calls `refresh_effects` for each actor, and WS-12 has only what is inside of `Effects.apply_all`
   - `Effects.clean_up` is called in the tick of an area, also for bodies
   - the rows "To" of the table "Where stage 13 ends"
   - from WS-12 on two agents may write at the same time, see `stage.md`
   - the next free numbers are R329, T726 and D1004: search before use
3. **Gate, tasks 2.13.11 and 2.15:** finish the C++ build alone, then `blood/check.sh full` once. After a failure repeat that step and the ones after it.
4. **Review round 2, task 2.13.10**, a new reviewer, who reads while the gate runs. Subject: the corrections of round 1 and the code they touch, `git diff 8043c05ec..HEAD`. At most 15 wrong versions after the gate, from "Rules that were not tried" in `review-stage13-1.md`, and `>=` for lightning and snow. The five survivors are caught already and do not run again. Only **high** findings are corrected. All others become rows under "Open points" in `migration/blood/ws-11-world.md` and one open task in `tasks.md`.
5. **End:** tick 2.13.10 to 2.13.12, 2.14, 2.15 and 3.1, not 4.1. Table of the times in `log.md`. `openspec validate ws-11-world --strict`. Commit, push, last message.

## Times up to now

| Phase | From, UTC | To | Minutes |
|---|---|---|---|
| Plan, first C++ build and vector run | 12-30 20:14 | 20:30 | 16 |
| Four slices, vectors and tests | 20:30 | 12-31 08:17 | 186 (57, 50, 37, 42) |
| Four slices, implementation | 21:27 | 23:25 | 31 (14, 10, 7, 0) |
| All vectors after the last slice, order of the sections | 08:17 | 08:28 | 11 |
| Review round 1, wrong versions | 08:28 | 08:45 | 17 |
| Tests for the corrections of round 1 | 08:45 | 09:31 | 46 |
| **All up to now** | | | **307** |

- Not counted: 490 minutes from 23:38 to 07:48. For 488 of them a command of an agent waited for a permission of the user (safety check "dangerousRemoval"), and 2 went to a login that had expired.
- The reading of round 1 and three runs with `--guard` (13 min each) went on beside the test coders.
- The corrections of round 1 are open: their implementation counts to these 46 minutes. Stage 12 took 137 for both.
- For the table by kind of work (model, build, tests, wrong versions, waiting), the transcripts of this session are in `/home/dev/.claude/projects/-home-dev-orca-workspaces-gemrb-ws-11-stg13/fe93ceb3-98ca-4e6c-9cc1-8c2f5315b921.jsonl` and the folder of the same name.

## For the last message

**Defects that Blood corrected in this stage:** D999 (rain ends soon after each new hour), D1000 (a trap in the area that somebody has left), D1001 (the last member leaves the party), D1002 (view at the corner), D1003 (resting actors who have left). D999 and D1000 were seen in a run of C++, the others are read.

**Defects of Blood that the traces and tests found:** `combat_details` kept the old base of the chance to hit (T628, tick 249), and `update_timer` left out `RefreshEffects`, which a filter in the test of T712 had hidden. Both are corrected.

**Open points for the user**
- Should D910 also be corrected in C++? The trace reaches it. D921, D922, D842 and D845 are not reached by these traces, but can be by other fights and journeys. The live comparison of WS-16 needs the answer.
- The unsure points at the end of "Stage 13" in `design.md`. Point 9: the near thunder can never come, as nothing in C++ sets `WB_INCREASESTORM`.
- "Left over from stage 12" is untouched. No tick of the traces reaches it.

**Decisions taken for the user:** the rows of stage 13 under "Decisions" in `proposal.md`. Dropping areas that nobody needs (`DelMap`) is left to WS-14.

**Known weakness:** most of the new `known(...)` lines in older tests only compare a committed section with a copy of it. They keep T626 honest and say nothing about Blood.
