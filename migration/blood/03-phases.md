# Phases and estimates

The user set these priorities on 2027-01-01. The order is fixed.
BG1 and BG2 in the phases 1 and 2 are the original games. The enhanced editions are [not ported](#the-enhanced-editions-are-not-ported). A phase is reached when its exit
check passes and the user says so.

| Phase | Goal | Work | Exit check |
|---|---|---|---|
| 1 | demo, BG1 and BG2 run on the Blood engine with the Python GUI scripts, unchanged | WS-12 stages 4 and 7, WS-13, WS-14, WS-10, WS-16, WS-15a for these three games | the [gate of WS-15a](ws-15-gui-scripts.md#gate-between-15a-and-15b), which now also asks for BG2 |
| 2 | migrate the UI: the GUI scripts of demo, BG1 and BG2 are Blood code | WS-15b: shared scripts, demo, bg1, bg2 | the recorded sessions of phase 1 give the same `GemRB.*` calls with the Blood scripts. The three games start without CPython. The user plays BG1 and BG2 by hand with the list of the gate |
| 3 | IWD and HoW | WS-12 stage 5, 15a and 15b for `iwd` | the tests with the tag `game` pass on the files of the game. A recorded session runs with the unchanged Python scripts, then gives the same calls with the Blood scripts. The user plays the list of the gate by hand |
| 4 | PST | WS-12 stage 6, 15a and 15b for `pst` | the same as 3 |
| 5 | IWD2 | 15a and 15b for `iwd2`, then `gemrb.python` is deleted | the same as 3, and no package of the workspace binds CPython |

After phase 5: [WS-17](ws-17-platforms-release.md).

## Decisions and proposals

- **"Migrate UI" is WS-15b**, the port of the GUI scripts to Blood (decided by the user on 2027-01-01). A move
  to Blood's native `ui` package is no part of the five phases or of their estimates. SDL2 stays the host. Whether `ui`
  replaces it is decided by further tests, see [01-strategy.md](01-strategy.md#deviation-sdl2-instead-of-ui).
- **The gate before 15b stays.** It is the exit of phase 1, and the user decides it. Each later game has the same gate
  in small before its own scripts are ported.
- **Each game runs with Python first, then its scripts are ported.** The oracle of 15b is the sequence of calls that the
  Python scripts make on the Blood engine, so this costs no extra work. Consequence: CPython and `gemrb.python` stay in
  the workspace until the end of phase 5. A game that has switched does not start them.
- **The C++ tree stays until WS-17.** It is the oracle of the opcodes and scripts of phases 3 to 5.
- **Proposal, not asked by the user:** WS-17 comes after phase 5. Its Linux package can move to the end of phase 2 if
  a release of the BG games is wanted. The removal of C++ cannot move.
- **Proposal:** the upgrade to Blood 0.0.30 and question B of `ui-evaluation` run after stage 7 of WS-12 and before
  WS-13. The user decided "after WS-12" when WS-12 still had stages 5 and 6 in it, and WS-10 needs the answer.

## What moved out of phase 1

Checked against the code on 2027-01-01.

| Work | Finding | Result |
|---|---|---|
| `IWDOpcodes.cpp` (3.4k lines, WS-12 stage 5) | none of its 114 names is in the `effects.ids` of `bg1`, `bg2`, `bgee` or `bg2ee`. 46 are in `iwd` and `how`, 108 in `iwd2` | phase 3, as a whole. A split for IWD2 would save about 6 hours in phase 3 and cost a second plan, review and gate |
| `PSTOpcodes.cpp` (1.3k lines, stage 6) | none of its 25 names is in the `effects.ids` of the BG games. One is in `iwd` and `how`, two in `iwd2` | phase 4. Until then these opcodes do nothing in IWD and IWD2, and the arm `not_ported` and its `shortcut:` stay |
| WS-12 stage 7 (ticks with effects, tests with BG1 and BG2) | needs no opcode of stages 5 and 6 | phase 1, right after stage 4 |
| `GemRB` functions of the GUI (280) | demo, bg1, bg2 and the shared scripts name 254. Only `pst` names 14 more (maze, bestiary, map), only `iwd2` 9, and `VerbalConstant` only `iwd` and `iwd2` | these 24 move to phases 3 to 5. The others are phase 1 |
| GUI scripts (42k lines) | shared 20.8k, demo 0.7k, bg1 2.3k, bg2 4.0k; iwd 2.5k, pst 5.5k, iwd2 6.4k | 27.9k in phase 2, the rest with its game |
| Actions and triggers (WS-13) | 515 actions and 378 triggers in shared files, with the games mixed line by line. Which game uses which is in the `action.ids` and `trigger.ids` of the game archives, not in the repository | all in phase 1. The planner may move functions that no IDS file of demo, BG1 and BG2 names into a last stage for phase 3, if that is a stage or more |
| WS-10, WS-14, WS-16 | shared code. The parts for one game are single lines behind a feature flag | all in phase 1, except what only PST has (next row) |
| features that only PST has, and are not ported yet | decided by the user on 2027-01-02, in stage 1 of WS-14 | phase 4. What exists stays, with its tests. Open from WS-14: the sight range of everybody by the level of the Nameless One, when a game is loaded (`GAMImporter.cpp:186` to 188) and after a level up (`GUIScript.cpp:247`), where Blood has a constant (`World.visual_range`). The actions of an area that run once more when it goes (`Game.cpp:750` to 829). Opcode 187 as `PlayBAM1` (open point 11 of WS-14) |
| formats, world, rules of the third edition | done in WS-06 and WS-11 for all games | stay done |
| the enhanced editions | out of scope since 2027-01-01, see below | what only they reach is not ported. Too little to change an estimate |

What phase 1 ports for IWD, PST and IWD2 keeps the state "ported, not verified with game data" until the phase of
that game.

## The enhanced editions are not ported

The user decided on 2027-01-01: BGEE, BG2EE, IWD EE and PST EE are out of scope. From now on code that only these
games reach is not ported.

**What counts.** Checked against the seven settings that stay: demo, `bg1`, `bg2`, `iwd`, `how`, `iwd2`, `pst`
(`gemrb/unhardcoded/<game>`, `demo/override`), and `gemrb/tests/minimal`.

| Kind | Only the enhanced editions reach it, if |
|---|---|
| a branch in C++ | it runs only with the flag `HasEEEffects` (`GFFlags::HAS_EE_EFFECTS`), which is 0 in all `gemrb.ini` of the seven, or only for a game type `bgee`, `bg2ee`, `iwdee` or `pstee` |
| an opcode | none of the `effects.ids` of `bg1`, `bg2`, `iwd`, `how`, `iwd2` and `pst` names it. These are 18: AnimationOverrideData, CastSpellOnCriticalMiss, ChangeBackstab, ChangeCritical, CriticalMissModifier, DisableRest, DisplayEyesOverlay, EnchantmentBonus, EnchantmentVsCreatureType, IWDEEMonsterSummoning, IgnoreReputationBreakingPoint, MakeUnselectable, MinimumBaseStats, ModalStateCheck, SaveVsSchoolModifier, SevenEyes, Spell:ApplySpellOnMove, SwapHP |
| an action or a trigger | no `action.ids` or `trigger.ids` of the seven names it. These files are in the game archives, so while the files of a game are missing, the function is ported |
| a branch of a GUI script (15b) | its condition is `GameCheck.IsBGEE`, `IsBG2EE`, `IsPSTEE` or `IsAnyEE`. In `IsBG1OrEE`, `IsBG2OrEE` and `UsesBG2GUI` only the original game counts |
| data, formats, movies | the folders `unhardcoded/{bgee,bg2ee,iwdee,pstee}`, MOS V2, TIS with PVRZ pages, the fields of the enhanced editions in GAM files, texts in UTF-8 by game type (`Interface.cpp:1623`), WBM movies (`VLCPlayer`). Not PVRZ and BAM V2, which the demo uses |

In doubt it is not EE-only, and it is ported.

**How to leave it out.** The code takes the way of the original games, and the place gets the comment
`// not ported: EE (<C++ file>:<line>)`, so that `git grep -n 'not ported: EE' -- blood` lists all of them. It is no
`shortcut:`, as nothing waits for it, and it gets no D number, as it is no defect and no original game reaches it.
An opcode that is left out is handled as one that `effects.ids` does not name.

**Tests and traces.** New vectors, tests and traces use only the seven settings. A part that is left out needs no test,
and no step that undoes it in a trace ([Known differences](02-test-parity.md#known-differences)), since a trace of an
original game never reaches it.

**The tests of the enhanced editions are gone** (decided by the user on 2027-01-02): the Blood tests, the cases of the
generator and the vectors for `bgee`, `bg2ee`, `iwdee` and `pstee`, and the saved game `ee.gam`. With them went the
rows D1024, D1048 and D1168 of `blood/AGENTS.md`, which only these games reach: the Blood code for the three is still
there, without a test, until the cleanup below. What stays: tests of a rule of the original games that only use the
files of `bg2ee` as their place (`ZeroStats`, D1043, D1178, and five tests in `opcode_*_tests.blood`), and the switch
`ee` of `Effect.normalize` with its vectors.

**What is ported already** is removed later, with the other cleanup: a task of
[WS-17](ws-17-platforms-release.md#removal-of-the-code-of-the-enhanced-editions), with the list. Nobody removes it
before that. A stage that was planned before this decision (stage 4 of WS-12) may finish as planned.

**Python (15a).** `gemrb/GUIScripts` stays unchanged, so its branches for these games stay and never run.

## What the user has to supply

None of this time is in the estimates below.

| What | Needed by | Likely date |
|---|---|---|
| BG2 mounted in the container beside BG1 (task of [WS-00](README.md#game-data-on-the-machine)) | stage 7 of WS-12 | 2027-01-02 |
| a yes for each merge, and decisions where a plan file says "ask the user" | each stage | |
| play BG1 and BG2 by hand with the list of the gate | end of phases 1 and 2 | 2027-01-16, 2027-01-21 |
| the game files of IWD and HoW | start of phase 3 | 2027-01-21 |
| the game files of PST | start of phase 4 | 2027-01-24 |
| the game files of IWD2 | start of phase 5 | 2027-01-28 |
| play each of these games by hand | end of its phase | |

Without the files of a game its phase is not reached. The work can still be done from the C++ code, and the game keeps
the state "ported, not verified with game data". The next phase then starts, and the open one is checked when the
files come.

## Estimates

The work is done by agents on one machine, one stage at a time. The numbers are calendar days, with nights and the
short waits that were in the measured time.

### Measured

From `git log --all --date=iso` and `.e2e-first/*/log.md`. History starts on 2026-12-26.

| Work | C++ lines | Stages | From, to (UTC) | Time | For one stage |
|---|---|---|---|---|---|
| WS-00 to WS-09, leaf modules | not used | | 12-26 00:00 to 12-27 23:01 | 2 days | |
| WS-11 | 42k | 13 | 12-27 23:58 to 12-31 11:44 | 3.5 days | 6.4 h, 3.2k lines |
| WS-11 stage 13 alone | | 1 | 12-30 20:29 to 12-31 11:36 | 15.1 h, 8 h of it a stopped command at night | |
| WS-12 stages 1 to 3 | 9.9k | 3 | 12-31 14:44 to 01-01 12:06 | 21.4 h (6 h 8 min, 6 h 53 min, 8 h 58 min) | 7.1 h, 3.3k lines |
| WS-12 stage 4, running | 2.2k | 3 of 5 slices | 01-01 12:48 to 16:49 | 4 h so far | |

- In WS-11 up to three stages ran at the same time, with a lighter method. The WS-12 numbers are the method of now
  ([stage.md](stage.md)), so they are the basis.
- A merge by the user took minutes, once 2.7 h. On 2026-12-28 a quota limit stopped the agents twice.
- **Nothing is measured for work against real games:** the main loop, the Python host, recorded sessions, play by hand.

### Pace

- **Likely:** 8 h for a stage of 3k C++ lines, so 3 stages or 9k lines a day.
- **Pessimistic:** 16 h for a stage, as stage 13 of WS-11 with its stop.
- Work without a measured pace gets a factor on top: 2 to 3 likely, 6 to 9 pessimistic. These factors are guesses.

### Phase 1

| Work | Size | Stages | Likely | Pessimistic | Basis |
|---|---|---|---|---|---|
| WS-12 stage 4, the rest | 2 slices, reviews, gate | | 0.3 | 0.5 | measured |
| WS-12 stage 7 | tests, no port | 1 | 0.5 | 2 | first run on all files of BG1 and BG2 |
| Blood 0.0.30, `ui-evaluation` B | | | 0.5 | 1.5 | a trial of the upgrade passed |
| WS-13 | 23.6k | 8 | 3 | 6 | measured pace |
| WS-14 | 1.1k and what it inherits | 2 | 0.7 | 1.5 | measured pace |
| WS-10 | 11.5k | 4 | 1.5 | 4 | measured pace. Pictures are a new kind of oracle |
| WS-16 | 11.9k | 4 | 3 | 8 | 1.3 days by lines, factor 2 and 6 |
| WS-15a for demo, BG1, BG2 | 14.6k | 5 | 5 | 15 | 1.7 days by lines, factor 3 and 9 |
| **Sum** | | | **15** | **39** | |

#### Milestones inside phase 1

What the user can try before the phase ends. The split of the 5 (15) days of WS-15a over its
[steps](ws-15-gui-scripts.md#steps) is a guess: 0.5 (1.5) for the oracle, 1.5 (4.5) for demo, 2 (6) for bg1, 1 (3) for
bg2 and the gate.

| Milestone | What the user can try | Work that ends it | Likely | Pessimistic |
|---|---|---|---|---|
| demo area in a window | walk and click in the area of the demo. No windows of the scripts | WS-16 | day 9.5, 2027-01-10 | day 23.5, 2027-01-24 |
| demo playable | start window, new game, inventory, map, save and load | WS-15a step 3 | day 11.5, 2027-01-12 | day 29.5, 2027-01-30 |
| BG1 playable | the list of the gate by hand, in BG1 | WS-15a step 4, `bg1` | day 13.5, 2027-01-14 | day 35.5, 2027-02-05 |
| BG2 and the gate | the same in BG2. Phase 1 is reached | WS-15a step 4, `bg2`, and the gate | day 15, 2027-01-16 | day 39, 2027-02-09 |

About 5 of the 15 likely days are margin: the factors make 3 days of the 1.3 that WS-16 has by lines, and 5 of the 1.7
of WS-15a. The end of WS-16 is the first point that shows whether the margin is needed, so the estimate is made again
there.

### All phases

Days from 2027-01-01.

| Phase | Work that sets the time | Likely days | Reached, likely | Pessimistic days | Reached, pessimistic |
|---|---|---|---|---|---|
| 1 | table above | 15 | 2027-01-16 | 39 | 2027-02-09 |
| 2 | 27.9k lines of Python: 3.1 days at 9k a day, factor 1.5 and 4 | 5 | 2027-01-21 | 12 | 2027-02-21 |
| 3 | stage 5 (0.5), scripts 2.5k (0.3), 1 function, first run on the files of IWD | 3 | 2027-01-24 | 9 | 2027-03-02 |
| 4 | stage 6 (0.3), scripts 5.5k (0.6), 14 functions, maze and bestiary. PST differs most | 4 | 2027-01-28 | 12 | 2027-03-14 |
| 5 | scripts 6.4k (0.7), 9 functions, first run of the third edition rules on game files | 3 | 2027-01-31 | 10 | 2027-03-24 |
| WS-17 | Linux package, tools, removal of C++ and of the Python scripts | 2 | 2027-02-02 | 6 | 2027-03-30 |

Not in the numbers: the waits of [What the user has to supply](#what-the-user-has-to-supply), the one
[sync with upstream](01-strategy.md#upstream) after the gate of 15a, and any test of `ui` as the host.

### What drives the spread

- Faults that only a real game shows. Phases 1 and 3 to 5 each have a first run on the files of a game, and no such run
  has happened yet.
- Stops of the agents at night: a quota limit, or a command that waits for the user.
- The number of defects of C++ in a stage. WS-12 has found more than 100 so far, and each one needs a test.
- The compiler. Blood is pre-alpha, and the upgrade can refuse code that 0.0.23 takes.
- Speed. If a frame or a tick misses its [target](ws-16-interface-core.md#performance-and-memory), `gemrb.host` changes.

### When to estimate again

- At the end of each phase.
- After the first stage of WS-13: it shows whether the pace of the opcodes holds for scripts.
- After the first stage of WS-16, at the end of WS-16, and after the start window of `demo` in WS-15a: they give the
  first measured pace for work against a game, and show how much of the margin of phase 1 is needed.
- After the first game of 15b (`demo`): it gives the pace for the port of Python.
