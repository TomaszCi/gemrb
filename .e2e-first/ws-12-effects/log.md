2026-12-31 14:01 UTC stage 1: branch TomaszCi/ws-12-stg-1 from origin/blood-migration, C++ build started, probe of the pattern started. The user switched to mode auto: no stop after the plan, the recommended option in doubt
2026-12-31 14:10 UTC stage 1: C++ build done, the oracle runs on the untouched state
2026-12-31 14:26 UTC stage 1: oracle passed on the untouched state. The probe and three surveys are done (probe-report.md, survey-*.md), the pattern works. The planner starts
2026-12-31 14:44 UTC stage 1: plan written (4 slices, R329 to R338, T726 to T744, D1004 to D1017), checked by the orchestrator against C++, approved by mode auto. Slice 1, vectors and tests start
2026-12-31 15:16 UTC stage 1: slice 1 vectors and tests done in 31 min: 18 of 19 new tests fail on an assertion, D1018 is new and was checked by the orchestrator. The implementation of slice 1 starts, and beside it the test coder of slice 2 in ../ws-12-next
2026-12-31 15:26 UTC stage 1: slice 1 implemented in 10 min, 1292 tests of world and formats pass without --guard. The guarded run starts in a clone
2026-12-31 15:39 UTC stage 1: the guarded run of slice 1 passed, pushed
2026-12-31 16:00 UTC stage 1: slice 2 vectors and tests done in 44 min (13 of them waiting for the lock), beside slice 1. D1019 is new and was checked by the orchestrator. Merged into the branch of the stage
2026-12-31 16:01 UTC stage 1: the merge of the -next branch had one conflict, two ticks next to each other in tasks.md. By stage.md the rest of the stage goes on in one checkout. The second checkout saved about 25 min. The implementation of slice 2 starts
2026-12-31 16:10 UTC stage 1: slice 2 implemented in 9 min, 1302 tests of world, fx and formats pass without --guard. The guarded run starts in a clone, the test coder of slice 3 reads and writes beside it
2026-12-31 16:21 UTC stage 1: the user decided the unsure results 7, 8, 13, 14 and 17 of the queue: 8, 13 and 17 are corrected (D1145 to D1147), their tests join slice 3
2026-12-31 16:25 UTC stage 1: the user decided that number 5 stays as in C++, so D1148 was dropped before any code. The guarded run of slice 2 passed with 1680 tests, pushed
2026-12-31 16:42 UTC stage 1: slice 3 vectors and tests done in 31 min with D1145 to D1147, three compilations. D1148 is new (an effect without a name ends C++ when resisted). The implementation of slice 3 starts
2026-12-31 16:51 UTC stage 1: slice 3 implemented in 9 min with D1145 to D1147, 1317 tests of world, fx and formats pass without --guard. The orchestrator compared the queue with C++. One lint warning in effects_tests.blood:607 goes to the test coder of slice 4. The guarded run starts
2026-12-31 16:58 UTC stage 1: review round 1 has read slices 1 to 3 beside the test coder of slice 4: 11 findings, 1 medium and 10 low, no difference from C++ that the three opcodes can show. 30 wrong versions are written, not run. Finding 1 goes into T743, the others wait until slice 4 is done
2026-12-31 17:04 UTC stage 1: the guarded run of slice 3 passed, pushed
2026-12-31 17:37 UTC stage 1: slice 4 vectors and tests done in 45 min, one compilation: 8 new tests fail on assertions. D1149 is new, unsure results 23 to 27 are listed. The sections of the stage stood in another order than the generator writes them; they are moved to their place, and no line of blood-migration changes. The implementation of slice 4 starts
2026-12-31 17:39 UTC stage 1: the user decided that the unsure results 23 to 27 stay as in C++
2026-12-31 17:48 UTC stage 1: slice 4 implemented in 11 min, 1325 tests of world, fx and formats pass without --guard. The orchestrator compared it with C++. The guarded run starts, the review of slice 4 reads beside it, then the wrong versions run
2026-12-31 18:01 UTC stage 1: the guarded run of slice 4 passed, pushed. The wrong versions of round 1 run
2026-12-31 18:12 UTC stage 1: review round 1: 19 findings, 1 medium and 18 low, 40 wrong versions in 10 min, 33 caught, 7 survived (q10, s3, s4, s5, s7, s8, s10), all missing tests. D1150 and D1151 are new. Tests for the corrections start
2026-12-31 18:41 UTC stage 1: tests for the corrections of round 1 done in 29 min: 6 fail on assertions, all six survivors are caught. D1152 is new (the 15 for specialists has the wrong sign when a spell is learned), checked by the orchestrator, its test is written now
2026-12-31 19:07 UTC stage 1: the tests for D1152 are done. 8 tests fail on assertions until the corrections: T733, T735, T737, T739, T743 and three of T696. The implementation of the corrections starts
2026-12-31 19:15 UTC stage 1: the corrections of round 1 are done in 8 min, 1339 tests of world, fx and formats pass without --guard. The orchestrator compared them with C++; one gap goes to stage 2 (a handler that gives its effect a new timing). The guarded run, the C++ oracle and the survivors run
2026-12-31 19:32 UTC stage 1: review round 2: 9 low findings, no high one, 15 wrong versions in 5 min, 13 caught, 2 survived (u11, u15, missing tests). All go to the open points and task 2.1.14. The six survivors of round 1 are caught, the oracle passed on everything
2026-12-31 19:43 UTC stage 1: the guarded run of the corrections passed, pushed. The gate runs
2026-12-31 20:09 UTC stage 1: the gate passed: C++ build, `blood/check.sh full` (1717 tests with --guard, 9 slow ones, the oracle, 8 of 8 C++ tests, host_e2e). Stage 1 is done

