# What stage 2 of WS-12 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). Stage 2 is the opcodes of `FXOpcodes.cpp` up to 0x70. Its C++ lines, files, defects
and open points are in `openspec/changes/ws-12-effects/design.md`, "Stage 2", and its slices are not planned yet. It starts when the user has merged stage 1.

Times of stage 1: at the end of `log.md`.

## Numbers

- Next free: R339, T748, D1153, and 30 for an unsure result. Search before use.
- D1020 to D1035 are read and not run. The planner confirms each one. D1036 to D1044 are free for this stage.

## How an opcode is added

- `design.md`, "Data model": the shape of a handler and the three rules for nested calls. `apply_effect_item` in `blood/fx/basics.blood` is the example for a handler
  that casts, `fatigue` for one that changes a stat.
- One arm in `dispatch` (`blood/fx/dispatch.blood`). What has no handler goes through `not_ported`. The names of all opcodes are in `blood/world/opcodes.blood`.
- The queue writes an effect back before its handler runs and after it. A handler calls `put_back` itself only if it changes the effect before a call of `Effects`,
  `Scripts` or `GuiRules`.
- No handler calls `clean_up` for somebody whose effects are being walked.
- `Effects.apply_spell` takes an `Option` as its caster: hand the owner on as it is, never `.Game` for nobody.
- Tests use the self-tying layer of `effect_services_tests.blood`. The test files for spells, things and effects are made by `gemrb/tests/resources/effects/make.py`.

## What waits for stage 2

All rows with "2" in `design.md`, "What waits for WS-12", and these from the reviews of stage 1:

| What | Where |
|---|---|
| **First, with a test before the code:** a handler that gives its effect a live timing in the refresh in which its time is over. In C++ the effect lives on, in Blood it stays ended | `migration/blood/ws-12-effects.md`, "A handler that gives its effect a new timing" |
| a test with a real refresh inside of the handler of an effect that ends by its time | review 2, finding 6 |
| a test that the refresh after putting on a thing compares with the stats before it (`s5`), with the first opcode whose stat has a reaction | review 1, finding 15 |
| a test that the old spell states do not count when a thing is put on (`u15`) | review 2, finding 9 |
| `kit != 0 &&` in `learning.blood` can go | review 2, finding 7 |
| the result `Inserted` has its first opcode here (ACVsDamageTypeModifier), so its place in front of the list is compared with C++ | `design.md`, table of slice 4 |

For later stages: the place after a teleport (unsure 28, finding 8 and `u11`, stage 3 or 4), joining the party during a loop (finding 1), and the undo of D1152 in the
vectors for Spell:Learn (stage 3). The table is in `migration/blood/ws-12-effects.md`, "Left from the second review of stage 1".

## What stage 1 taught

- A new section of vectors has to stand where the generator writes it. `only.py` does not show a wrong order, only `vectors_e2e.py` on everything does. This is in `stage.md` now.
- A handler with a nested call needs one wrong version each. The tests with a nested spell found D1150.
- The tests of a slice took 31 to 45 min, its code about 10. A second checkout saved about 25 min, until a conflict in `tasks.md` ended it: only the orchestrator ticks tasks.

## For the user

- Level drain in games where a lower `IE_TOHIT` is better: stage 3, as D1056. The plan is that it always harms. The user can still change this before stage 3.
- Stage 7 needs the files of BG1 and BG2 in the folder that the tests with the tag `game` use. It is absent in this container.
