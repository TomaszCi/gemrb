# Tasks

Each slice has a test coder, then an implementation coder. A stage ends with green Blood tests (`blood check`, `blood lint`, `blood test --guard`) and a commit.
Before a stage starts, read `migration/blood/stage.md` (how a stage runs) and, from stage 2 on, `.e2e-first/ws-14-savegame/next-stage.md` (what the stage before leaves).
Stage 1 is split. The planner of stage 2 adds its slices to `design.md`, its requirements to the specs and its tasks here.

## 1. Before the first slice

- [x] 1.1 C++ build, and the oracle on the untouched state

## 2. Stages

- [x] 2.1.1 Stage 1, slice 1 creatures, vectors and tests: `WorldVectorsSaves.h` with its sections and the files in `gemrb/tests/resources/world/saved`, `only.py`. Then the stubs, `assert_same_file`, `as_cpp` and T840 to T843 with D1203
- [x] 2.1.2 Stage 1, slice 1 creatures, implementation: `actor_writer.blood`
- [x] 2.1.3 Stage 1, slice 2 areas, vectors and tests: first the list of values that differ after loading and saving, then T844 to T847, with D1203 in an area and D1204 to D1207
- [x] 2.1.4 Stage 1, slice 2 areas, implementation: `area_writer.blood`, the fields that the live area dropped, and D1204 to D1207
- [x] 2.1.5 Stage 1, slice 3 game, vectors and tests: T848, T849, T851 and T852 with D1194
- [x] 2.1.6 Stage 1, slice 3 game, implementation: `game_loader.blood`, `game_writer.blood`, the encoding, `change_map` as `pub`, the real time of PST (D1212), who left in IWD2 in `area_writer.blood` (D1213), `new_game` of the testkit
- [x] 2.1.7 Stage 1, slice 4 areas that go, vectors and tests: T102 to T104 as changed, T850 and T853 to T858 with D1190 to D1193 and D1195, and T628 without its own drop. Also what slice 3 left without a test: a game loaded over a running one. Nothing new for PST, which waits for phase 4 (`migration/blood/03-phases.md`)
- [x] 2.1.8 Stage 1, slice 4 areas that go, implementation: `read_archive`, `saved_areas.blood`, the loop in `update_game`
- [ ] 2.1.9 Stage 1 documents: the rows of D1190 to D1195 and D1203 to D1214 in `blood/AGENTS.md` (each at the latest with its test, or T625 fails), the lines 316, 490 and 491 there, and the "Inherited obligations" that are done
- [ ] 2.1.10 Stage 1 review, the only round (decided by the user on 2027-01-02), over all four slices. Only high findings are corrected, each with a test
- [ ] 2.1.11 Stage 1, the rest of the review: each other finding and each wrong version that survives is written down as an open point, with one open task for them
- [ ] 2.1.12 Stage 1 gate: `vectors_e2e.py`, then `blood/check.sh full`
- [ ] 2.1.13 Stage 1 commit, with `next-stage.md` for stage 2
- [ ] 2.1.14 What the review of stage 1 left: the open points 17 to 23 of `migration/blood/ws-14-savegame.md`. With stage 2, or when the user wants it
- [ ] 2.2 Stage 2: the list of saves, slots, quick and automatic saves, files that survive a full disk, pictures, `can_save`, NPCs by level, characters as files, `Test_SaveGame` with the tag `game`. D1196 to D1202
