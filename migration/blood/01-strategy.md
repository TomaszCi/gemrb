# Migration strategy

## Goals

- One Blood workspace that builds the whole engine, with no C++ and no Python.
  Python GUI scripts on the Blood engine are a temporary stage on the way there.
- `ui` (Blood's native GPU UI package) was to replace SDL for windows, rendering,
  input and GUI. WS-09 uses SDL2 instead, see [below](#deviation-sdl2-instead-of-ui).
- The order of delivery is the five phases of [03-phases.md](03-phases.md): first demo, BG1 and BG2, then
  IWD, PST and IWD2.
- Same game data, same save files, same behavior as the C++ engine, measured by
  the existing tests plus differential tests.

## Non-goals (for the first release)

- New features or gameplay changes.
- Platforms Blood cannot target: Vita, Amiga, SDL 1.2 builds. Android is open
  (see [WS-17](ws-17-platforms-release.md)).
- The enhanced editions: BGEE, BG2EE, IWD EE and PST EE. The user decided on 2027-01-01 that they are not ported.
  Code that only they reach is left out from then on, and what is ported already is removed in
  [WS-17](ws-17-platforms-release.md#removal-of-the-code-of-the-enhanced-editions): see
  [03-phases.md](03-phases.md#the-enhanced-editions-are-not-ported).
- Visual redesign of the original game GUI (see UI kit mapping below).

## Three phases

The phases A to C say which code is ported together. They are not the phases 1 to 5 of
[03-phases.md](03-phases.md), which say which game runs when: phase 1 there ends inside of phase C, with 15a.

### No bridge between C++ and Blood

The C++ engine and the Blood code are never linked together, in either direction: no `@export` functions for the
engine, no static library or generated header, no CMake option that needs the Blood toolchain, no shims. An earlier
bridge (`USE_BLOOD`, package `gemrb.cabi`) was deleted. The core shares raw pointers and globals, so most modules
could not use it, and its code would be thrown away with the C++ tree.

The C++ code is only the reference. It gives the oracle through files: vectors (`blood_vectors`) and traces
(`GEMRB_TRACE`). FFI from Blood to third-party C libraries, such as SDL2, OpenAL, libvorbis, iconv and
CPython, is not a bridge.

### Phase A: leaf modules (WS-00 to WS-09)

Leaf modules (parsers, decoders, data structures) are ported first, as Blood packages that nothing in C++ calls.

Rules:
- The C++ code of a ported module stays unchanged, and the C++ GoogleTests keep running, until WS-17 deletes the
  whole C++ tree.
- The ported tests run in Blood (`blood test`) on the same fixture files.
- Where the C++ tests have gaps, the Blood code is compared with committed vectors that the C++ code wrote.

Phase-A modules: Strings, MurmurHash, RNG, Geometry, Streams, VFS,
2DA/IDS/INI/TLK, all image decoders, BIF/KEY/SAV, ACM/OGG/WAV, BIK/MVE decoders,
CRE/ITM/SPL/EFF/STO/DLG/PRO/ARE/WED/WMP/GAM readers.

### Phase B: core flip (WS-10 to WS-16)

`Interface`, `Game`, `Map`, `Actor`, `EffectQueue`, `GameScript` and the GUI
share raw pointers and globals, so they are ported together:

1. Port them in Blood behind the Blood-side data model built in phase A, as a
   new engine `gemrb.engine` that does not link C++.
2. Run both engines side by side locally on the same inputs (differential tests,
   see [02-test-parity.md](02-test-parity.md#differential-oracle)).
3. Switch the executable to the Blood engine when the full parity suite passes.

During phase B the C++ engine stays shippable.

### Upstream

Upstream GemRB goes on while the port runs. The fork has no remote for it yet, and its `master` stops
at the commit named in [README.md](README.md).

- The C++ tree is frozen at that commit until the gate of WS-15a, except for the fixes of
  [Known differences](02-test-parity.md#known-differences). No upstream change is merged before
  it, as each one can change committed vectors.
- When a workstream is planned, its planner reads what upstream changed in the files of that
  workstream (`git log <base>..upstream/master -- <files>`), and lists the fixes that matter in the
  workstream file. They are ported after parity, not during it.
- After the gate of WS-15a there is one sync: merge upstream into `master` and then into
  `blood-migration`, regenerate the vectors, and port what changed. The base in `README.md` moves
  with it.
- A defect of the C++ code that the port finds is a report for upstream. It is written as a draft,
  and the user decides whether it is sent.

### Phase C: GUI scripts and cleanup (WS-15, WS-17)

The user decided this order on 2026-12-29 (see [WS-15](ws-15-gui-scripts.md)):

1. The Blood engine embeds CPython and runs the existing GUI scripts unchanged.
2. The user decides whether the game works well enough.
3. Only then the GUI scripts are ported to Blood modules per game, and CPython is removed.

Since 2027-01-01 this is done for demo, BG1 and BG2 first (phases 1 and 2), and then once for each of IWD, PST
and IWD2 (phases 3 to 5). CPython is removed when the last game has switched, at the end of phase 5.

Then CMake, the C++ tree, the plugin system and Python are removed.

## Mapping C++ concepts to Blood

| C++ GemRB | Blood |
|---|---|
| Plugin + `PluginMgr` + `SClass_ID` lookup | `service` per role (`ImageImporter`, `ResourceSource`, `AudioBackend`, ...) with one `layer` per implementation; format dispatch with an `enum ResType` and `match` |
| Virtual classes (`Scriptable` hierarchy) | No `dyn`: a shared struct `ScriptCore` in `Actor`, `Door`, `Container`, `Region`, `Area` and `Game`, and `enum ScriptableRef` with their ids, or generic `<T: Trait>` |
| `Holder<T>` ref counting | Single owner + ids. The `World` of `gemrb.world` owns all objects (actors in an `Arena<Actor>`), and they refer to each other by id (`ActorId`, `AreaId`). `Shared<T>` only for cross-task data |
| Raw back-pointers (Actor → Map → Game) | Pass `mut World` explicitly, and look up by id |
| Global `core` | Explicit `Engine` state passed to functions, plus services for host access (`std.sys.Fs`, `std.sys.Clock`, audio, video) |
| Exceptions / error codes | `fails { E }`, `?`, `??`, `try`/`catch` |
| Callbacks (`std::function`, Python callables) | Message enums (`Msg`) handled by `on(mut State, move Msg, ...)` — second-class closures cannot be stored |
| `DataStream` | `std.bytes` readers over owned buffers; `bind.Pack` for fixed headers |
| `fmt` | String interpolation `"$x ${e}"` |
| zlib | `std.compress` (deflate) |
| libpng | `image` package |
| FreeType/TTF | open since WS-09 does not use `ui`: WS-10 decides, e.g. FFI to FreeType |
| SDL video/input | FFI `extern service` to SDL2, drawing in software (`gemrb.host`) |
| SDL/OpenAL audio | FFI `extern service` to OpenAL (or `audio` package if it gains device output) |
| GoogleTest | `test` blocks in `*_tests.blood`; `provide { std.sys.MemFs }` for file fixtures; `pkg/verify` for properties and model checks |

## Deviation: SDL2 instead of `ui`

The user approved SDL2 for WS-09 on 2026-12-27. **The use of `ui` stays open** and needs more tests.
`Host` is a small service, so a layer for `ui` can replace SDL2 later.

On 2027-01-01 the user decided that "migrate the UI" in the [phases](03-phases.md) is the port of the GUI scripts
(WS-15b), and that a move to `ui` as a whole is "to be determined by further testing". So SDL2 is the plan for all five
phases, and no phase or estimate has `ui` in it.

State of `ui` 0.0.23 on Linux:

| Capability | Result | How it was checked |
|---|---|---|
| Build a program with `ui` | fails: Blood compiles the C code of packages without inline assembly, which `ui` uses to name its libraries | run |
| Open a window, show a frame of the game with `v.image`, exact pixels, time per frame | unknown, a probe is written but does not build | not run |
| Mouse | left button, moves and vertical wheel; other buttons and the horizontal wheel are dropped | read (X11, Wayland) |
| Keys | presses and repeats; releases do not reach the program | read (X11, Wayland) |
| Touch, gamepad | no code for them | read |
| Images | `Window.upload_image`, `replace_image` and `v.image` exist; `upload_external` does nothing on Linux | read |
| `v.canvas` | no images, at most 256 strokes and 128 triangles per canvas | read |
| `gpu` package | only the simulated layer `Gpu.Sim` | read |
| `ui.kit` controls, text and fonts, full screen, pointer grab, clipboard, text input, macOS and Windows | unknown | not tested |

The tests are planned in the OpenSpec change `ui-evaluation` (branch `blood/ui-evaluation`).

## UI kit mapping

This section was written for `ui`. With SDL2 as the host, game windows and the area viewport are drawn on a
`gemrb.host.Surface`, and WS-10 has to decide how the engine-own windows are made; `ui.kit` stays an option.

The Infinity Engine GUI is art: MOS backgrounds, BAM button frames, BAM/TTF
fonts, positions from CHU files. Drawing it with stock `ui.kit` controls would
change the look of every game. The plan uses a hybrid:

- **Game windows** (CHU-based): one Blood `View` per CHU window. Each control is
  drawn from the game's sprites on a `Surface`, at CHU coordinates. Clicks come from
  `gemrb.host.Events`.
  Look and pixel positions stay as in the original.
- **Engine-own windows** (console, GemRB options, debug overlays, launcher /
  game picker, error dialogs): stock `ui.kit` controls (`button`, `switch`,
  `field`, `segments`, lists). This is where the native kit gives most value.
- **Area viewport** (`GameControl`): a `Surface` on which the tile map, actors,
  effects and fog are drawn each frame.

Decision to confirm with maintainers: if a full native-kit restyle of game menus
is wanted, add it as a later, separate workstream after parity.

## Ownership

The hardest design change. Blood checks single ownership at compile time with no
reference counting. The world model of C++ is a graph of pointers. In Blood (`World` exists since WS-11, the rest is the target):

```
Engine
 ├─ World
 │   ├─ actors: Arena<Actor>    all live actors
 │   ├─ areas: Vec<Area>        { actors: Vec<ActorId>, doors: Vec<Door>, containers: Vec<Container>, ... }
 │   ├─ game: Game              { party: Vec<ActorId>, npcs: Vec<ActorId>, journal, time, ... }
 │   ├─ control: Control        what the player, the dialogs and the options decide
 │   └─ events: Vec<WorldEvent> what the windows, the sound and the screen have to do
 ├─ ResourceCache (owned buffers, LRU by ResRef)
 └─ Gui  { windows: Vec<Window>, focus, modal stack }
```

The actors belong to the world and not to their area, so an actor stays the same object when it travels.
Cross references are ids, never borrows that outlive a tick. Effects, actions and
triggers take `mut World` and an id. What the world needs from later workstreams are services
(`Effects`, `Scripts`, `GuiRules`), see "World" in [blood/AGENTS.md](../../blood/AGENTS.md).

## Risks

| Risk | Mitigation |
|---|---|
| Blood is pre-alpha; no compatibility before 1.0 | Pin `toolchain` in `workspace.blood`; upgrade on one dedicated feature branch with `share/migrations/UPGRADE.md` |
| Ownership checker has known gaps | Run tests with `--guard` in every gate |
| `ui` on Linux needs Clang 19+, Vulkan, `wgpu-native` v29 in `/usr/local`, Wayland/XCB dev packages | Not needed while WS-09 uses SDL2, which has its `dummy` driver for tests |
| No `dyn`, no generic trait methods | Enums + services, decided per workstream (see table above) |
| Second-class closures | GUI and engine callbacks become message enums |
| Python GUI scripts (42k lines) must be rewritten | Run them unchanged on the Blood engine first, then port per game, in the order of the [phases](03-phases.md); keep a script-call trace as oracle |
| Scripts call the engine while the engine calls them, but Blood allows one mutable owner of `Engine`. No C code calls Blood yet | Spike before WS-12 starts (see [WS-15](ws-15-gui-scripts.md#spike)) |
| Actor/Effect/GameScript behavior is large and under-tested | Differential runs against the C++ engine with recorded inputs. Defects of C++ are fixed and noted, never copied, see [Known differences](02-test-parity.md#known-differences) |
| Windows support in Blood is experimental, and there is no machine with macOS or Windows | Linux is the only target that is tested; see [WS-17](ws-17-platforms-release.md) |
| The C++ reference is built with `-ffast-math`, and one vector file depends on link-time optimization | A pinned reference build, see [02-test-parity.md](02-test-parity.md#reference-build) |
| Nobody has measured the speed of the whole engine in Blood | Targets and benchmarks, see [WS-16](ws-16-interface-core.md#performance-and-memory) |
| The toolchain and the image come from the network at build time | An offline copy, see [WS-00](ws-00-bootstrap.md#development-box-follow-up) |
| Upstream GemRB changes during the port | Frozen base and one sync, see [Upstream](#upstream) |
| License: GemRB is GPL-2.0-or-later, Blood and its packages are MIT | Compatible; keep SPDX headers on ported files (REUSE.toml) |