## Times of stage 1

From 14:01 to 20:09 UTC, 6 h 8 min. Rounded from the lines above. Some parts ran beside each other, so the parts add up to more.

| Phase | Tests and vectors | Code | Guarded run |
|---|---|---|---|
| C++ build, oracle, probe, surveys | | 25 min | |
| plan | | 18 min | |
| slice 1 list | 31 | 10 | 13 |
| slice 2 resistances | 44, beside slice 1 | 9 | 15 |
| slice 3 queue | 31 | 9 | 13 |
| slice 4 services | 45 | 11 | 13 |
| corrections of round 1 | 55, with D1152 | 8 | 13, after the oracle (9) |
| gate | | | 25 |

Wrong versions: 40 in 10 min, 6 again in 2 min, 15 in 5 min.

## Stage 2

2026-12-31 20:15 UTC stage 2: branch TomaszCi/ws-12-stg-2 from origin/blood-migration, mode auto. The C++ build runs, the planner starts beside it
2026-12-31 20:32 UTC stage 2: C++ build done, the oracle runs on the untouched state. The plan is written (4 slices, R339 to R345, T748 to T774, D1020 to D1044 and D1153, unsure 30 to 51), checked by the orchestrator against C++, approved by mode auto
2026-12-31 20:32 UTC stage 2: oracle passed on the untouched state. Vectors and tests of the new timing (slice 1, first part) start
2026-12-31 20:57 UTC stage 2: vectors and tests of the new timing done in 25 min, two compilations: T748 fails as the effect stays ended (timing 11 instead of 4096), T749 and T735 fail on assertions. Unsure 52 and 53 are new. The correction starts
2026-12-31 21:00 UTC stage 2: the new timing is corrected in 3 min: only the queue marks an effect that ended by its time, and only such a one takes a live timing back. 56 tests of the four affected files pass. The orchestrator compared it with C++. The guarded run starts in a clone, the test coder of the rest of slice 1 beside it
2026-12-31 21:14 UTC stage 2: the guarded run of the new timing passed, pushed
2026-12-31 21:48 UTC stage 2: vectors and tests of the rest of slice 1 done in 48 min (14 of them beside the guarded run), two compilations: 15 new tests fail on assertions, 1241 pass. D1021, D1022, D1029, D1031, D1034 and D1039 were seen in the run. The limit of D1021 does not hold in IWD2. The implementation starts
2026-12-31 22:00 UTC stage 2: the rest of slice 1 implemented in 12 min, 1256 tests of world and fx pass without --guard. The orchestrator compared it with C++. D1154 and D1155 are new, their tests join slice 2. The guarded run starts in a clone, the test coder of slice 2 beside it
2026-12-31 22:14 UTC stage 2: the guarded run of slice 1 passed, pushed
2026-12-31 22:33 UTC stage 2: vectors and tests of slice 2 done in 32 min (14 of them beside the guarded run), three compilations: 15 tests fail on assertions. D1024, D1029 and D1034 to D1038, D1040 and D1155 were seen in the run. The implementation of slice 2 starts
2026-12-31 22:44 UTC stage 2: slice 2 implemented in 11 min, 1273 tests of world and fx pass without --guard. The orchestrator compared it with C++. D1156 is new, its test joins slice 3. Unsure 57 to 60 are new. The guarded run starts in a clone, the test coder of slice 3 beside it
2026-12-31 22:54 UTC stage 2: the user asked: when stage 2 is done, prepare the prompt for stage 3 and execute it right away. Still no merge, so stage 3 gets the branch TomaszCi/ws-12-stg-3 from TomaszCi/ws-12-stg-2 and not from origin/blood-migration
2026-12-31 22:59 UTC stage 2: the guarded run of slice 2 passed, pushed
2026-12-31 23:27 UTC stage 2: vectors and tests of slice 3 done in 42 min (15 of them beside the guarded run), four compilations: 14 tests fail on assertions. D1023, D1025 to D1029 and D1156 were seen in the run. The implementation of slice 3 starts
2026-12-31 23:45 UTC stage 2: slice 3 implemented in 17 min, 1290 tests of world and fx pass without --guard. The orchestrator compared it with C++. D1157 is new, its test joins slice 4. Unsure 61 to 65 are new. The guarded run starts in a clone. Beside it the test coder of slice 4, and review round 1 reads slices 1 to 3
2027-01-01 00:00 UTC stage 2: the guarded run of slice 3 passed, pushed. Review round 1 has read slices 1 to 3: 9 findings, 2 medium and 7 low, 28 wrong versions written, not run. Finding 1 becomes D1158 (a dispel that takes a magic weapon dispels twice), finding 6 stays (a permanent slowness ends a haste and then slows, as a limited one does in C++). The corrections wait until slice 4 is done
2027-01-01 01:10 UTC stage 2: vectors and tests of slice 4 done in 83 min (15 of them beside the guarded run), three compilations: 21 tests fail on assertions, 13 new ones and 8 older ones that lose a stand-in layer. D1030, D1032, D1033 and D1043 were seen in the run. The color of a weapon's glow is packed in another order than its handler reads (Item.cpp:238), which becomes D1159 with the corrections of round 1. The implementation of slice 4 starts
2027-01-01 01:24 UTC stage 2: slice 4 implemented in 16 min, 1305 tests of world and fx pass without --guard. The orchestrator compared it with C++. Unsure 66 to 70 are new. The guarded run starts in a clone, and beside it review round 1 reads slice 4
2027-01-01 01:30 UTC stage 2: review round 1 has read slice 4: 5 findings, 2 medium and 3 low, 12 wrong versions. Findings 10 and 11 become D1160 (a delayed magic weapon never ends) and D1161 (a delayed removal takes more than one thing, open point 70). The corrections start with their tests, beside the guarded run
2027-01-01 01:40 UTC stage 2: the guarded run of slice 4 passed (1787 tests), pushed. The vectors are compared with C++, then the 40 wrong versions of round 1 run
2027-01-01 02:04 UTC stage 2: vectors_e2e.py passed (6 tests, 599 s). Wrong versions of round 1: 33 of 40 caught, a07, a12, a15, a24, a26, b09 and b11 survived. The reviewer expected all but b11. The test coder of the corrections gets them
2027-01-01 02:20 UTC stage 2: the tests for the corrections of round 1 are done in 48 min (most of it waiting for the guarded run and the wrong versions), two compilations: 8 tests fail, each on its finding. C++ shows D1158, D1159 and D1161 in the run, D1160 would end it. a07, a12, a24, a26, b09 and b11 are caught now, a15 changes nothing that anybody sees. The implementation of the corrections starts
2027-01-01 02:29 UTC stage 2: the corrections of round 1 are implemented in 9 min, 1316 tests of world and fx pass without --guard. The survivors run again, and review round 2 reads beside them. Then the gate
2027-01-01 02:34 UTC stage 2: review round 2: 5 low findings, no high one, 15 wrong versions written. Two are texts and corrected, three are gaps in tests and go to the open points and task 2.2.14
2027-01-01 03:02 UTC stage 2: the six survivors of round 1 are caught. The gate passed: C++ build, `blood/check.sh full` (1798 tests with --guard, 9 slow ones, the oracle, 8 of 8 C++ tests, host_e2e). The wrong versions of round 2 run
2027-01-01 03:08 UTC stage 2: 14 of the 15 wrong versions of round 2 are caught. c08 survived (of two equal poisons or diseases the first one works and not the last, D1025 and D1026): a missing test, added to task 2.2.14. Stage 2 is done. Stage 3 starts right away on TomaszCi/ws-12-stg-3

