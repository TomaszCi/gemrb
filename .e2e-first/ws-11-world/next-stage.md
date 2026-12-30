# How to run the next stages

Agreed with the user on 2026-12-28, after stage 6 took 7 hours. Tests before any code took 1 h 51, the reviews 1 h 34, and the vectors at the end 1 h 31.

## Tools

- `blood/check.sh` runs all guarded Blood tests in five parts at the same time, four of them in copies of the checkout below `build/blood-check/copies`, and `full` runs independent steps at the same time.
- `blood/e2e/only.py` runs single sections of the vectors in 1 to 4 s. The variable `WORLD_SECTIONS` tells `blood_vectors` which ones.
- `blood/e2e/mutants.py <list>` tries wrong versions in a copy. The format of the list is at the top of the file. Do not write another runner.

## Each stage

1. Start the build of the C++ engine in the background at once, one time for the stage, with the options of `cpp_build` in `blood/check.sh`. They keep link-time optimization on: without it, `world_ticks.txt` differs (tried in stage 8).
2. Cut the stage into slices, for example loader, changes of stats, derived stats, levels.
3. For each slice write the C++ generator first, compile only `blood_vectors` (one time per slice), and run its sections. Collect all mistakes of a run before the next compilation, as each one compiles all vectors again. Then write the Blood tests from this output. Values that are only read from C++ are the exception and are marked.
4. The code of a slice starts when its tests fail for the right reason, while the tests of the next slice are written. Do not write the tests of all slices first: in stage 7 all 72 were
   finished before the code, and 35 failed on it because of mistakes in their helpers and fixtures. Run the tests of the first slice against its code before the third slice starts, and correct shared helpers then.
   Each slice gets a new test coder and a new implementation coder. They read the contract in `design.md`, the helpers and the code of their slice, not the history of the others.
5. The review of a slice runs while the next one is written. The test coder tries the usual wrong versions before that: a rule left out, two cases exchanged, a state that stays, a limit off by one.
6. During the work run only the affected test files, without `--guard`, and the full gate before each commit. Share one world between cases where the state can be reset.
   - At the end of a slice, one role that the orchestrator names runs all of `blood/world` once with `--guard`. The others read its log and do not run it again, unless the code changed since.
   - If a failure looks like a mistake of a test, the implementation coder reports it to the test coder at once, with the line of C++ or of the vectors that shows it, and goes on with other failures.
     No collecting, and no corrected tests in a private copy: in stage 7 the test coder had to judge all 35 again.
7. Joining two stages needs tests first too: 14 of 16 wrong versions survived there.

Stages 9 and 10 can run at the same time in separate containers. Plan time to join them.

Not to be cut: values from C++, wrong versions, the independent review, and the memory guard in the full run.

## Limits for wrong versions

Added on 2026-12-30. In round 1 of the review of stage 7, 55 of 74 minutes were waiting for 183 runs, and the fixes took 45 more.

- At most 40 wrong versions for each review round, in one list. `mutants.py` refuses more.
- Choose rules whose mistake a player would notice or that change the random draws. One version for each rule. Leave out texts, sounds and what is equivalent.
- The test coder hands over the list of versions that were tried. The reviewer does not repeat them.
- Name in `first` the test that should notice the version, the fastest one if there are several. In `tests`, name only files that can notice it.
- After a fix, run only the versions that survived, once, when all tests pass again. `mutants.py` needs passing tests.
- Start the list in the background and read the code meanwhile. Do not wait with `sleep`.
- The report says which rules were not tried.

## Helpers of tests

Added on 2026-12-30. In stage 8, 29 tests of the first three slices failed on correct code, all because of helpers and setups, and each time a run of all of `blood/world` was lost.
In the fourth slice the test coder tried the tests against a throwaway version of the code in a copy, which found five such mistakes before the handover, and all tests passed on the first run of the port.
Do that in each slice, and delete the copy afterwards.

## Lessons of stage 12

Added on 2026-12-30.

- Trying the tests on a throwaway version paid off: no expected result was wrong in the four slices. Only one helper was wrong (T692), as one of the 1202 tests outside of the affected files used it. Before a helper changes, search for all files that use it.
- `blood_vectors` was compiled 3, 2 and 3 times in slices 2, 3 and 4 instead of once, as the generator had wrong names and setups. Check the syntax, and check the names of stats and files against the C++ code first.
- A helper of a test that copies the world is cheap without `--guard` and up to 100 times as slow with it. The test coder runs new tests with such a helper once with `--guard`.
- Defects of C++ are corrected and not copied since this stage. Ask for them in the plan already: the correction of 21 defects after the review took 2 h 17 min, as 21 finished tests had to change.
- A correction can bring new mistakes: two of the six findings of round 2 are such. Try each correction with the value 0, with a nested case and through the caller that the game uses.

## What stage 13 needs from stage 12

- `show_portals` (`compound_animation.blood`) has no caller yet. Stage 13 calls it where the area is drawn or updated.
- The weather, which uses `Particles`, belongs to stage 13.
- The rule about defects in the briefs: a plainly wrong result is corrected, gets a D number, a run of C++ as a known difference and a test. What is unsure is ported and listed for the user.
- Free numbers start at R326, T720 and D999. Search for them first.

## What other work needs from stage 12

- WS-12: `ImmuneToProjectile` never says yes in C++, as `RefreshEffects` empties the list (`Actor.cpp:2677`).
- WS-13: walking to a dead target of a spell takes the answer "needs no distance" (D996). A cast at a region or a door does nothing at its end (`Scriptable.cpp:1298`).
- WS-16: the palette of a `CellPart` does not count for pictures of 32 bits. A real pause needs `GlobalTimer::Freeze`, which Blood does not have.
- Open findings of `review-stage12-2.md`: a projectile jumps ahead after a pause, a dialog or a fade (1), a nested animation ends the outer one (2), flames of speed 0 crawl (3), and missing tests for D994, D989 and D991 (5, 6).
- Open points for the user: 1 to 11 in `review-stage12-1-defects.md`, 12 to 14 in `review-stage12-2.md`.

## Gate, learned in stage 12

- Run the whole world part of `blood_vectors` once after the last slice, not only single sections: a new step name took one of older sections, and new sections stood in another order than the generator writes them. Both came out only in the gate. `vectors_e2e.py` stops at the first file that differs, so a second mistake stays hidden.
- Line 522 of `known_differences_world.txt` (`SPWI105 1 0 -1 crash`, D903, `WorldVectorsBooks.h:1076`) is not stable: C++ reads outside of its memory (`Spellbook.cpp:748`), and 8 of 200 runs did not crash. If only this line differs, run the step again. The case needs a check without a crash.
