2026-12-27 orchestrator: branch blood/ws-11-world created from origin/blood-migration (e52bfff54); one C++ baseline build started in build/blood-check/cpp
2026-12-27 user: requirement doubts take the recommended option; ACK of the plan given in advance; 2 review rounds unless critical findings; C++ changes built and tested in bulk; A/B comparison with C++ where necessary; wait for renewal if the quota is used up
2026-12-27 orchestrator: planner started
2026-12-27 baseline: C++ build done, ctest 8/8, vectors_e2e 4/4; splitting Test_gemrb_core into 4 parallel parts crashed one part in 1 of 5 rounds under one xvfb-run, so it is not used until the cause is known
2026-12-27 baseline: cause found, the engine empties CachePath at start and exit and the parts shared it; with one CachePath per part 8 of 8 rounds gave 240 passed, 8 skipped, about 7 s each; reported to the planner
2026-12-27 plan: planner wrote ws-11-world (R228 to R264, T560 to T629, D830 on, 14 stages), validated; recommended options and the ACK were approved by the user in advance
2026-12-27 plan: change ws-11-world written by the planner, validates strictly; R228 to R264, T560 to T629, 13 stages and one batch of vectors; checked by the orchestrator, ACK given in advance by the user
2026-12-27 orchestrator: test coders of stage 0 (vectors) and stage 1 (model) started