## Times of stage 2

From 20:15 to 03:08 UTC. In minutes, rounded from the lines above. Some parts ran beside each other, so the parts add up to more.

| Phase | Tests and vectors | Code | Guarded run |
|---|---|---|---|
| C++ build, oracle, plan | | 17 | |
| slice 1, new timing | 25 | 3 | 14 |
| slice 1 stats | 48, 14 of them beside the guarded run | 12 | 14 |
| slice 2 states | 32, 14 beside | 11 | 15 |
| slice 3 harm | 42, 15 beside | 17 | 15 |
| slice 4 things | 83, 15 beside | 16 | 15 |
| corrections of round 1 | 48, most of it waiting for the oracle and the wrong versions | 9 | in the gate |
| gate | | | 28 |

Wrong versions: 40 in 14 min, 6 again in 4 min, 15 in 5 min. The oracle took 10 min.

## Stage 3

2027-01-01 03:08 UTC stage 3: branch TomaszCi/ws-12-stg-3 from origin/TomaszCi/ws-12-stg-2 (ca61f250c), as nothing is merged yet, mode auto. The C++ build and the oracle are those of the gate of stage 2, which ran on the same code an hour ago, so neither runs again. The planner starts
2027-01-01 03:29 UTC stage 3: the plan is written in 20 min (5 slices, R346 to R352, T775 to T802, D1045 to D1069 and D1162 to D1166, unsure 74 to 97), checked by the orchestrator against C++ for D1047, D1052, D1057, D1060, D1062, D1064, D1067, approved by mode auto. Vectors and tests of slice 1 start
2027-01-01 04:32 UTC stage 3: vectors and tests of slice 1 are written in 62 min (3 builds of the generator). 15 tests fail on the stubs, 1317 pass. With a throwaway port all 1332 pass. New: D1167 (seen in the run), open point 98. The sentence of T799 was wrong, each of the two effects works once. The implementation starts
2027-01-01 04:43 UTC stage 3: the code of slice 1 is written in 11 min, 1332 of 1332 tests of world and fx pass. Compared with C++ by the orchestrator. Lore may still fall below 0 in a level drain, as in C++: D1066 is about skills. The guarded run and the tests of slice 2 start
2027-01-01 04:58 UTC stage 3: slice 1 is pushed (649b00b95). Guarded run in a fresh clone: 1814 of 1814, exit 0. The commit after the clone only corrects line numbers in AGENTS.md
2027-01-01 05:15 UTC stage 3: vectors and tests of slice 2 are written in 31 min (1 build of the generator, 1 beside it). 13 tests fail on the stubs, 1332 pass, all 13 pass with a throwaway port. New: D1168 and D1169, both seen in the run, open points 99 and 100. Two sentences of the plan were wrong (D1057 with the flags 0, the bits of D1064) and are corrected. The implementation starts
2027-01-01 05:34 UTC stage 3: the code of slice 2 is written in 19 min, 1345 of 1345 tests of world and fx pass. Compared with C++ by the orchestrator, who took out a doubled line in explosion.blood. A dead target with the dice of a stone skin uses one roll more than in C++, which follows from D1048. No effects.ids names Bounce:SpellDec and Protection:SpellDec, so these two are only compared by reading. The guarded run and the tests of slice 3 start
2027-01-01 05:50 UTC stage 3: slice 2 is pushed (d13193b44). Guarded run in a fresh clone: passed=1827, exit 0
2027-01-01 06:45 UTC stage 3: vectors and tests of slice 3 are written in 71 min (2 builds of the generator, 7 of a variant that prints all lines). 19 tests fail on the stubs, 1345 pass, all 19 pass with a throwaway port. New: D1170, seen in the run. Wrong in the plan and corrected: GetCreature does not refresh. The implementation starts
2027-01-01 07:15 UTC stage 3: the code of slice 3 is written in 19 min, after an expired login had stopped the first try without any code. 1363 of 1364 tests of world and fx pass. T593 reached its limit of 30 s under load and passes alone: 20 s, as long as without this slice. Compared with C++ by the orchestrator. petrified and replace_creature also call end_entry, which the plan did not ask for. Not covered by a test: this, and ammunition beside another weapon in IWD2 (D1170). The guarded run and the tests of slice 4 start
2027-01-01 07:39 UTC stage 3: slice 3 is pushed (96325dd18). Guarded run in a fresh clone: 1846 of 1846, exit 0
2027-01-01 08:20 UTC stage 3: vectors and tests of slice 4 are written in 64 min of work beside the guarded run (3 builds of the generator, 4 of the variant with all lines). 12 tests fail on the stubs, 1364 pass, and all 1376 pass with a throwaway port. Wrong in the plan and corrected: the place of a moved target follows only in some ways (T801), and D1069 ends at a free place near the corner. No new difference. The test coder ran one syntax check outside of the lock. The implementation starts
2027-01-01 08:44 UTC stage 3: the code of slice 4 is written in 24 min, 1376 of 1376 tests of world and fx pass. Compared with C++ by the orchestrator. Without a test, only by reading: the place of a moved target at the start of a cast and for line projectiles, and MoveToArea if its area does not load. A text of a SRC file with is_variable is silent until WS-16 (marked as shortcut). The guarded run and the tests of slice 5 start
2027-01-01 09:01 UTC stage 3: slice 4 is pushed (4a71de092). Guarded run in a fresh clone: 1858 of 1858, exit 0. The reviewer of round 1 starts to read slices 1 to 4 beside the tests of slice 5
2027-01-01 09:48 UTC stage 3: vectors and tests of slice 5 are written in 63 min beside the guarded run (2 builds of the generator). 10 tests fail on the stubs, all pass with a throwaway port. No new difference. T800 and T802 finish what the second review of stage 1 left (2.1.14). Part A of review round 1 (slices 1 to 4) is written beside it in 11 min: 1 medium and 11 low findings, 32 wrong versions. These run now, beside the implementation of slice 5
2027-01-01 10:13 UTC stage 3: the code of slice 5 is written in 25 min, 1391 of 1391 tests of world and fx pass. Compared with C++ by the orchestrator. Wrong versions of part A (slices 1 to 4): 26 of 32 caught, d09 to d13 and d31 survived. All but d13 show a missing test, d13 changes next to nothing. The guarded run, all vectors and part B of the review start
2027-01-01 10:40 UTC stage 3: slice 5 guarded 1873 of 1873, exit 0, pushed (625ed8b38). vectors_e2e.py on 625ed8b38: 6 of 6 in 611 s, exit 0. Review 1 part B: 0 high, 1 medium (13, the books of IWD2), 3 low. All 16 findings decided, tests of the corrections are being written
2027-01-01 10:45 UTC stage 3: wrong versions of part B: 6 of 8 caught, e05 and e07 survived, both expected. Review 1 is complete: 0 high, 2 medium, 14 low
2027-01-01 11:06 UTC stage 3: tests for the corrections of review 1 written in 44 min (most of it waiting for the lock): 1396 of 1400 pass, the 4 failures are the planned ones (T787 twice, T798, T802). T803 catches each of the three lost lines of D1171. The code starts
2027-01-01 11:24 UTC stage 3: the code of the corrections is written in 17 min, 1400 of 1400 tests of world and fx pass. Compared with C++ by the orchestrator. The bonus slots of IWD2 still count once (D959), which the plan for finding 13 had forgotten and T671 caught. The gate and review round 2 start
2027-01-01 11:35 UTC stage 3: the six survivors of round 1 are caught (e07 rewritten as e07b, as its line is gone). Review round 2: 0 high, 0 medium, 6 low. Wrong versions: 11 of 15 caught, f06, f13, f14 and f15 survived, all missing tests, task 2.3.16. The first gate stopped after 14 s: blood lint has one warning, a copy in a loop of a test of slice 2. Lint runs only in the gate. Corrected, and the gate runs again
2027-01-01 12:06 UTC stage 3: the gate passed on ee2364217 in 35 min: blood check, lint, 1882 tests with --guard, 9 slow ones with and without it, the oracle (6 of 6), 8 of 8 C++ tests, host_e2e. The C++ engine is unchanged and no committed vector line changed. The user has asked for the merge of stage 3, which contains stage 2, into blood-migration

