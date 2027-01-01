# Phases and estimates

The user set these priorities on 2027-01-01, and on the same day put BGEE and BG2EE at the very end. The order is fixed.
BG1 and BG2 in the phases 1 and 2 are the original games, not the enhanced editions. A phase is reached when its exit
check passes and the user says so.

| Phase | Goal | Work | Exit check |
|---|---|---|---|
| 1 | demo, BG1 and BG2 run on the Blood engine with the Python GUI scripts, unchanged | WS-12 stages 4 and 7, WS-13, WS-14, WS-10, WS-16, WS-15a for these three games | the [gate of WS-15a](ws-15-gui-scripts.md#gate-between-15a-and-15b), which now also asks for BG2 |
| 2 | migrate the UI: the GUI scripts of demo, BG1 and BG2 are Blood code | WS-15b: shared scripts, demo, bg1, bg2 | the recorded sessions of phase 1 give the same `GemRB.*` calls with the Blood scripts. The three games start without CPython. The user plays BG1 and BG2 by hand with the list of the gate |
| 3 | IWD and HoW | WS-12 stage 5, 15a and 15b for `iwd` | the tests with the tag `game` pass on the files of the game. A recorded session runs with the unchanged Python scripts, then gives the same calls with the Blood scripts. The user plays the list of the gate by hand |
| 4 | PST | WS-12 stage 6, 15a and 15b for `pst` | the same as 3 |
| 5 | IWD2 | 15a and 15b for `iwd2` | the same as 3 |
| 6 | BGEE and BG2EE | tests and fixes on their files, then `gemrb.python` is deleted | the same as 3 with the scripts of `bg2`, which these games use, as far as the C++ engine gets: see [The enhanced editions](#the-enhanced-editions). No package of the workspace binds CPython |

After phase 6: [WS-17](ws-17-platforms-release.md).

## Decisions and proposals

- **"Migrate UI" is WS-15b**, the port of the GUI scripts to Blood (decided by the user on 2027-01-01). A move
  to Blood's native `ui` package is no part of the six phases or of their estimates. SDL2 stays the host. Whether `ui`
  replaces it is decided by further tests, see [01-strategy.md](01-strategy.md#deviation-sdl2-instead-of-ui).
- **The gate before 15b stays.** It is the exit of phase 1, and the user decides it. Each later game has the same gate
  in small before its own scripts are ported.
- **Each game runs with Python first, then its scripts are ported.** The oracle of 15b is the sequence of calls that the
  Python scripts make on the Blood engine, so this costs no extra work. Consequence: CPython and `gemrb.python` stay in
  the workspace until the end of phase 6: BGEE and BG2EE have no scripts of their own, but the parts for them in the scripts of
  `bg2` and in the shared ones need the run with Python as their oracle. A game that has switched does not start them.
- **The C++ tree stays until WS-17.** It is the oracle of the opcodes and scripts of phases 3 to 6.
- **Proposal, not asked by the user:** WS-17 comes after phase 6, as a consequence of the new last phase. Its Linux package can move to the end of phase 2 if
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
| WS-10, WS-14, WS-16 | shared code. The parts for one game are single lines behind a feature flag | all in phase 1 |
| formats, world, rules of the third edition | done in WS-06 and WS-11 for all games | stay done |
| the enhanced editions | see below | nothing that is planned leaves the phases 1 to 5 |

What phase 1 ports for IWD, PST, IWD2 and the enhanced editions keeps the state "ported, not verified with game data" until the phase of
that game.

## The enhanced editions

Checked against the code on 2027-01-01. The port cannot do more than its oracle, so the exit of phase 6 is: BGEE and
BG2EE do on the Blood engine what they do on the C++ engine, and what C++ lacks is listed as a known gap.

| Part | In C++ | For the port |
|---|---|---|
| GUI scripts | no folder of their own: `bgee` and `bg2ee` use `GUIScripts/bg2` (`GUIScript.cpp:13250`), with about 30 branches (`GameCheck.IsBGEE`, `IsBG2EE`) in shared and `bg2` scripts. No `GemRB` function is theirs alone | ported in phase 2 with their files, verified in phase 6 |
| Windows | `guiid.chu` and `guils.chu` come from `unhardcoded/bgee` and `bg2ee`. The `.menu` and Lua UI of these games is not read | a known gap, it stays |
| Formats | PVRZ, BAM V2, MOS V2, TIS with PVRZ pages, texts in UTF-8 (`Interface.cpp:1623`) | PVRZ, BAM V2 and MOS V2 are done in WS-05 (`blood/image`). The rest is verified in phase 6 |
| Opcodes | 353 names in `effects.ids`, all in `FXOpcodes.cpp`. 30 are not in `bg2`, 18 of them in no original game: 5 have a handler (8399 to 8686), 10 only keep the effect (`fx_generic_effect`), 3 are not written (`fx_crash`) | in stage 4 of WS-12, which is running. Its scope stays. The 13 without a handler are a known gap |
| Rules | the flag `HasEEEffects`, in 14 C++ files | ported with each file, already used in `blood/fx` and `blood/world` |
| Actions and triggers | in the shared files. Which ones only these games use is in their archives | as for WS-13 above: the last stage may wait for phase 6 |
| Movies | WBM through libVLC (`VLCPlayer`) | left out by WS-08, and a non-goal. Movies are skipped |

No document in the repository says how far these games can be played with the C++ engine. The first run in phase 6 shows
it, on both engines.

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
| the game files of BGEE and BG2EE | start of phase 6 | 2027-01-31 |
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

### All phases

Days from 2027-01-01.

| Phase | Work that sets the time | Likely days | Reached, likely | Pessimistic days | Reached, pessimistic |
|---|---|---|---|---|---|
| 1 | table above | 15 | 2027-01-16 | 39 | 2027-02-09 |
| 2 | 27.9k lines of Python: 3.1 days at 9k a day, factor 1.5 and 4 | 5 | 2027-01-21 | 12 | 2027-02-21 |
| 3 | stage 5 (0.5), scripts 2.5k (0.3), 1 function, first run on the files of IWD | 3 | 2027-01-24 | 9 | 2027-03-02 |
| 4 | stage 6 (0.3), scripts 5.5k (0.6), 14 functions, maze and bestiary. PST differs most | 4 | 2027-01-28 | 12 | 2027-03-14 |
| 5 | scripts 6.4k (0.7), 9 functions, first run of the third edition rules on game files | 3 | 2027-01-31 | 10 | 2027-03-24 |
| 6 | no port: first run of two games on their files, on both engines. A guess, as for phase 3 | 3 | 2027-02-03 | 10 | 2027-04-03 |
| WS-17 | Linux package, tools, removal of C++ and of the Python scripts | 2 | 2027-02-05 | 6 | 2027-04-09 |

Not in the numbers: the waits of [What the user has to supply](#what-the-user-has-to-supply), the one
[sync with upstream](01-strategy.md#upstream) after the gate of 15a, and any test of `ui` as the host.

### What drives the spread

- Faults that only a real game shows. Phases 1 and 3 to 6 each have a first run on the files of a game, and no such run
  has happened yet.
- Stops of the agents at night: a quota limit, or a command that waits for the user.
- The number of defects of C++ in a stage. WS-12 has found more than 100 so far, and each one needs a test.
- The compiler. Blood is pre-alpha, and the upgrade can refuse code that 0.0.23 takes.
- Speed. If a frame or a tick misses its [target](ws-16-interface-core.md#performance-and-memory), `gemrb.host` changes.

### When to estimate again

- At the end of each phase.
- After the first stage of WS-13: it shows whether the pace of the opcodes holds for scripts.
- After the first stage of WS-16 and the start window of `demo` in WS-15a: they give the first measured pace for work
  against a game.
- After the first game of 15b (`demo`): it gives the pace for the port of Python.
