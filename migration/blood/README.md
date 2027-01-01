# GemRB → Blood migration plan

Plan to port GemRB (C++14 engine + embedded Python GUI scripts) to the
[Blood](https://github.com/anomalyco/blood) language, with SDL2 through FFI
for windowing, rendering and input. This deviates from the first plan, which used
Blood's `ui` package, and [the user approved it](01-strategy.md#deviation-sdl2-instead-of-ui).
The use of `ui` stays open until it is tested further.

The work has six phases, in the order that the user set on 2027-01-01 (see [03-phases.md](03-phases.md),
with the estimates):

1. demo and the original BG1 and BG2 run on the Blood engine with the existing Python GUI scripts, unchanged.
2. The GUI scripts of these games are ported to Blood ([WS-15b](ws-15-gui-scripts.md)).
3. IWD and HoW.
4. PST.
5. IWD2.
6. BGEE and BG2EE, which the user put at the very end.

The phases 3 to 6 each need the files of their game from the user.

Toolchain observed on the dev machine: Blood **v0.0.23** (`~/.blood`). Blood is
pre-alpha with no backward compatibility before 1.0, so the toolchain is pinned
(see [WS-00](ws-00-bootstrap.md)).

The C++ reference is upstream GemRB as of `7be01c551` (2026-12-25), which is the last upstream commit
in `master` of this fork. See [Upstream](01-strategy.md#upstream) for how later
upstream changes are taken.

## Documents

| File | Content |
|---|---|
| [00-architecture.md](00-architecture.md) | Current GemRB architecture and main concepts |
| [01-strategy.md](01-strategy.md) | Migration strategy, no C++/Blood bridge, UI kit mapping, risks |
| [02-test-parity.md](02-test-parity.md) | Existing tests and how they gate each workstream |
| [03-phases.md](03-phases.md) | The six phases, their exit checks, what the user has to supply, and the estimates |
| [stage.md](stage.md) | How an agent runs one stage of a workstream, and the prompt that starts it |
| `ws-NN-*.md` | One file per workstream: scope, inputs, deliverables, acceptance tests |

## Size of the work

| Area | Lines |
|---|---|
| C++ `gemrb/core` | ~115k (core 49k, GameScript 23k, Scriptable 19k, GUI 16k, misc 8k) |
| C++ `gemrb/plugins` | ~55k (GUIScript 14k, opcodes 13k, SDLVideo 5k, players 6k, importers ~17k) |
| C++ `gemrb/includes` | ~19k (constants, bundled `fmt`) |
| Python `gemrb/GUIScripts` | ~42k (shared + bg1, bg2, iwd, iwd2, pst, demo) |
| Tests (GoogleTest) | 24 files, ~240 test cases |

## Workstreams

| WS | Name | Depends on | Order |
|---|---|---|---|
| [00](ws-00-bootstrap.md) | Bootstrap: workspace, trace hooks, test harness | – | done |
| [01](ws-01-foundations.md) | Foundations: strings, logging, geometry, hashing, RNG, constants | 00 | done |
| [02](ws-02-streams-vfs.md) | Streams, VFS, file cache | 01 | done |
| [03](ws-03-resources.md) | Resource manager, archives (KEY/BIF/SAV), plugin registry → services | 02 | done |
| [04](ws-04-text-tables.md) | Text tables: 2DA, IDS, INI, TLK, GameData tables | 03 | done |
| [05](ws-05-images.md) | Palette, sprites, image formats, BAM animations | 03 | done |
| [07](ws-07-audio.md) | Audio backend, decoders, ambients, music | 02 | done |
| [06](ws-06-game-formats.md) | Game data formats: CRE ITM SPL EFF STO DLG PRO ARE WED WMP GAM CHU | 04, 05 | done |
| [09](ws-09-host-render.md) | Window host, renderer, input (replaces SDLVideo) | 01, 05 | done |
| [08](ws-08-movies.md) | Movie players (BIK, MVE) | 05, 07, 09 | done |
| [11](ws-11-world.md) | World model: map, pathfinding, actors, inventory, spells, projectiles | 04, 06 | done |
| [15s](ws-15-gui-scripts.md#spike) | Spike: CPython in a Blood program, calls in both directions | 00; 09 and 07 for one check each | done |
| [12](ws-12-effects.md) | Effect queue and opcodes (FX): stages 1 to 4 and 7 | 11 | 3, phase 1 |
| – | Blood 0.0.30 and question B of `ui-evaluation` (OpenSpec changes `blood-0-0-30`, `ui-evaluation`) | 12 (stage 7) | 4, phase 1, a proposal |
| [13](ws-13-gamescript.md) | GameScript (BCS actions/triggers/objects), dialogs | 11, 12 (stage 7) | 5, phase 1 |
| [14](ws-14-savegame.md) | Save/load, writers | 06, 11 | 6, phase 1 |
| [10](ws-10-gui.md) | GUI views/controls, fonts and text system | 09, 06 (CHU) | 7, phase 1 |
| [16](ws-16-interface-core.md) | Interface/main loop, GameControl, map controls, config, without GUI scripts | 07, 09, 10, 11, 13, 14 | 8, phase 1 |
| [15a](ws-15-gui-scripts.md#15a-python-on-the-blood-engine) | GUI scripting: the Python scripts of demo, BG1 and BG2, unchanged, on the Blood engine | 15s, 10, 11, 13, 14, 16 | 9, phase 1 |
| [15b](ws-15-gui-scripts.md#15b-port-of-the-scripts-to-blood) | Port the shared GUIScripts and those of demo, BG1 and BG2 to Blood | 15a and the user's approval | 10, phase 2 |
| 12, 15a, 15b | IWD and HoW: `IWDOpcodes` (WS-12 stage 5), then the scripts of `iwd` with Python and in Blood | phase 2, the game files | 11, phase 3 |
| 12, 15a, 15b | PST: `PSTOpcodes` (WS-12 stage 6), then the scripts of `pst` with Python and in Blood | phase 3, the game files | 12, phase 4 |
| 15a, 15b | IWD2: the scripts of `iwd2` with Python and in Blood | phase 4, the game files | 13, phase 5 |
| – | BGEE and BG2EE: tests and fixes on their files, with the scripts of `bg2`. Then Python is removed | phase 5, the game files | 14, phase 6 |
| [17](ws-17-platforms-release.md) | Platforms, packaging, tools, C++ removal | all | 15, after phase 6, a proposal |

WS-16 needs WS-12 through WS-13. WS-10 and WS-14 depend on nothing after WS-11, so either can move
forward in the order, for example when a decision of the other one is open. The phases 3 to 6 keep their
order also if the files of a game are missing: see [03-phases.md](03-phases.md#what-the-user-has-to-supply).

## Dependency graph

```mermaid
graph TD
  WS00[00 bootstrap] --> WS01[01 foundations]
  WS01 --> WS02[02 streams/VFS]
  WS02 --> WS03[03 resources]
  WS02 --> WS07[07 audio]
  WS03 --> WS04[04 text tables]
  WS03 --> WS05[05 images]
  WS04 --> WS06[06 game formats]
  WS05 --> WS06
  WS01 --> WS09[09 host/render]
  WS05 --> WS09
  WS09 --> WS10[10 GUI]
  WS06 --> WS10
  WS04 --> WS11[11 world]
  WS06 --> WS11
  WS05 --> WS08[08 movies]
  WS07 --> WS08
  WS09 --> WS08
  WS11 --> WS12[12 effects]
  WS11 --> WS13[13 GameScript]
  WS12 --> WS13
  WS06 --> WS14[14 savegame]
  WS11 --> WS14
  WS00 --> WS15s[15s spike: CPython]
  WS07 --> WS15s
  WS09 --> WS15s
  WS15s -.->|done before| WS12
  WS15s --> WS15a[15a Python GUI scripts]
  WS10 --> WS15a
  WS11 --> WS15a
  WS13 --> WS15a
  WS14 --> WS15a
  WS10 --> WS16[16 interface core]
  WS11 --> WS16
  WS13 --> WS16
  WS07 --> WS16
  WS09 --> WS16
  WS14 --> WS16
  WS16 --> WS15a
  WS15a -->|user approves: phase 1| WS15b[15b GUI scripts of demo, BG1, BG2 in Blood]
  WS15b -->|phase 2| P3[phase 3: IWD, HoW]
  WS12 -.->|stage 5| P3
  P3 --> P4[phase 4: PST]
  WS12 -.->|stage 6| P4
  P4 --> P5[phase 5: IWD2]
  P5 --> P6[phase 6: BGEE, BG2EE, Python removed]
  P6 --> WS17[17 platforms/release]
  WS16 --> WS17
  WS08 --> WS17
```

The dotted line from the spike is an order, not a need of code: the result of the spike changed the design of WS-12 to WS-16 ([report](python-spike/REPORT.md)).
The dotted lines from WS-12 are its stages 5 and 6, which wait for the phase of their game. WS-13 needs only the stages 1 to 4 and 7.
The upgrade to Blood 0.0.30 is not in the graph: it runs between WS-12 (stage 7) and WS-13.

Critical path: 11 → 15s → 12 (stages 1 to 4, 7) → 13 → 16 → 15a → 15b → phase 3 → phase 4 → phase 5 → phase 6 → 17. WS-14 and WS-10 must be merged before WS-16.

## Order of work on one machine

All work runs on one machine with 8 threads and 14 GB of memory, in one container. A full gate
(`blood/check.sh full`) uses all of it for about 20 minutes, and two `blood test` runs at the same time
slow each other down, as the second one gets one worker. So the workstreams are done one after the
other, in the order of the table, and inside a workstream:

- One container, and one gate or test run at a time.
- Only these may run beside a gate or beside each other: writing code and tests, reading, planning
  and reviews.
- At most one C++ build at a time, and not beside a full gate unless `check.sh` starts it itself.
- Stages or slices of one workstream may be written at the same time if they share no files. Their
  gates run one after the other.

The limits of the container and the open tasks for the box are in
[WS-00](ws-00-bootstrap.md#development-box-follow-up).

## Game data on the machine

| Game | Files | Used for |
|---|---|---|
| demo | in the repository (`demo/`) | all automated tests. It has no spell, store, effect or projectile file |
| BG1 (original) | on the machine, mounted at `/game` by the recipe `blood-dev-box-game` | to be used, see below |
| BG2 (original) | on the machine, not mounted | to be used, see below. Phase 1 needs it mounted from stage 7 of WS-12 on |
| IWD, HoW, IWD2, PST, the enhanced editions | none | nothing |

- **BG1 and BG2:** from WS-12 on, each workstream adds tests with the tag `game` that run both engines
  on the files of an installed game: every file of the formats it reads, and at least one trace of a
  whole tick with scripts and effects. They are skipped without the files, and run before the user is
  notified. Task for WS-00: let the recipe mount more than one game.
- **Games without files** are ported from the C++ code and tested with the tables of
  `gemrb/unhardcoded` and with fixtures. Their state is called "ported, not verified with game data" in
  every report, and they have no play-through until somebody supplies the files. No workstream may
  claim more for them. The user supplies the files for the phases 3 to 6, each by the start of its phase
  ([03-phases.md](03-phases.md#what-the-user-has-to-supply)).

## Branch workflow

These rules apply to every operation: workstreams, parts of a workstream, fixes,
toolchain upgrades and changes to this plan.

1. **Base branch:** `blood-migration` is the base for all migration work. Start
   from it, compare against it and merge only into it. Never branch from, or
   merge migration work into, `master`.
2. **One branch per operation:** create a new feature branch for each operation
   and never commit directly to `blood-migration`. Name it `blood/<operation>`,
   for example `blood/ws-01-foundations`. (`blood-migration/<operation>` is not
   possible: git cannot hold a branch and a folder of the same name.)
   ```sh
   git fetch origin
   git switch -c blood/ws-01-foundations origin/blood-migration
   ```
   For an Orca workspace, pass `--base-branch blood-migration`.
3. **Push, notify, wait:** push the feature branch after each slice of a stage, as a copy of
   the work ([stage.md](stage.md#push)). When the checks pass, push it and
   tell the user the scope of the change:
   - branch name and commits (`git log --oneline origin/blood-migration..HEAD`),
   - files changed (`git diff --stat origin/blood-migration...HEAD`),
   - what changed and why, including effects on behavior,
   - check results, deviations from this plan and open problems.

   Then stop. **The user decides** whether the branch is merged into
   `blood-migration`. Do not merge without an explicit yes for that branch.
   Silence, passing checks or an approved plan is not a yes. If the user asks for
   changes, commit them to the same branch, push and notify again.
4. **Dependencies:** a workstream starts only after the workstreams it depends on
   are merged into `blood-migration`.
5. **No CI:** do not add, change, run or wait for CI (`.github/workflows/`).
   Run every check locally in the development environment (`blood-dev-box`) and
   report the results in the notification.

## Rules for every workstream

1. Port the existing tests of the module to Blood **first**. They must fail
   before the port and pass after it.
2. Until WS-17 deletes the C++ code, run the C++ GoogleTest and the Blood test on
   the same fixtures locally. Both must pass.
3. Keep file formats, save games and game data byte-compatible. Differential
   tests against the C++ implementation are the oracle where no test exists.
   Where Blood may differ from C++ is in
   [Known differences](02-test-parity.md#known-differences).
4. Every workstream ends with the [local gates](02-test-parity.md#local-gates) that are active for
   it. The C++ module stays as the reference until WS-17.
5. Never link C++ and Blood code: no exported C functions, no shims, no build option for it. See
   [01-strategy.md](01-strategy.md#no-bridge-between-c-and-blood).