## Times of stage 3

From 03:08 to 12:06 UTC, 8 h 58 min. Stage 2 took 6 h 53 min and stage 1 6 h 8 min. In minutes, rounded from the lines above. Some parts ran beside each other, so the parts add up to more.

| Phase | Tests and vectors | Code | Guarded run |
|---|---|---|---|
| plan | | 20 | |
| slice 1 numbers | 62 | 11 | 15 |
| slice 2 protections | 31 | 19 | 16 |
| slice 3 bodies | 71 | 19 | 24 |
| slice 4 places | 64, partly beside the guarded run | 24 | 17 |
| slice 5 spells | 63, partly beside | 25 | 16 |
| corrections of round 1 | 44, most of it waiting for the lock | 17 | in the gate |
| gate | | | 35, and a first one that lint stopped |
| sum | 335 (stage 2: 278) | 115 (68) | 88 without the gate (73) |

Wrong versions: 40 in round 1, 32 caught at once and 6 more after the corrections. 15 in round 2, 11 caught. The oracle took 10 min alone and 12 in the gate.
What cost time: `blood lint` runs only in the gate, so a warning of slice 2 was found at the end. It takes seconds, so run it with `blood check` at the end of each slice.

## Stage 4

2027-01-01 12:28 UTC stage 4: branch TomaszCi/ws-12-stg-4 from origin/blood-migration (f6bd37c0f), mode auto, Blood 0.0.23. The C++ build and the oracle on the untouched state run in the background, and the planner starts beside them
2027-01-01 12:48 UTC stage 4: the C++ build is done and vectors_e2e.py passes on the untouched state, 6 of 6 in 625 s. The planner is still at work
2027-01-01 12:48 UTC stage 4: the plan is written in 20 min (5 slices, R353 to R358, T804 to T826, D1091 to D1094 and D1172 to D1176, open points 104 to 125), checked by the orchestrator against C++ for D1071, D1072, D1077, D1086, D1091, D1093, D1094 and D1172 to D1174, approved by mode auto. Vectors and tests of slice 1 start
2027-01-01 13:39 UTC stage 4: vectors and tests of slice 1 are written in 50 min (2 builds of the generator). T804 passes on the old code and catches f06, f13, f14 and f15, which closes 2.3.16. 12 new tests fail on the stubs and pass with a throwaway port. New: D1177, blindness in IWD2, found as the stats 202 and 125 are cut to 255, which the plan had missed. Open point 126. T625 reached its limit of 30 s twice under load and passes alone. The implementation starts, and the tests of slice 2 beside it in a second checkout
2027-01-01 14:10 UTC stage 4: the code of slice 1 is written in 31 min, part of it waiting for the lock. 1416 of 1416 tests of world and fx pass, blood check and blood lint are clean. Compared with C++ by the orchestrator. Three odd places in C++ go to the open points after the merge of slice 2: CriticalHitModifier uses its second parameter twice (7855, Actor.cpp:3449), SevenEyes shifts without a limit (8534), and a name with a space at its end never matches in Usability:ItemUsability (Actor.cpp:325). Not covered by a test: that usability with real texts, an eye number from 28 on. The guarded run starts
2027-01-01 14:30 UTC stage 4: slice 1 is pushed (b4726329b). Guarded run in a fresh clone: 1898 of 1898, exit 0. The tests of slice 2 are still being written
2027-01-01 14:59 UTC stage 4: vectors and tests of slice 2 are written in 77 min, beside the code and the guarded run of slice 1 (4 builds of the generator, one of them for a skipped syntax check). 12 new tests fail on the stubs, and all 13 pass with a throwaway port. D1071, D1072, D1091, D1173 and D1174 are seen in the run. Merged: the only conflict was the list of stubs in dispatch.blood. 55 of 67 affected tests pass, the 12 failures are those of slice 2. Decided: somebody dead finds nobody. The second checkout stays for the next slices, as its C++ build takes 8 min. The implementation of slice 2 and the tests of slice 3 start
2027-01-01 15:11 UTC stage 4: the code of slice 2 is written in 11 min, 1429 of 1429 tests of world and fx pass, blood check and blood lint are clean. Compared with C++ by the orchestrator. Open points 130 and 131. The guarded run starts. Found by the test coder of slice 3 while reading: D1178, SwapHP compares hit points without a sign
2027-01-01 15:32 UTC stage 4: slice 2 is pushed (0843c872f). Guarded run in a fresh clone: passed=1911, failed=0, exit 0. The tests of slice 3 are still being written
2027-01-01 16:18 UTC stage 4: vectors and tests of slice 3 are written in 77 min, beside the code and the guarded run of slice 2 (3 builds of the generator). 14 new tests and T671 (the short rest) fail as planned, all others pass. New: D1178, open points 132 and 133. D1090 was the other way round in the plan and is corrected. The merge had conflicts in two documents, both from rows that the orchestrator had added on the other side, so by the rule of stage.md the rest of the stage goes on in one checkout. The second checkout saved about 30 min in slice 2 and 15 min in slice 3, as the tests could begin before the code was done. The implementation of slice 3 starts
2027-01-01 16:30 UTC stage 4: the code of slice 3 is written in 12 min, 1445 of 1445 tests of world and fx pass, blood check and blood lint are clean. Three shortcuts are gone. Compared with C++ by the orchestrator. Without a test: the order of a wizard and a priest spell of different levels in RestoreSpells, and a second ProjectImage that waits is copied to the image. The guarded run starts, and the test coder of slice 4 reads and writes beside it
2027-01-01 16:49 UTC stage 4: slice 3 is pushed (4bcc8bbf7). Guarded run in a fresh clone: passed=1927, failed=0, exit 0. Found by the test coder of slice 4 while reading: D1092 has no critical bonus outside of PST, the saving throw is only lost. Slow poison did nothing for a wound in the plan: for it the number of seconds is multiplied by 8 (open point 134)
2027-01-01 17:36 UTC stage 4: vectors and tests of slice 4 are written in 65 min, the first 15 beside the guarded run (3 builds of the generator). 13 new tests fail on the stubs, 1445 older ones pass, and all 13 pass with a throwaway port. The plan had the wrong games for five opcodes. The implementation of slice 4 starts
2027-01-01 17:48 UTC stage 4: the code of slice 4 is written in 12 min, 1458 of 1458 tests of world and fx pass, blood check and blood lint are clean. Compared with C++ by the orchestrator. Open points 135 and 136. Without a test: a list for a place without an owner, which does nothing. The guarded run starts, and the test coder of slice 5 reads and writes beside it
2027-01-01 18:08 UTC stage 4: slice 4 is pushed (bc0c4f711). Guarded run in a fresh clone: passed=1940, failed=0, exit 0. Part A of review round 1 (slices 1 to 4) was written beside it in 9 min: 0 high, 1 medium (D1180, a critical bonus that is lost with a change of weapon), 6 low, 32 wrong versions, which run beside the code of slice 5. Found by the test coder of slice 5 while reading: D1179, TeleportToTarget without an enemy
2027-01-01 18:47 UTC stage 4: vectors and tests of slice 5 are written in 58 min, the first 20 beside the guarded run (2 builds of the generator). 13 new tests fail on the stubs, all others pass, and the 13 pass with a throwaway port. New: D1179. D1091 holds for traps in another way than planned: both must see each other. The implementation of slice 5 starts, with the wrong versions of part A beside it
2027-01-01 19:17 UTC stage 4: the code of slice 5 is written in 29 min, some of it waiting for the wrong versions. 1471 of 1471 tests of world and fx pass, blood check and blood lint are clean. No stub of stage 4 is left. Compared with C++ by the orchestrator. Wrong versions of part A: 32 of 32 caught, in 13 min. The guarded run, all vectors and part B of the review start
2027-01-01 19:24 UTC stage 4: part B of review round 1 (slice 5) is written in 7 min: 0 high, 0 medium, 7 low, 8 wrong versions. All 14 findings of round 1 are decided, and the tests of the corrections start beside the guarded run
2027-01-01 19:35 UTC stage 4: the guarded run of slice 5 (e263763bf) passed in a fresh clone: 1953 passed=1953 failed=0 skipped=0 refused=0
2027-01-01 19:47 UTC stage 4: vectors_e2e.py on all five slices passed: Ran 6 tests in 695.240s OK
2027-01-01 19:50 UTC stage 4: wrong versions of part B: 7 of 8 caught, h08 (Protection:Creature of a jump, finding 10) survived as the reviewer expected. Round 1 in all: 39 of 40 caught. h08 runs again after the corrections
2027-01-01 20:13 UTC stage 4: the tests of the corrections of round 1 are written in 49 min, part of it waiting for the lock, without a build of the generator. 10 tests fail on assertions, and the tests for the gaps pass at once. All pass with a throwaway port. New: D1180, open points 137 and 138. D1086 covers all kinds of poison that hurt by their frequency. The code of the corrections starts
2027-01-01 20:32 UTC stage 4: the code of the corrections of round 1 is written in 14 min. 1484 of 1484 tests of world and fx pass, blood check and blood lint are clean. Compared with C++ by the orchestrator. h08 runs once more, and the documents follow
2027-01-01 20:34 UTC stage 4: the documents and next-stage.md are written. Review round 2 reads, and the gate waits for the lock behind h08
2027-01-01 20:34 UTC stage 4: h08 is caught by the new test of T825, so all 40 wrong versions of round 1 are caught. The gate starts: first the C++ build alone, then blood/check.sh full
2027-01-01 20:39 UTC stage 4: review round 2 is written in 6 min, beside the gate: 1 high (an image made by the inner effect of a delayed ApplyEffect copies itself without end, as in C++), 1 medium, 3 low, 15 wrong versions. The high one is corrected, the others are the open points 139 to 142. Its test is written in a clone while the gate runs
2027-01-01 21:07 UTC stage 4: the first full gate passed on a80b16f7f in about 32 min: blood check, lint, 1966 of 1966 tests with --guard, 9 of 9 slow ones with and without it, the vectors, 8 of 8 C++ tests, host_e2e. The C++ engine is unchanged, and no committed vector line changed. The 15 wrong versions of round 2 and the test of the high finding run now
2027-01-01 21:13 UTC stage 4: wrong versions of round 2: 13 of 15 caught. k03 and k04 survived as the reviewer expected, a missing test and no mistake of the code: open point 140, task 2.4.16. Only the high finding is left
2027-01-01 21:15 UTC stage 4: the test of the high finding is written in 36 min, nearly all of it waiting for the gate: 15 of 16 pass, the new one fails on its assertion (8 images in place of 1) and passes with the planned correction. New: open point 143. The code of the correction starts
2027-01-01 21:23 UTC stage 4: the code of the high finding is written in 8 min: an image does not get the entry that is working. 1485 of 1485 tests of world and fx pass, blood check and blood lint are clean. The second full gate starts
2027-01-01 21:55 UTC stage 4: the second full gate passed on b7355c8ee in 31 min: blood check, lint, 1967 of 1967 tests with --guard, 9 of 9 slow ones with and without it, the vectors, 8 of 8 C++ tests, host_e2e. The C++ engine is unchanged, and no committed vector line changed (3895 new ones). The stage is ready for the user, who merges it

