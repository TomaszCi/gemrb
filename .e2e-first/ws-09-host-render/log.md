2026-12-27 plan: change written; `ui` cannot link or deliver right clicks on Linux (probe), SDL2 probe works headless; ACK given in advance by the user
2026-12-27 tests: vectors and Blood tests of T400 to T426 and T429 written, failing on missing names; T428 follows with the window program; C++ disproved the planned D133, D133/D135/D136 are new
2026-12-27 orchestration: until here one agent played all roles; from here each role is its own subagent, as the user asked. Test coder started for T428 and gaps in the tests
2026-12-27 tests: test coder finished T428 and T405 and type checked all tests; spec questions decided (D137, D138); vectors of T406 change once
2026-12-27 tests: vectors of T406 without D138, vectors_e2e 3 of 3; implementation coder started
2026-12-27 implementation: blood/check.sh exit 0 (442 of 442), host_e2e and vectors_e2e green, 1920x1080 9 to 12 ms per frame; reviewer started for round 1 of 2
2026-12-27 review 1: 12 findings (4 impl, 3 test, 5 spec); spec questions decided with the recommended options (D137 wider, D139 to D141); test coder started
2026-12-27 decision: the user approved SDL2 instead of ui
2026-12-27 tests for review 1: 43 of 61 pass, the rest wait for the fixes; vectors_e2e 3 of 3; implementation coder next
2026-12-27 fixes for review 1: blood/check.sh green (465 of 465), host_e2e and vectors_e2e green; reviewer started for round 2 of 2
2026-12-27 decision: the user approved pushing WS-09 and merging it into blood-migration once it is done
2026-12-27 review 2: 12 of 12 findings of round 1 settled, 7 new ones, all low; 1 and 6 to the implementation coder, 2 to 4 to the test coder, 5 and 7 accepted
2026-12-27 review 2 closed: fixes and tests in, 63 of 63 host tests; blood/check.sh full started
2026-12-27 done: blood/check.sh full green (467 Blood tests, 8 C++ test programs, all e2e); change archived; push and merge approved by the user
