# Log of ws-14-savegame

## Stage 1

2027-01-01 22:12 UTC stage 1: branch TomaszCi/ws-14-stg-1 from origin/blood-migration (072941c8e), mode auto, Blood 0.0.23. The C++ build and the oracle on the untouched state run in the background, and the planner starts beside them
2027-01-01 22:23 UTC stage 1: the C++ build is done and vectors_e2e.py passes on the untouched state: Ran 6 tests in 616.228s. The planner is still at work
2027-01-01 22:30 UTC stage 1: the plan is written in 16 min (2 stages, 4 slices in stage 1, R360 to R365, T840 to T858, D1190 to D1202, open points 1 to 8), checked by the orchestrator against C++ for D1190, D1191, D1193 and the open points 1, 2 and 8, approved by mode auto. Changed: the open points 5 and 8 stay as in C++, as the user wants no correction of written bytes. The vectors and tests of slice 1 start
2027-01-01 23:30 UTC stage 1: vectors and tests of slice 1 are written in 60 min (3 builds of the generator, one for a decision of the user in between). 9 new tests fail on the stubs, all others pass, and the 9 pass with a throwaway port. The user decided the open point 8: D1203. New open points 9 to 12, of which 9 needs a decision. vectors_e2e.py failed 2 of 6 for a wrong place of the new sections, which is corrected; it runs again with the guarded run. The code of slice 1 starts
