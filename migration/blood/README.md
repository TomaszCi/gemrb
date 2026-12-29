# GemRB → Blood migration plan

Plan to port GemRB (C++14 engine + embedded Python GUI scripts) to the
[Blood](https://github.com/anomalyco/blood) language, with SDL2 through FFI
for windowing, rendering and input. This deviates from the first plan, which used
Blood's `ui` package, and [the user approved it](01-strategy.md#deviation-sdl2-instead-of-ui).
The use of `ui` stays open until it is tested further.

The Blood engine first runs the existing Python GUI scripts unchanged. They are ported to Blood
once the user accepts the result (see [WS-15](ws-15-gui-scripts.md)).

Toolchain observed on the dev machine: Blood **v0.0.23** (`~/.blood`). Blood is
pre-alpha with no backward compatibility before 1.0, so the toolchain is pinned
(see [WS-00](ws-00-bootstrap.md)).

## Documents

| File | Content |
|---|---|
| [00-architecture.md](00-architecture.md) | Current GemRB architecture and main concepts |
| [01-strategy.md](01-strategy.md) | Migration strategy, no C++/Blood bridge, UI kit mapping, risks |
| [02-test-parity.md](02-test-parity.md) | Existing tests and how they gate each workstream |
| `ws-NN-*.md` | One file per workstream: scope, inputs, deliverables, acceptance tests |

## Size of the work

| Area | Lines |
|---|---|
| C++ `gemrb/core` | ~94k (core 49k, GameScript 23k, Scriptable 19k, GUI 16k, misc 8k) |
| C++ `gemrb/plugins` | ~55k (GUIScript 14k, opcodes 13k, SDLVideo 5k, players 6k, importers ~17k) |
| C++ `gemrb/includes` | ~19k (constants, bundled `fmt`) |
| Python `gemrb/GUIScripts` | ~42k (shared + bg1, bg2, iwd, iwd2, pst, demo) |
| Tests (GoogleTest) | 24 files, ~240 test cases |

## Workstreams

| WS | Name | Depends on | Parallel wave |
|---|---|---|---|
| [00](ws-00-bootstrap.md) | Bootstrap: workspace, trace hooks, test harness | – | 0 |
| [01](ws-01-foundations.md) | Foundations: strings, logging, geometry, hashing, RNG, constants | 00 | 1 |
| [02](ws-02-streams-vfs.md) | Streams, VFS, file cache | 01 | 2 |
| [03](ws-03-resources.md) | Resource manager, archives (KEY/BIF/SAV), plugin registry → services | 02 | 3 |
| [04](ws-04-text-tables.md) | Text tables: 2DA, IDS, INI, TLK, GameData tables | 03 | 4 |
| [05](ws-05-images.md) | Palette, sprites, image formats, BAM animations | 03 | 4 |
| [07](ws-07-audio.md) | Audio backend, decoders, ambients, music | 02 | 3 |
| [06](ws-06-game-formats.md) | Game data formats: CRE ITM SPL EFF STO DLG PRO ARE WED WMP GAM CHU | 04, 05 | 5 |
| [09](ws-09-host-render.md) | Window host, renderer, input (replaces SDLVideo) | 01, 05 | 5 |
| [10](ws-10-gui.md) | GUI views/controls, fonts and text system | 09, 06 (CHU) | 6 |
| [11](ws-11-world.md) | World model: map, pathfinding, actors, inventory, spells, projectiles | 04, 06 | 6 |
| [08](ws-08-movies.md) | Movie players (BIK, MVE) | 05, 07, 09 | 6 |
| [12](ws-12-effects.md) | Effect queue and opcodes (FX, IWD, PST) | 11 | 7 |
| [13](ws-13-gamescript.md) | GameScript (BCS actions/triggers/objects), dialogs | 11, 12 | 8 |
| [14](ws-14-savegame.md) | Save/load, writers | 06, 11 | 7 |
| [15a](ws-15-gui-scripts.md#15a-python-on-the-blood-engine) | GUI scripting: the Python scripts, unchanged, on the Blood engine | 10 (spike), 11, 13, 14, 16 (gate) | 9 |
| [16](ws-16-interface-core.md) | Interface/main loop, GameControl, map controls, config | 10, 11, 13 | 9 |
| [15b](ws-15-gui-scripts.md#15b-port-of-the-scripts-to-blood) | Port GUIScripts to Blood per game, remove Python | 15a and the user's approval | 10 |
| [17](ws-17-platforms-release.md) | Platforms, packaging, tools, C++ removal | all | 11 |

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
  WS10 --> WS15a[15a Python GUI scripts]
  WS11 --> WS15a
  WS13 --> WS15a
  WS14 --> WS15a
  WS10 --> WS16[16 interface core]
  WS11 --> WS16
  WS13 --> WS16
  WS16 --> WS15a
  WS15a -->|user approves| WS15b[15b GUI scripts in Blood]
  WS15b --> WS17[17 platforms/release]
  WS16 --> WS17
  WS08 --> WS17
```

Critical path: 00 → 01 → 02 → 03 → 04/05 → 06 → 11 → 12 → 13 → 16 → 15a → 15b → 17.
Wave 1–5 leaves (parsers, decoders) parallelize well. Waves 6–9 are coupled
through `Interface`/`Game`/`Map` and need tight coordination (see
[01-strategy.md](01-strategy.md#phase-b-core-flip)).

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
3. **Push, notify, wait:** when the checks pass, push the feature branch and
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
4. Every workstream ends with: Blood tests green, `blood lint` clean, `demo/` game
   boots (local `xvfb` run). The C++ module stays as the reference until WS-17.
5. Never link C++ and Blood code: no exported C functions, no shims, no build option for it. See
   [01-strategy.md](01-strategy.md#no-bridge-between-c-and-blood).
