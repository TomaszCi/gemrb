Each slice has a test coder, then an implementation coder. A stage ends with green Blood tests (`blood check`, `blood lint`, `blood test --guard`) and a commit.
Before a stage starts, read `migration/blood/stage.md` (how a stage runs) and `.e2e-first/ws-12-effects/next-stage.md` (what this one needs, written by the stage before).
Stages 1 and 2 are split. The planner of each later stage adds its slices to `design.md`, its requirements to the specs and its tasks here.

## 1. Before the first slice

- [x] 1.1 Probe of the pattern and surveys of the opcodes (`.e2e-first/ws-12-effects/`)
- [x] 1.2 C++ build, and the oracle on the untouched state

## 2. Stages

- [x] 2.1.1 Stage 1, slice 1 list, vectors and tests: `WorldVectorsEffects.h` with its sections and D1010 to D1013 and D1015, one compile, `only.py`, then the text files. Then the stubs and T726 to T730 and T744
- [x] 2.1.2 Stage 1, slice 1 list, implementation: `opcodes.blood`, more of `EffectList`, `text_lists.blood`, and `made_effect` in the six places that build effects by hand
- [x] 2.1.3 Stage 1, slice 2 resistances, vectors and tests: T731 to T734 with D1005, D1014 and D1019. `gemrb.fx` gets its packages, and the world gets it in `test_deps`
- [x] 2.1.4 Stage 1, slice 2 resistances, implementation: `resistances.blood` and `targets.blood`
- [x] 2.1.5 Stage 1, slice 3 queue, vectors and tests: T735 to T738 with D1006 to D1009, D1016 and D1017, and the layer `TiedEffects`. Also T745 to T747 with D1145 to D1147
- [x] 2.1.6 Stage 1, slice 3 queue, implementation: `queue.blood`, `dispatch.blood` and the two small opcodes. Also D1145 to D1147 in `resistances.blood` and `effects.blood`
- [x] 2.1.7 Stage 1, slice 4 services, vectors and tests: T739 to T743 with D1004, the files in `gemrb/tests/resources/effects`, and `Noted.undo_spell`
- [x] 2.1.8 Stage 1, slice 4 services, implementation: `fx.blood` and ApplyEffectItem
- [x] 2.1.9 Stage 1 documents: the rows of D1004 to D1019 in `blood/AGENTS.md` (each at the latest with its test, or T625 fails), the row of the service `Effects`, the comment in `services.blood`
- [x] 2.1.10 Stage 1 review, round 1, over all four slices, with at most 40 wrong versions. Each survivor gets a test or a reason
- [x] 2.1.11 Stage 1 review, round 2: the corrections of round 1, with at most 15 wrong versions
- [x] 2.1.12 Stage 1 gate: `vectors_e2e.py`, then `blood/check.sh full`
- [x] 2.1.13 Stage 1 commit, with `next-stage.md` for stage 2
- [ ] 2.1.14 What the second review of stage 1 left: the section "Left from the second review of stage 1" in `migration/blood/ws-12-effects.md`. Findings 6, 7, `u15` and `s5` go with 2.2.1 and 2.2.2, finding 1 with 2.2.3 and 2.2.4, finding 8 and the undo of D1152 with stage 3
- [x] 2.2.1a Stage 2, slice 1 stats, the new timing, vectors and tests: `WorldVectorsOpcodes.h` with its common line form, the section `a stun that begins with a delay in ...`, T748 and T749
- [x] 2.2.1b The new timing, implementation: `is_over` in `queue.blood` and `effects.blood`, the handler of State:Stun
- [x] 2.2.1c Stage 2, slice 1 stats, the others, vectors and tests: T750 to T754, T772 and T773, with D1021, D1022, D1029, D1031, D1034, D1039 and D1042
- [x] 2.2.2 Stage 2, slice 1 stats, the others, implementation: `fx/stats.blood`, the setters in `stats.blood`, `set_modal` with `Effects.undo_spell`, and `kit != 0 &&` in `learning.blood`
- [x] 2.2.3 Stage 2, slice 2 states, vectors and tests: T755 to T759 and T774 with D1024, D1029 and D1034 to D1038 and D1040
- [x] 2.2.4 Stage 2, slice 2 states, implementation: `fx/states.blood`, `fx/cures.blood`, `World.set_script`, and who joins the party during a loop in `queue.blood`
- [x] 2.2.5 Stage 2, slice 3 harm, vectors and tests: T760 to T765 with D1020, D1023, D1025 to D1029 and D1153
- [x] 2.2.6 Stage 2, slice 3 harm, implementation: `fx/harm.blood` and the cures of poison and disease
- [x] 2.2.7 Stage 2, slice 4 things, vectors and tests: T766 to T771 with D1030, D1032, D1033, D1041, D1043 and D1044. The layers `Equipping` and `Womanly` go
- [x] 2.2.8 Stage 2, slice 4 things, implementation: `fx/{looks,things,summons}.blood`, `world/summons.blood`, and the slots of a level counted again in `spellbook.blood`
- [x] 2.2.9 Stage 2 documents: `blood/AGENTS.md`, `migration/blood/ws-12-effects.md` with the leftovers of stage 1 that are done
- [x] 2.2.10 Stage 2 review, round 1, with wrong versions for each handler that uses its effect after a nested call
- [x] 2.2.11 Stage 2 review, round 2: the corrections of round 1, with at most 15 wrong versions
- [x] 2.2.12 Stage 2 gate: `vectors_e2e.py`, then `blood/check.sh full`
- [x] 2.2.13 Stage 2 commit, with `next-stage.md` for stage 3
- [ ] 2.2.14 What the second review of stage 2 left: the section "Left from the second review of stage 2" in `migration/blood/ws-12-effects.md`. It goes with slice 1 of stage 3
- [ ] 2.3 Stage 3: opcodes 0x71 to 0xe6, spells that an effect teaches, tests for D989, D991 and D994, and the last two findings of 2.1.14
- [ ] 2.4 Stage 4: opcodes from 0xe7, copies and puppets, giving back spells
- [ ] 2.5 Stage 5: `IWDOpcodes.cpp`
- [ ] 2.6 Stage 6: `PSTOpcodes.cpp`. No `shortcut:` for WS-12 is left
- [ ] 2.7 Stage 7: ticks with effects, a party with magic items, tests with the tag `game`. It needs the files of BG1 and BG2
- [ ] 2.8 `blood/check.sh full` green once after the last stage

## 3. Review

- [ ] 3.1 Review without open findings, at most 2 rounds for each stage unless a finding is critical

## 4. User verification

- [ ] 4.1 User verification
