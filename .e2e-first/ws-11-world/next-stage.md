# How to run the next stages

Agreed with the user on 2026-12-28, after stage 6 took 7 hours. Tests before any code took 1 h 51, the reviews 1 h 34, and the vectors at the end 1 h 31.

## Tools

- `blood/check.sh` runs all guarded Blood tests in five parts at the same time, four of them in copies of the checkout below `build/blood-check/copies`, and `full` runs independent steps at the same time.
- `blood/e2e/only.py` runs single sections of the vectors in 1 to 4 s. The variable `WORLD_SECTIONS` tells `blood_vectors` which ones.

## Each stage

1. Start the build of the C++ engine in the background at once, one time for the stage.
2. Cut the stage into slices, for example loader, changes of stats, derived stats, levels.
3. For each slice write the C++ generator first, compile only `blood_vectors` (1 to 2 min, one time per slice), and run its sections. Then write the Blood tests from this output. Values that are only read from C++ are the exception and are marked.
4. The code of a slice starts when its tests fail for the right reason, while the tests of the next slice are written.
5. The review of a slice runs while the next one is written. The test coder tries the usual wrong versions before that: a rule left out, two cases exchanged, a state that stays, a limit off by one.
6. During the work run only the affected test files, and the full gate before each commit. Share one world between cases where the state can be reset.
7. Joining two stages needs tests first too: 14 of 16 wrong versions survived there.

Stages 9 and 10 can run at the same time in separate containers. Plan time to join them.

Not to be cut: values from C++, wrong versions, the independent review, and the memory guard in the full run.
