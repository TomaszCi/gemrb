# What stage 4 of WS-12 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 4 is the opcodes from 0xe7 on in `FXOpcodes.cpp`, 6448 to 8686. Its C++ lines, files,
defects and open points are in `openspec/changes/ws-12-effects/design.md`, "Stage 4", and its slices are not planned yet. The contingencies (0xe8 with 0xea and 0x100 to 0x102) are a slice of their own.

The stages 2 and 3 are merged into `blood-migration`, so stage 4 starts from `origin/blood-migration`.

**The upgrade of Blood to 0.0.30** (`openspec/changes/blood-0-0-30`) comes after WS-12, decided by the user on 2027-01-01. The stages 4 to 7 run with 0.0.23.

Times of the stages 1 to 3: in `log.md`.

## Numbers

- Next free: R353, T804, D1172, and 104 for an unsure result. Search before use.
- D1070 to D1090 are read and not run. The planner confirms each one. D1091 to D1094 are free for this stage.

## How an opcode is added

- `design.md`, "Data model": the shape of a handler and the three rules for nested calls. Examples: `blood/fx/stats.blood` for a handler that changes a stat, `blood/fx/states.blood` for a
  state, `blood/fx/harm.blood` for one that hurts, `blood/fx/spells.blood` for one that casts, `blood/fx/summons.blood` for one that makes creatures.
- Helpers in `blood/fx/stats.blood`: `change`, `set_to` and `by_timing` for stats, `keep` to write the effect back before a nested call, and `end_entry` to end it before one.
- **A handler whose work can refresh its own target calls `end_entry` first.** An effect that waited in the list works again in that refresh. This holds for things (DropWeapon), casts (contingencies, sequencers) and
  for leaving the party, where a member can lose a worn critical thing (D1171). The table "The handlers that refresh" in `design.md`, "Stage 3", is the model: make one for stage 4 while planning.
- A handler that goes on after a nested call and gives its timing back calls `end_entry(…, true)`. See open point 101.
- A handler that gives its effect a new timing works only if the queue itself has ended the effect for its time (`is_over`, T748).
- One arm in `dispatch` (`blood/fx/dispatch.blood`). The names of all opcodes are in `blood/world/opcodes.blood`.
- A state with numbers or icons next to its bit stays in the list, also if it is permanent, and changes only the modified stats (Decisions: D1029, D1035, D1037, D1038).
- Vectors: `blood/e2e/WorldVectorsOpcodes.h` with one common line form, `Changed` and `check_opcodes` in `opcode_stats_tests.blood`. The cases need the timings 3, 4 and 7 besides 0, 1 and 9.
- An opcode without a name in the `effects.ids` of a test is not run. A test asks for it with `.get()?` and not with `else { continue }` (review 1 of stage 3, finding 5).

## What waits for stage 4

All rows with "stage 4" in `design.md`, and these:

| What | Where |
|---|---|
| ProjectImage and the things, books and effects of the source | `death.blood:240`, `shortcut:` |
| PuppetMarker: puppets vanish with their master | `stats.blood:407`, `shortcut:`. The test of ForceVisible puts the marker into the list by hand until then |
| `AvatarRemovalModifier` (8040) and the limit of traps (7081, 7487) | `apply_spell_at` has no caller for traps yet |
| concealment as a percentage, in the opcode and in `attack.blood:352` | D1077 |
| slow poison makes poison weaker | D1086, decided by the user |
| a short rest gives the lowest level back first, and wizard before priest | `rest.blood:455`, decided by the user |
| an `ApplyEffect` whose inner effect ends the outer entry and goes on | open point 101 |
| four missing tests, in slice 1 (task 2.3.16) | "Left from the second review of stage 3" in `migration/blood/ws-12-effects.md` |

## What stage 3 taught

- The test coder of a slice took 31 to 71 min, its code 11 to 25 min, for 20 handlers or fewer with code of their own. The next test coder worked beside each guarded run.
- The table "The handlers that refresh", made while planning, paid off: review 1 found no handler in it that works twice. `petrified` and `replace_creature` were missing in it, and the coder found them.
- The reviewer of round 1 read slices 1 to 4 while slice 5 got its tests, and slice 5 in a second part. Each part sent its findings before its wrong versions had run.
- Several sentences of the plan were wrong, and only a run or an older test showed it. A test coder who finds one reports it, and the orchestrator corrects the documents before the code.
- Only one run at a time has the lock. A queue of a guarded run, the oracle and wrong versions held the next coder up for 35 min, so the longest run goes last.
- `blood lint` runs only in the gate, and one warning of slice 2 stopped it. It takes seconds: run it after `blood check` at the end of each slice.

## For the user

- Level drain makes hitting harder in all games (D1056). It is built that way. The user can still change this.
- Stage 7 needs the files of BG1 and BG2 in the folder that the tests with the tag `game` use. It is absent in this container.
