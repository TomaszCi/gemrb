# Review 2 of stage 9, `ws-11-world`

Verdict: no critical and no major finding, and no defect in the production code. Two minor test findings are new. All findings of round 1 are settled, 4 with a gap in the tests (finding 17).

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`, unless a longer path is given.
"Run" means that I ran the Blood code. No C++ was built.

## Findings

### Minor

16. **test, minor: no test reads the section "first area with quick slots" of `world.txt`, and its comment is out of date.**
    - `blood/e2e/WorldVectors6.h:1375` says that stage 8 brings the quick slots. But `World.set_equipped_quick` (`party.blood:584`, C++ `Scriptable/Actor.cpp:9408`) is there since stage 9, and T660 names the quick weapons.
    - The section has 120 lines of C++ for IWD2, with the usual quick slots and with an empty one. `party_tests` compares only the section "first area", for creatures without quick slots.
    - Run: I compared all 120 lines in my copy, and Blood gives the same. So only the test is missing. The test of T591 for "first area" needs a loop over the two kinds of quick slots.

17. **test, minor: nothing tests D878.** `inventory.blood:1121`, C++ `Inventory.cpp:2094`. No test names the number, and none charges an item whose counter is 65535.
    - Run: a version that cuts the sum to 16 bits, as C++ does, passes "T662 a rest charges items" and all 24 tests of `inventory_tests`.
    - The code is right: WWAND with 65535 in the second counter has 3 after `charge_items` with 1 hour. One case with this input is enough.

## Findings of round 1

| Finding | State |
| --- | --- |
| 1 `enforce_usability` without an area | settled, the test compares the whole state |
| 2 rules without a test | settled: each survivor is caught now, except w2, which no table of the repository can show |
| 3 D885, 5 D888 | settled, the texts agree with code and tests |
| 4 charging above 65535 | settled as D878, but see finding 17 |
| 6 sections that lose lines | settled, each section has its number of lines |
| 7 `worn_types` | settled, it is gone |
| 8 stock of 0 | settled by decision: it stays as in C++. The design says that the caller limits the count |
| 9 critical items without room | settled. The new test has 11 cases, with pile, area, place, texts and voice |
| 10 rules of slice 4 without a test | settled, all five are caught |
| 11 `refresh_attacks` | settled, the comment is there |
| 12 D876 and D895, 13 and 14 D897 | settled. D876 is gone and nothing refers to it |
| 15 value typed by hand | settled, the test looks the sword up in the lines of C++ |

## Wrong versions

One change at a time in my copy, with the tests for that code.

| Change | Result |
| --- | --- |
| Part B: R2, R3, R4, 21, 22, 23, 25, 40, 50, 72, 75 | all caught |
| Part A: i2, i3, i5, i7, i12, i14, i21, c1, w4, s1, s2 | all caught by the file for their code |
| Part A: i8 color of the weapon, c2 looking on after a merge | caught by `equipment_tests` |
| Part A: w2 the value for a row that is not there | survived. It counts only for a table whose default is a number other than 0 |
| N1 charging cuts to 16 bits | **survived**, finding 17 |
| N2 three weapon slots empty the fourth | caught |
| N3 the fists keep the ability in `set_equipped_quick` | survived, but it is no difference: `wield` sets it to 0 for the fists |
| N4 room for a part of a stack counts as room | caught |

29 changes, 26 caught, 3 survived. Only N1 is a gap.

## Checked and right

- The new tests assert what they claim. I read the C++ functions that they name for treasure tables, quick weapons, attacks, stars, expiry, keys, container pictures and the weapon picture, and the expected values follow from them.
- The texts of D877 to D899 agree with the code. D877 has no test of its own, and its `shortcut:` comment in `stores.blood` says the same as its text.
- R253, R254 and R290 agree with the tests of T607 to T609 and T660 to T663.
- I found no debug code, no dead code, and no comment in the code of `blood` that calls stage 9 future or names its slices.
- The logs of the full run show 1218 of 1218 tests passed under the guard. In my copy, `container_tests` passes unchanged. The copy has no changes after the review.

## Matters of taste

- `design.md:872` still explains D895 as "a missing row, or a stack of 0". The proposal also names a list that does not exist.
- `equipment_tests.blood:948`: "Items elsewhere last until somebody goes there" is not exact. They go at the next change of the hour in that area.

## Not checked

- The C++ side of the "read from C++" values was read and not run.
- The full run was not repeated. I saw only its logs.
- The cost of `refresh_attacks` was not measured again.
- Random or broken item and store files were not tried.
