# What stage 4 of WS-12 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 4 is the opcodes from 0xe7 on in `FXOpcodes.cpp`, 6448 to 8686. Its C++ lines, files,
defects and open points are in `openspec/changes/ws-12-effects/design.md`, "Stage 4", and its slices are not planned yet. The contingencies (0xe8 with 0xea and 0x100 to 0x102) are a slice of their own.

Nothing was merged when stage 3 ended, so stage 4 starts from `origin/TomaszCi/ws-12-stg-3`. If the user has merged stage 3 by then, it starts from `origin/blood-migration`.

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
