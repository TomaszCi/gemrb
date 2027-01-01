# What the stages after stage 4 of WS-12 need

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 4 is on the branch `TomaszCi/ws-12-stg-4`. The next stage starts from `origin/blood-migration` after the user has merged it.

**Stage 7 comes next**, since the plan of 2027-01-01 (`migration/blood/03-phases.md` on `blood-migration`). Stage 5 (`IWDOpcodes.cpp`) waits for phase 3 and stage 6 (`PSTOpcodes.cpp`) for phase 4.
From now on nothing is ported that only the enhanced editions reach, and new vectors use the original games only. Stage 4 was planned before this rule and has some of it.

**The upgrade of Blood to 0.0.30** (`openspec/changes/blood-0-0-30`) comes after stage 7. All of WS-12 up to there runs with 0.0.23.

Times of the stages 1 to 4: in `log.md`.

## Stage 7: ticks with effects, and the files of BG1 and BG2

- What and how: `openspec/changes/ws-12-effects/design.md`, "Stage 7". Tests, and only what they show gets corrected. Its slices are not planned yet.
- It needs the files of BG1 and BG2 in the container. Without them the tests with the tag `game` skip themselves, and the stage is not done.
- First the list of the known differences that the ticks reach. Stage 4 adds D1070 to D1094 and D1172 to D1180 to it.
- These files can settle what stage 4 could not:
  - open point 142: do the four `action.ids` have `StartCutScene`?
  - open point 143 and finding 1 of review 2: does a file have an `ApplyEffect`, a curse or a repetition with `ProjectImage` inside?
- Task 2.4.16 (open points 139 to 143, and a test for `k03` and `k04`) can go with it.

## Numbers

- Next free: R359, T827, D1181, and 144 for an unsure result. Search before use.
- D1095 to D1102 are for stage 5, read and not run. Its planner confirms each one. D1103 to D1114 are free for it, and D1135 to D1144 for stage 7.

## How an opcode is added (stages 5 and 6)

- `design.md`, "Data model": the shape of a handler and the rules for nested calls. Examples: `blood/fx/stats.blood` for a handler that changes a stat, `blood/fx/states.blood` for a
  state, `blood/fx/harm.blood` for one that hurts, `blood/fx/spells.blood` for one that casts, `blood/fx/contingencies.blood` for one that casts and stays.
- Helpers in `blood/fx/stats.blood`: `change`, `set_to` and `by_timing` for stats, and `keep` to write the effect back before a nested call.
- **A handler whose work can refresh its own target** calls `end_entry` first if it ends, or `hold_entry` if it stays (the queue writes it back). The entry then has the mark `is_working`, and the
  nested refresh passes it over. So what ends the entry meanwhile wins. The table "The handlers that refresh" in `design.md`, "Stage 4", is the model: make one for stage 5 while planning.
- What stands behind such an entry in the list works twice in that refresh, as in C++ (open point 137).
- Permanent effects that change the base again in each refresh are D1029 and here D1101.
- One arm in `dispatch` (`blood/fx/dispatch.blood`). `not_ported` there has 138 names, all of the Icewind Dales and of PST.
- Stats 125 and 202 are cut to 255 by the actor (`Actor.cpp:1504`), so a value above that in a handler is lost (D1077, D1177).
- Vectors: `blood/e2e/WorldVectorsOpcodes.h` with one common line form, `Changed` and `check_opcodes` in `opcode_stats_tests.blood`. The cases need the timings 3, 4 and 7 besides 0, 1 and 9.
- `LastWorld(game)`, in Blood `last_world`, has stand-ins for what stage 5 brings: the eyes, `DeathWard` and `Bane`. They go as their handlers come.

## What waits for stage 5

| What | Where |
|---|---|
| the single eyes. SevenEyes (8528) is done, and what each eye does is in `IWDOpcodes.cpp` | `design.md`, "Stage 4", "What waited for stage 4" |
| `BleedingWounds`: SlowPoison changes the wounds in the list already, and the handler that reads them comes now. Its kind 2 is one point every n seconds | D1086, open point 134 |
| the bonus of the shield from spells | `combat_tests.blood:113` |
| `World.summon` for IWD | `design.md`, "Stage 3" |
| the bit of an eye goes into the base and stays | open point 115 |
| what needs `SeeCore` (IWD 1556, 2940) asks `Scripts.check` until WS-13 | |

## What stage 4 taught

- The test coder of a slice took 50 to 77 min, its code 11 to 31 min. The tests of the next slice beside the code and the guarded run save time, but all runs share one lock, so the longer the queue, the less.
- A second checkout for the next slice gave conflicts in the documents at the second merge. One checkout is enough.
- The table of the handlers that refresh paid off again: each wrong version for a handler in it was caught (32 of 32 in the slices 1 to 4).
- Wrong versions in parts of 8 leave the lock free in between, so a coder can build beside them.
- The plan had wrong sentences again (D1090, the games of five opcodes, D1091 for traps, slow poison for wounds), found by the run of C++ or by reading. Run the vectors before believing the plan.
- Finding 9 of the review: a correction went too far, as C++ was right for short names. Check also the cases in which C++ is right.

## For the user

- Level drain makes hitting harder in all games (D1056). It is built that way. The user can still change this.
- The open points 104 to 143 are kept, see `migration/blood/ws-12-effects.md`.
- Stage 7 needs the files of BG1 and BG2 in the folder that the tests with the tag `game` use. It is absent in this container.
