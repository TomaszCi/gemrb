# What stage 3 of WS-12 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 3 is the opcodes 0x71 to 0xe6, `FXOpcodes.cpp` 3762 to 6447. Its C++ lines, files,
defects and open points are in `openspec/changes/ws-12-effects/design.md`, "Stage 3", and its slices are not planned yet.

Nothing was merged when stage 2 ended, so stage 3 starts from `origin/TomaszCi/ws-12-stg-2`. If the user has merged stage 2 by then, it starts from `origin/blood-migration`.

Times of stage 1 and stage 2: in `log.md`.

## Numbers

- Next free: R346, T775, D1162, and 74 for an unsure result. Search before use.
- D1045 to D1056 are read and not run. The planner confirms each one. D1057 to D1069 are free for this stage.

## How an opcode is added

- `design.md`, "Data model": the shape of a handler and the three rules for nested calls. Examples: `blood/fx/stats.blood` for a handler that changes a stat, `blood/fx/states.blood` for a
  state, `blood/fx/harm.blood` for one that hurts.
- Helpers in `blood/fx/stats.blood`: `change`, `set_to` and `by_timing` for stats, `keep` to write the effect back before a nested call, and `end_entry` to end it before one.
- **A handler that takes, makes or puts on a thing refreshes its own target.** An effect that waited in the list works again in that refresh, as often as it finds something (D1150, D1158,
  D1160, D1161). So it calls `end_entry` first. C++ does not, so look for the same defect in Item:Create, Item:Equip, Item:RemoveInventory, DropWeapon and the polymorph.
- A handler that gives its effect a new timing works only if the queue itself has ended the effect for its time (`is_over`, T748).
- One arm in `dispatch` (`blood/fx/dispatch.blood`). The names of all opcodes are in `blood/world/opcodes.blood`.
- A state with numbers or icons next to its bit stays in the list, also if it is permanent, and changes only the modified stats (Decisions: D1029, D1035, D1037, D1038). D1045 and D1055 are of this kind.
- Vectors: `blood/e2e/WorldVectorsOpcodes.h` with one common line form, `Changed` in `opcode_stats_tests.blood`, and `opcode_world`. The cases need the timings 3, 4 and 7 besides 0, 1 and 9:
  D1158, D1160 and D1161 show only with an effect that waits in the list, and with a thing in use that has equipping effects.

## What waits for stage 3

All rows with "3" in `design.md`, "What waits for WS-12", and these:

| What | Where |
|---|---|
| the place of the target after the effects for the caster (unsure 28, finding 8 and `u11`): C++ gave the second effect the new place in all three ways that stage 2 tried | `migration/blood/ws-12-effects.md`, number 28 and "Left from the second review of stage 1" |
| four missing tests, in slice 1 (task 2.2.14) | "Left from the second review of stage 2" in the same file |
| the undo of D1152 in the vectors for Spell:Learn | the same section |
| `Icon:Display`, `AnimationStateChange` and `State:HoldNoIcon` only stay in the list in the generator (`StayInList` in `WorldVectorsOpcodes.h`), and the seven eyes are not there. The sections of stage 2 that use them change when they work | the test coder of the slice that ports them keeps the committed lines and undoes the difference, or adds sections |
| the layer `Casting` in `item_spells_tests.blood` goes with CastingLevelModifier and CastingSpeedModifier, and that of `stats_tests.blood:719` loses its icons with Icon:Display | those tests |
| `IE_IMMUNITY` is limited to 255 in C++, but the bits of the `_DEC` protections begin at 0x100 (5853). Blood does not limit it | the slice with the protections |
| the level that `World.summon` gets, and its sides of and against the summoner | open point 68 |
| dispelling with the secondary type and the school uses the queue of stage 1, and nobody has called it from an opcode yet | `queue.blood` |

Known and low: a bonus with a delay that starts in a refresh (D1022) adds its whole amount beside an earlier one for that refresh, and an effect that waits because it does not stack still counts as the best one.

## What stage 2 taught

- The test coder of a slice took 25 to 83 min, its code 3 to 17 min. The next test coder worked beside each guarded run, which saved about 15 min a slice.
- The size of a slice shows in its tests: slice 4 had six kinds of things in one and took twice as long as the others. Slices of at most 20 opcodes are better.
- Review 1 read slices 1 to 3 while slice 4 was written. Its findings came an hour earlier that way.

## For the user

- Level drain in games where a lower `IE_TOHIT` is better: D1056. The plan is that it always harms. The user can still change this.
- Stage 7 needs the files of BG1 and BG2 in the folder that the tests with the tag `game` use. It is absent in this container.
