# WS-17 Platforms, packaging, removal of C++

**Depends on:** all · **Unblocks:** release

It comes after [phase 5](03-phases.md). This place is a proposal: the user's list of phases does not name this
workstream. The Linux package can move to the end of phase 2. The removal of C++ cannot, as the C++ engine is the
oracle for the opcodes and scripts of the phases 3 to 5.

## Scope

- `platforms/` (android, apple, linux, windows, vita, amiga): Linux is the only target that is
  built and tested, as there is no machine with macOS or Windows and no CI. macOS and Windows are
  kept as targets, and called "not tested" until somebody builds and runs them there. Drop Vita and
  Amiga (no Blood target).
- Android is open. The host is SDL2 through FFI, so `ui.android` does not help: it needs a build of
  Blood for Android (`blood build --target`, not tried) with the Java part of SDL2. Evaluate it
  here, or drop it.
- Each platform has to ship or find the C libraries that the engine binds: SDL2, OpenAL,
  libvorbisfile, iconv, FreeType if WS-10 takes it, and CPython until 15b removes it.
- `tools/`, `admin/` (key/bif tools, header generators): port the ones still
  used to Blood CLIs (`cli` std module) or delete.
- Packaging: AppImage, macOS bundle, data install paths (`DATA_DIR`,
  `GUIScripts` no longer installed, `unhardcoded`, `override`).
- Delete: CMake tree, C++ sources, plugins, `GUIScript` plugin, Python
  dependency, `fmt`, GoogleTest; move `gemrb/tests/resources` to stay as shared
  fixtures for `blood test`.
- Docs: `INSTALL`, `README.md`, `CONTRIBUTING.md`, `gemrb/docs/`, man page.
- Remove the code of the enhanced editions from Blood, see below. It is the first task, before the C++ tree goes.

## Removal of the code of the enhanced editions

The user decided on 2027-01-01 that the enhanced editions are not ported, and that what is ported already is removed
with the other cleanup. What counts as theirs is in
[03-phases.md](03-phases.md#the-enhanced-editions-are-not-ported). This is the same cleanup as the removal of C++,
and it comes first, as its check needs the C++ build.

**Order.**

1. While C++ still builds: take the sections for `bgee` and `bg2ee` out of the generators (`blood/e2e/*.h`) and write
   the vectors again. `git diff --numstat` of the vector files shows no added line, and every deleted line is in such a
   section. `vectors_e2e.py` passes. This is the one case where committed vector lines may go
   ([stage.md](stage.md#oracle)). It proves that the vectors of the original games are unchanged.
2. Remove the code, tests, fixtures and data of the table. `blood/check.sh full` passes, and so do the tests with the
   tag `game` and the recorded sessions of the five phases, with the same traces as before.
3. Then the C++ tree goes, with the rest of this workstream.

**Inventory** of 2027-01-01, from `blood/` on `blood-migration` and, where named, on `origin/TomaszCi/ws-12-stg-4`
(`fb91e870f`). Sizes are rough. **Make it again before the work**: stage 4 still runs, and later workstreams add to it
(`git grep -n -iE 'HAS_EE_EFFECTS|bg2ee|bgee|pstee|iwdee' -- blood`, and `git grep -n 'not ported: EE' -- blood` for
what was left out).

| What | Where | Size |
|---|---|---|
| the 18 opcodes that no original game names | names in `blood/world/opcodes.blood`, arms in `blood/fx/dispatch.blood`. 10 are in the arm `generic()` (stage 2). On the branch of stage 4: `modal_check`, `seven_eyes` and `backstab_spell` (slice 1), `swap_hit_points` (slice 3), three names in `NotApplied`, and IWDEEMonsterSummoning planned for slice 4 | about 150 lines |
| branches for `HasEEEffects` | 22 places in 18 files: `blood/fx/{basics,bodies,harm,protections,states,stats}.blood`, `blood/world/{actor_loader,damage,door,effects,modal,overhead,speech,spells,stats}.blood`, `blood/testkit-world`. With them the flag in `blood/world/rules.blood` and `blood/ie`, and the parameters `ee` of `gemrb.formats` (`effect.blood`, `rules.blood` with `monkfist`, `saved_game.blood`) | about 300 lines |
| formats | MOS V2 (`blood/image/mos.blood:20`), tiles from PVRZ pages (`blood/image/tis*.blood`, T164), the fields of the enhanced editions in GAM (`blood/formats/saved_game.blood`) | about 100 lines |
| tests | 25 test files name `bg2ee`, `bgee` or the flag, in 58 lines (68 on the branch of stage 4): most in `blood/world/opcode_*_tests.blood`, `rules_tests.blood`, `actor_loader_tests.blood`, `damage_tests.blood` | cases inside of shared tests |
| vectors and their generators | sections of `gemrb/tests/resources/foundations/`: 102 in `world.txt`, 197 lines in `tables.txt`, 10 in `formats.txt`, 2 in `known_differences_world.txt`, 1 in `images.txt`. 48 lines in `blood/e2e/*.h` | a few thousand lines of vectors |
| fixtures | `gemrb/tests/resources/effects/ee`, `combat/ee`, `formats/gam/ee.gam` with its text and expected file. In `images/`: MOS V2 (`mos/pages.mos`, `unusual/no_width.mos`, `unusual/outside_page.mos`) and tiles from PVRZ pages (`tis/ar2600n.tis`) | about 12 files |
| known differences only about them | D1024, D1043, D1048, D1168, and the part of D1029 on improved invisibility: rows of `blood/AGENTS.md` and `openspec`, each with its test (T625) | 5 rows |
| data | `gemrb/unhardcoded/{bgee,bg2ee,iwdee,pstee}` | 274 files, 1.3 MB |

**Kept**, as an original game or the demo reaches it:

| What | Why |
|---|---|
| PVRZ and BAM V2 (`blood/image/pvrz.blood`, `bam.blood`) | `demo/override/firescis.BAM` and `swirl.bam` are BAM V2 with the pages `MOS*.PVRZ` |
| the flag `EnhancedEffects` (`GFFlags.ENHANCED_EFFECTS`) and `EnhancedCastingSounds` | IWD2 sets the first, BG2 and PST the second. They only sound like the enhanced editions |
| the 12 opcodes of `bgee` that `bg2` lacks but `iwd`, `how` or `iwd2` name (SlowPoison, FloatText, StaticCharge, RemoveEffect, AlterAnimation and others) | an original game reaches them |
| the bits of ToBEx in `blood/formats/effect.blood` | a mod of the original BG2. No document promises mods, so in doubt it is kept |
| `GameCheck.IsBG1OrEE`, `IsBG2OrEE`, `UsesBG2GUI` in the scripts | the original game takes these branches |
| `gemrb/GUIScripts` with its branches for these games | unchanged until this workstream deletes the folder |

The task is about one stage: 8 h at the likely pace, 16 h at the pessimistic one. That is inside the margin of the
estimate for this workstream, which stays.

## Acceptance

- All ported tests pass; differential trace suite passes on demo, BG1 and BG2.
- Full play-through checklist for BG1 and BG2 (manual, tracked as issues), and for each other game whose
  phase was reached. A game whose files never came in is released as "ported, not verified with game data", see
  [Game data on the machine](README.md#game-data-on-the-machine).
- No C++ or Python in the repository except third-party FFI headers.
