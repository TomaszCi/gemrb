Each slice has a test coder, then an implementation coder. A stage ends with green Blood tests (`blood check`, `blood lint`, `blood test --guard`) and a commit.
Before a stage starts, read `migration/blood/stage.md` (how a stage runs) and `.e2e-first/ws-12-effects/next-stage.md` (what this one needs, written by the stage before).
Stages 1 to 3 are split. The planner of each later stage adds its slices to `design.md`, its requirements to the specs and its tasks here.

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
- [x] 2.1.14 What the second review of stage 1 left: the section "Left from the second review of stage 1" in `migration/blood/ws-12-effects.md`. Findings 6, 7, `u15` and `s5` go with 2.2.1 and 2.2.2, finding 1 with 2.2.3 and 2.2.4, finding 8 and the undo of D1152 with stage 3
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
- [x] 2.2.14 What the second review of stage 2 left: the section "Left from the second review of stage 2" in `migration/blood/ws-12-effects.md`. It goes with slice 1 of stage 3
- [x] 2.3.1 Stage 3, slice 1 numbers, vectors and tests: first T799 (task 2.2.14), then `WaitingTime`, `LaterWorld` and `stay_in_list`, and T775 to T779 with D1045, D1050, D1055, D1056, D1066 and D1163. The layer `Casting` and the icons of `Enchanted` go
- [x] 2.3.2 Stage 3, slice 1 numbers, implementation: more of `fx/{stats,states,cures}.blood`, and turning off an icon
- [x] 2.3.3 Stage 3, slice 2 protections, vectors and tests: T780 to T783 with D1047 to D1049, D1051, D1057, D1064 and D1164
- [x] 2.3.4 Stage 3, slice 2 protections, implementation: `fx/protections.blood` and `fx/looks.blood`
- [x] 2.3.5 Stage 3, slice 3 bodies, vectors and tests: T784 to T788 with D1052, D1054, D1058 to D1063, D1068, D1162 and D1166. Each handler that refreshes its own target has a case that waits in the list. Also the comment in `WorldVectorsOpcodes.h` on AvatarRemovalModifier
- [x] 2.3.6 Stage 3, slice 3 bodies, implementation: `fx/{bodies,things,basics}.blood`, the cache of a polymorph, and the trigger of a death out of `death.blood`
- [x] 2.3.7 Stage 3, slice 4 places, vectors and tests: first T801 (finding 8 of 2.1.14), then T789 to T793 with D1046, D1053, D1065, D1068, D1069 and D1165
- [x] 2.3.8 Stage 3, slice 4 places, implementation: the place of the target in `queue.blood`, `fx/{movement,pictures}.blood`, lists from 2DA files
- [x] 2.3.9 Stage 3, slice 5 spells, vectors and tests: first T800 for D989, D991 and D994, then T794 to T798 and T802 with D1061, D1067 and D1068, and the undo of D1152 (the last finding of 2.1.14)
- [x] 2.3.10 Stage 3, slice 5 spells, implementation: `fx/{spells,familiars,summons}.blood`, and the spells that an effect teaches in `actor_loader.blood`
- [x] 2.3.11 Stage 3 documents: `blood/AGENTS.md`, `migration/blood/ws-12-effects.md` with what stages 1 and 2 left, and row 28 there
- [x] 2.3.12 Stage 3 review, round 1, with wrong versions for each handler in the table "The handlers that refresh" of `design.md`
- [x] 2.3.13 Stage 3 review, round 2: the corrections of round 1, with at most 15 wrong versions
- [x] 2.3.14 Stage 3 gate: `vectors_e2e.py`, then `blood/check.sh full`
- [x] 2.3.15 Stage 3 commit, with `next-stage.md` for stage 4
- [ ] 2.3.16 The four tests that round 2 left, in slice 1 of stage 4: "Left from the second review of stage 3" in `migration/blood/ws-12-effects.md`
- [ ] 2.4 Stage 4: opcodes from 0xe7, copies and puppets, giving back spells
- [ ] 2.5 Stage 5: `IWDOpcodes.cpp`
- [ ] 2.6 Stage 6: `PSTOpcodes.cpp`. No `shortcut:` for WS-12 is left
- [ ] 2.7 Stage 7: ticks with effects, a party with magic items, tests with the tag `game`. It needs the files of BG1 and BG2
- [ ] 2.8 `blood/check.sh full` green once after the last stage

## 3. Review

- [ ] 3.1 Review without open findings, at most 2 rounds for each stage unless a finding is critical

## 4. User verification

- [ ] 4.1 User verification
