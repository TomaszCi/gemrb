# What stage 2 of WS-14 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 1 was on the branch `TomaszCi/ws-14-stg-1`. Stage 2 starts from `origin/blood-migration`.

## Stage 2: the files of the user

- What and how: `openspec/changes/ws-14-savegame/design.md`, "Stage 2" and "Files of the user". Its slices are only a proposal there: list, writing, rules, games.
- It begins with what stage 1 gives:
  - `World.save_all(encoding)` collects a `SavedWorld` and writes nothing. It closes the stores, as C++ does. `SavedWorld.archive()` makes the bytes of the SAV, `write_saved_game` and the writer of maps those of GAM and WMP.
  - `read_saved_world(rules, gam, wmps, sav)` reads and checks all files before anything changes, then `load_game`, then `enter_game`. After an error the running game goes on.
- It closes the two comments `shortcut:` that `git grep -n 'shortcut:.*WS-14' -- blood` still gives, both for `npclevel.2da`.
- `can_save` has to forbid saving during an encounter (open point 23).
- It needs no game files either, except for `Test_SaveGame` with the tag `game`.

## Numbers

- Next free: R366, T859, D1215, and 24 for an open point. Search before use.
- D1196 to D1202 are for stage 2, read and not run. Its planner confirms each one.

## What the user decided

- The recommended option is taken for each open point without asking. Where C++ loses something and the correction is clear, Blood corrects it with a number.
- What only PST has waits for phase 4 (`migration/blood/03-phases.md`). The enhanced editions are not ported.
- Stage 1 had one review round, and only high findings were corrected. The rest is task 2.1.14 (open points 17 to 23).

## What stage 1 taught

- **List first what loading and saving changes, then write tests.** C++ loads and saves each file once, and each field that differs goes into a table of the design with its line. The coders then needed 13 to 25 min for each slice.
- A known difference that saves something in another place has to be followed to the end: D1213 first saved a companion with his area, and lost his name there. The review found it, no test did.
- C++ ended or hung in many cases with damaged or odd files. `LoadsOrNot` and `CrashOrNot` in the generator make a process for each. Its clock stands still, so threads of the engine never sleep and hold their locks: each fork makes them new.
- A test setup that reads a table takes the value as C++ has it after reading (a star is an empty name), not the raw field.
- A command that waits for an approval at night cost 7 hours. The rules are under "Safe removal" in `stage.md`.
