Each stage has a test coder, then an implementation coder. It ends with green Blood tests (`blood check`, `blood lint`, `blood test --guard`) and a commit.
Before a stage starts, read `migration/blood/stage.md` (how a stage runs) and `.e2e-first/ws-11-world/next-stage.md` (what this one needs).
The files of each stage are in `design.md`. Which stages may run at the same time is in the table there.

## 1. Vectors of the C++ code

- [x] 1.1 `WorldVectors.h` with all sections of `design.md`, written completely before the first compile (T623, T624, and the lines of C++ for T625 and T626, whose Blood tests come with stage 13)
- [x] 1.2 One build of `blood_vectors`, `world.txt`, `world_ticks.txt` and `known_differences_world.txt` committed
- [x] 1.3 `core_tests.py`, and a cache folder of its own for each engine that `vectors_e2e.py` starts

## 2. Stages

- [x] 2.1 Stage 1, 11a: model, ids, events, services, list of effects (T560 to T566)
- [x] 2.2 Stage 2, 11c: search map, path finder, requests (T567 to T573)
- [x] 2.3 Stage 3, 11b: areas, fog, animations, `with_demo_game` (T574 to T581, T8, T621 without live actors, T622)
- [x] 2.4 Stage 4, 11d: scriptables, movement, doors, containers, regions (T582 to T589), and the locked door of T563. Contents of containers from area files wait for stage 9.
- [x] 2.5.1 Stage 5 tests (T590 to T597). All 44 passed against a temporary port, including the nine ported GoogleTests. Apply `.e2e-first/ws-11-world/stage5.patch` in the implementation copy.
- [x] 2.5.2 Stage 5, 11g: game, party, time, world map and spawns, with `UseExit`, `MoveToNewArea`, `ClearTrap`, `SeeSpellCast` and `Shout`. Loading creatures from files for T590, T591 and T597, and spawn files with their area, wait for stage 6. The vectors that are wanted from C++ are in `.e2e-first/ws-11-world/review-stage5-1.md` and `review-stage5-2.md`, for one build in bulk.
- [x] 2.6 Stage 6, 11e: stats of actors (T598 to T600), the three actors of `ar0100` for T621, and creatures from files for T590, T591 and T597. The vectors that are wanted from C++ are in `design.md`, for one build in bulk.
- [x] 2.7.1 Stage 7, 11e, vectors: `WorldVectorsCombat.h` with all new sections of `design.md`, one compile, `only.py` for the new sections, then `world.txt` and `known_differences_world.txt`. The committed sections do not change.
- [x] 2.7.2 Stage 7 tests, all four slices in bulk: `combat_tests`, `attack_tests`, `damage_tests`, `death_tests` (T601 to T603, T680 to T689, T625 for D910 to D925), and the changed `stat_changes_tests` and `equipment_tests`. They fail for the right reason.
- [x] 2.7.3 Stage 7 implementation: `combat`, `attack`, `damage`, `death` in this order, and the changes in files of earlier stages. `fall_dead` and its comments are gone.
- [x] 2.7.4 Stage 7 wrong versions, in one bulk run over all four files and the changed ones. Each survivor gets a test or a reason. After review round 1 tests kill 44 of the 45 survivors. The last one, x26, is what C++ does, so the port has to change there.
- [x] 2.7.5 Stage 7 review, at most 2 rounds. The user ended it after round 1. Its corrections were checked against C++ and with the tests, not by a second review.
- [x] 2.7.6 Stage 7 gate: `blood check`, `blood lint`, `blood test --guard`, `vectors_e2e.py`, one after the other and never beside a build, then `blood/check.sh` before the commit.
- [x] 2.8.1 Stage 8, slice 1 speech, vectors and tests: the sections `sounds of creatures`, `voices`, `words between members`, `sounds of armor`, one compile, `only.py` for them, then the text files. `WorldVectorsState.h` is new and joined behind `WorldVectorsCombat.h`. The committed sections do not change. Then the stubs and the tests (T606 for sounds, T690 to T692, T625 for D921 and D922), which fail for the right reason.
- [x] 2.8.2 Stage 8, slice 1 speech, implementation: `speech.blood`, `Figure.armor`, the new fields of `Sound` and `Rules`, the calls in `set_stance`, `face` and `start_banter`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.8.3 Stage 8, slice 2 modal, vectors and tests: the sections `rounds of modal states`, `hiding`, `magic devices`, `turning undead`, `panics`, `forced actions`, `idle actors`, and D933 as a known difference, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T604, T693 to T695, T625 for D933, and the changed `stat_changes_tests`, `rest_tests` and `scripting_tests`), which fail for the right reason.
- [x] 2.8.4 Stage 8, slice 2 modal, implementation: `modal.blood`, `Effects.apply_spell_at` in all layers, the three direct writes of `modal.kind`, and the calls in `run_scripts`, `step`, `consolidate_party`, `settle_morale` and `use_weapon_on`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.8.5 Stage 8, slice 3 learning, vectors and tests: the sections `learned spells`, `class abilities that are told`, `experience for locks and traps`, `dreams that teach`, `quick slots`, `buttons of classes`, `levels of feats`, `happiness`, `the fallen`, and D930 and D935 as known differences, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T605, T696 to T698, T625 for D930 and D935, `[first area with quick slots]`, and `in_order` of "kits"), which fail for the right reason.
- [x] 2.8.6 Stage 8, slice 3 learning, implementation: `learning.blood`, `personal_stats.blood`, and the changes in `lock`, `rest`, `levels`, `party`, `death` and `stat_changes`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.8.7 Stage 8, slice 4 stance, vectors and tests: the sections `updates of an actor`, `speeds`, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T606 with `[stances and sounds in ...]`, T699, T585 with live creatures, T586 without its stand-ins), which fail for the right reason.
- [x] 2.8.8 Stage 8, slice 4 stance, implementation: `stance.blood`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.8.9 Stage 8 review, one round, over all four slices, with at most 40 wrong versions from the list at the end of "Stage 8" in `design.md`. Each survivor gets a test or a reason.
- [x] 2.8.10 Stage 8 corrections of the review. After a fix only the survivors run again. No `shortcut:` names stage 8 any more, and `blood/AGENTS.md` has the differences D930 to D935.
- [x] 2.8.11 Stage 8 gate: `blood check`, `blood lint`, `blood test --guard`, `vectors_e2e.py`, one after the other and never beside a build, then `blood/check.sh`.
- [x] 2.8.12 Stage 8 commit.
- [x] 2.9 Stage 9, 11f: items, inventory and stores (T607 to T609), equipment in the world (T660 to T663)
- [x] 2.10 Stage 10, 11f: spells and spell books (T610, T611, T670 to T673). Spells after a short rest are a separate change, see "Open points" in `migration/blood/ws-11-world.md`.
- [x] 2.11 Stage 11, 11h: character and scripted animations (T612 to T615), and drawn actors, ankhegs and paper dolls (T650 to T652)
- [x] 2.12.1 Stage 12, slice 1 projectile, vectors and tests: the sections `flights of files`, `starts of projectiles`, `hits of projectiles`, `projectiles in stopped time`, `launched attacks`, and D961, D971 and D973 as known differences. `WorldVectorsProjectiles.h` is new and joined behind `WorldVectorsState.h`, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T616, T617, T710 to T712, T625 for D839, D961, D971 and D973, and the changed `fights_tests` and `attack_tests`), tried against a throwaway version in a copy. They fail for the right reason.
- [x] 2.12.2 Stage 12, slice 1 projectile, implementation: `projectile_server.blood`, `projectile.blood`, the loading in `compound_animation.blood`, `check_immunity`, `caster` of `Effects.apply_spell`, and the calls in `update_actor`, `update_timer` and `use_weapon_on`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.12.3 Stage 12, slice 2 explosion, vectors and tests: the sections `explosions of files`, `counted targets`, `traps of areas`, and D960, D963, D972 and D975 as known differences, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T618, T713, T714, T625 for D838, D960, D962, D963, D972, D974 and D975), tried against a throwaway version in a copy. They fail for the right reason.
- [x] 2.12.4 Stage 12, slice 2 explosion, implementation: `explosion.blood`, and the traps in `area_loader.blood`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.12.5 Stage 12, slice 3 casting, vectors and tests: the sections `wild surges`, `casts in special places`, `healing on a rest`, `things that are used`, and D964 to D966 as known differences, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T619, T715 to T717, T625 for D840 and D964 to D966, and the changed `rest_tests`), tried against a throwaway version in a copy. They fail for the right reason.
- [x] 2.12.6 Stage 12, slice 3 casting, implementation: `casting.blood`, `item_use.blood`, `effects_of`, `cast_on_rest`, and the sound of a cast in `set_stance`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.12.7 Stage 12, slice 4 pictures, vectors and tests: the sections `sparks in an area`, `compound animations`, `portals`, `overlays`, `drawn projectiles`, and D967, D969 and D970 as known differences, three compiles, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T620, T718, T719, T625 for D967 to D970, and the changed `draw_list_tests`), tried against a throwaway version in a copy. They fail for the right reason.
- [x] 2.12.8 Stage 12, slice 4 pictures, implementation: `particles.blood`, `compound_animation.blood`, `overlays.blood`, `draw_projectile`, and the reactions in `stat_changes` and `stats`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.12.9 Stage 12 review, round 1, over all four slices, with at most 40 wrong versions from the list at the end of "Stage 12" in `design.md`. Each survivor gets a test or a reason.
- [x] 2.12.10 Stage 12 review, round 2: the corrections of round 1. Only the survivors run again. No `shortcut:` names stage 12 any more, and `blood/AGENTS.md` has the differences D960 to D998. Only high findings are corrected (rule of the user), and there was none.
- [x] 2.12.11 Stage 12 gate: `blood check`, `blood lint`, `blood test --guard`, `vectors_e2e.py`, one after the other and never beside a build, then `blood/check.sh`.
- [x] 2.12.12 Stage 12 commit.
- [x] 2.13.1 Stage 13, slice 1 area, vectors and tests: the sections `queues of an area`, `who runs in an area`, `regions in a tick`, and D1000 as a known difference. `WorldVectorsTick.h` is new and joined behind `WorldVectorsProjectiles.h`, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and `tick_tests` (T720 to T722, T625 for D1000), tried against a throwaway version in a copy. They fail for the right reason.
- [x] 2.13.2 Stage 13, slice 1 area, implementation: `update_area`, the queues and the regions in `tick.blood`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.13.3 Stage 13, slice 2 game, vectors and tests: the sections `frames of the game`, `actors that rest`, `weather`, and D999 as a known difference, one compile, `only.py` for them, then the text files. The committed sections do not change. Then the stubs and the tests (T723 to T725, T625 for D999, and the changed `compound_animation_tests`, `draw_list_tests` and `particles_tests`), tried against a throwaway version in a copy. They fail for the right reason.
- [x] 2.13.4 Stage 13, slice 2 game, implementation: `World.tick`, `update_scripts`, `freeze_timer`, `change_map`, `begin_picture` with spawns and rest, and the weather in `rest.blood`. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.13.5 Stage 13, slice 3 traces, tests: T627 and T628 against the committed lines of `world_ticks.txt`, the ticks of T561 and T564, and T593 and `run_live_frame` without their stand-ins. No new section. The table of known differences in `design.md` gets the ticks that were seen.
- [x] 2.13.6 Stage 13, slice 3 traces, implementation: what the traces show, each in its own file. No comment in `blood/world` waits for stage 13 any more. All tests of `blood/world` are green with `--guard` before the next slice starts.
- [x] 2.13.7 Stage 13, slice 4 checks, tests: `vector_sections_tests` (T625, T626) and the long run T629 with `@tag("slow")`. T625 fails, as rows are missing in `blood/AGENTS.md`.
- [x] 2.13.8 Stage 13, slice 4 checks, implementation: the rows from D830 on that are only in `proposal.md` come into `blood/AGENTS.md`, and what T626 and T629 show is corrected.
- [x] 2.13.9 Stage 13 review, round 1, over all four slices, with at most 40 wrong versions from the list at the end of "Stage 13" in `design.md`. Each survivor gets a test or a reason.
- [x] 2.13.10 Stage 13 review, round 2: the corrections of round 1. Only the survivors run again.
- [x] 2.13.11 Stage 13 gate: `blood check`, `blood lint`, `blood test --guard`, `vectors_e2e.py`, one after the other and never beside a build, then `blood/check.sh`.
- [x] 2.13.12 Stage 13 commit.
- [x] 2.14 Documents, one task without code: the section "World" of `blood/AGENTS.md` with replacements, interfaces to WS-12 to WS-16 and the differences up to D1000; `migration/blood/ws-11-world.md` (state, open points, "Left over from stage 12" stays); `01-strategy.md` and `ws-12` to `ws-16` where they name what the world has now; `02-test-parity.md` (the row for T627 and T628 moves to the gates that exist, T572 and T629 as measured); `next-stage.md` for WS-12
- [x] 2.15 `blood/check.sh full` green once
- [ ] 2.16 Left over from stages 12 and 13, a task for later (decided by the user on 2026-12-30 for stage 12): the points of that name under "Open points" in `migration/blood/ws-11-world.md`

## 3. Review

- [x] 3.1 Review without open findings, at most 2 rounds unless a finding is critical

## 4. User verification

- [x] 4.1 User verification