## Times of stage 4

From 12:28 to 21:55 UTC, 9 h 27 min. Stage 3 took 8 h 58 min. In minutes, rounded from the lines above. Some parts ran beside each other, so the parts add up to more.

| Phase | Tests and vectors | Code | Guarded run |
|---|---|---|---|
| plan, beside the C++ build and the oracle | | 20 | |
| slice 1 numbers | 50 | 31, partly waiting for the lock | 20 |
| slice 2 contingencies | 77, beside slice 1 | 11 | 21 |
| slice 3 copies | 77, beside slice 2 | 12 | 19 |
| slice 4 effects | 65, partly beside | 12 | 20 |
| slice 5 area | 58, partly beside | 29, partly waiting for the wrong versions | 18 |
| corrections of round 1 | 49, partly waiting for the lock | 14 | in the gate |
| the high finding of round 2 | 36, nearly all of it waiting for the first gate | 8 | in the gate |
| gate | | | 32 and 31 |
| sum | 412 (stage 3: 335) | 117 (115) | 98 without the gate (88) |

Reviews: 9 and 7 min for the two parts of round 1, 6 min for round 2. Wrong versions: 40 in round 1, 39 caught at once and the last one after the corrections, in about 17 min. 15 in round 2, 13 caught, in 6 min.
The oracle took 10 min at the start, 12 before the corrections and 13 in each gate.
What cost time: round 2 found a high defect while the gate ran, so the gate had to run twice. Round 2 took only 6 min to read: if it came before the gate, one gate would be enough.
