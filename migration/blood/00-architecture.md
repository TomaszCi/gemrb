# Current architecture of GemRB

GemRB reimplements the BioWare Infinity Engine (Baldur's Gate 1/2, Icewind
Dale 1/2, Planescape: Torment, plus EE variants and a free `demo`). It reads the
original game data and runs the original scripts.

## Layers

```
 +--------------------------------------------------------------+
 | GUIScripts (Python, per game: bg1 bg2 iwd iwd2 pst demo)     |  menus, char-gen,
 |   GUICommon, GUIClasses, LevelUp, Spellbook, ...             |  inventory, journal
 +------------------------ GemRB Python module ----------------+
 | plugins/GUIScript  (CPython embedding, ~281 API methods)     |
 +--------------------------------------------------------------+
 | core: Interface (global `core`, owns everything, main loop)  |
 |  - GUI: WindowManager, View/Window/Control tree, GameControl |
 |  - World: Game, Map, TileMap, Scriptable hierarchy, PathFinder|
 |  - Rules: EffectQueue, Inventory, Spellbook, Projectile      |
 |  - GameScript: BCS triggers/actions/objects, Dialog          |
 |  - Data: GameData (cached tables), ResourceManager, VFS      |
 |  - Media: Video (abstract), Audio (abstract), MoviePlayer    |
 +------------------------ Plugin interfaces ------------------+
 | plugins: format importers, opcodes, SDLVideo, SDLAudio,      |
 |          OpenALAudio, BIK/MVE/VLC players, ZLib, TTF         |
 +--------------------------------------------------------------+
 | SDL 1.2/2, OpenGL/GLES, OpenAL, Python 3, zlib, libpng,      |
 | FreeType, libvorbis, libvlc, iconv                           |
 +--------------------------------------------------------------+
```

## Main concepts

### Interface (god object)
`core/Interface.{h,cpp}` (4.3k lines) is the global hub (`core`). It loads the
configuration (`InterfaceConfig`), initializes plugins, owns the game, the window
manager, the script engine, caches, the calendar, and runs `Main()`:
`HandleFlags()` → `GameLoop()` → `winmgr->DrawWindows()` each frame.
`Interface.h` is included by 104 files. This coupling is the main obstacle to a
module-by-module port.

### Plugin system
`PluginMgr` registers plugins by `SClass_ID` (resource type) or by interface type.
Plugins build as shared modules (or statically with `STATIC_LINK`) and declare
themselves via `plugindef.h` macros. Kinds:
- **Resource importers** (`ImporterBase` subclasses): 2DA, IDS, INI, TLK, BAM,
  MOS, TIS, PVRZ, PLT, BMP, PNG, CRE, ITM, SPL, EFF, STO, DLG, PRO, ARE, WED,
  WMP, GAM, CHU, KEY, BIF, SAV, WAV, OGG, ACM, MUS, TTF.
- **Resource sources**: `KEYImporter` (chitin.key + BIFs), `DirectoryImporter`
  (override folders), `NullSource`.
- **Drivers**: `SDLVideo` (SDL1.2/SDL2, optional GL shaders), `SDLAudio`,
  `OpenALAudio`, `NullSound`.
- **Movie players**: `BIKPlayer`, `MVEPlayer`, `VLCPlayer`.
- **Opcodes**: `FXOpcodes`, `IWDOpcodes`, `PSTOpcodes` register effect handlers.
- **Script engine**: `GUIScript` (Python).

### Resources and VFS
`ResourceManager` searches an ordered list of `ResourceSource`s (override dirs,
saves, cache, BIF archives) for a `ResRef` (8-char name) + type. Data is read
through `DataStream` (`FileStream`, `MemoryStream`, `SlicedStream`,
`MappedFileMemoryStream`). `System/VFS` handles case-insensitive paths.
`FileCache` extracts compressed BIF entries to a cache dir.

### Game data tables
`GameData` caches tables (2DA via `TableMgr`, IDS symbols, INI via
`DataFileMgr`), items, spells, effects, palettes, factories (animations, images).
`gemrb/unhardcoded/<game>/` holds GemRB's own tables that replace values the
original engine hard-coded.

### World model
- `Game`: party, NPCs, global variables, journal, loaded `Map`s, time
  (`GlobalTimer`, `Calendar`).
- `Map`: an area. Holds the `TileMap` (WED/TIS), search map / height map / light
  map, actors, doors, containers, info points, ambients, spawns, area animations,
  projectiles, particles. Ticks scripts and movement each AI update.
- `Scriptable` hierarchy: `Scriptable` → `Selectable` → `Movable` → `Actor`;
  `Scriptable` → `Highlightable` → `Door` / `Container` / `InfoPoint`.
  `Actor.cpp` alone is 11.9k lines (stats, combat, leveling, animation state).
- `PathFinder` + `PathFinderScheduler` + `BucketPriorityQueue`: A* on the
  search map with actor size.
- `CharAnimations`: maps animation IDs to BAM resources per orientation/stance.
- `Inventory`, `Item`, `Spell`, `Spellbook`, `Store`, `Projectile`,
  `ProjectileServer`, `Particles`, `Light`, `FogRenderer`, `WorldMap`.

### Effects
`EffectQueue` holds `Effect`s on actors. Each opcode has a handler function
registered by an opcode plugin. 13k lines across FX/IWD/PST opcodes. Effects
change stats every tick, timed or permanent.

### GameScript
`GameScript/` parses compiled BCS scripts (`ParseBCS`, `ParseText`) into
condition/response blocks. Triggers (`Triggers.cpp`, 4.9k) are evaluated against
`Object` selectors (`Objects.cpp`, `Matching.cpp`, `Targets.cpp`); responses run
actions (`Actions.cpp`, 8k) as a per-Scriptable action queue. `Dialog` +
`DialogHandler` run DLG conversations, which use the same triggers/actions.

### GUI
Retained view tree: `View` → `Window`, `Control` → `Button`, `Label`, `TextArea`,
`TextEdit`, `ScrollBar`, `ScrollView`, `Slider`, `Progressbar`, `MapControl`,
`WorldMapControl`, `GameControl` (the area viewport, 3k lines). Windows are
loaded from CHU files (`CHUImporter`, `GUIFactory`) and skinned with
MOS/BAM art. `WindowManager` handles z-order, modality, focus, tooltips.
`EventMgr` translates platform events (mouse, keys, touch, gamepad) and
`KeyMap` binds keys to script functions. Text uses `TextSystem/Font` (BAM or TTF
fonts), `GemMarkup` (`[color=...]` markup) and `TextContainer` layout.

### GUI scripts
Nearly all non-world UI logic is Python. The engine calls named Python functions
(`OnLoad`, window callbacks, `EnterGame`, ...). Scripts call the `GemRB` module
(`GUIScript.cpp`, 14k lines): window/control creation, actor stats, inventory,
game state. `GUIClasses.py` wraps engine handles into Python objects. Shared
scripts live in `GUIScripts/`; per-game overrides in `GUIScripts/<game>/`.

### Video and audio
`Video` abstracts the backend: `Sprite2D` (paletted or RGBA), `VideoBuffer`
layers, blit flags (tint, grey, shadow, blend), `Pixels`/`RLE` blitters.
`SDLVideo` implements it. Audio: `AudioBackend` (buffers, sources, streams),
`Ambient`/`AmbientMgr`, `MusicLoop` (MUS playlists of ACM), `SpatialMonitor`
(positional audio).

### Ownership model
`Holder<T>` intrusive ref counting (`Held<T>`), raw pointers between world
objects (Map ↔ Actor ↔ Game), `ResRef` fixed-size strings, global singletons.
This is the part of the design that maps worst onto Blood's single-owner,
no-RC model (see [01-strategy.md](01-strategy.md#ownership)).

## Build and tests

- CMake ≥ 3.25, C++14. Options: SDL backend, OpenGL, Python version, optional
  audio/video libs. Targets: `gemrb_core` (lib), plugins, `gemrb` (exe).
- `USE_TESTS=ON` builds GoogleTest suites: `Test_gemrb_core` and per-plugin
  tests (2DA, IDS, INI, BMP, PVRZ, SDLAudio ring buffer). Fixtures live in
  `gemrb/tests/resources`, a tiny game in `gemrb/tests/minimal`, the demo game in
  `demo/` (used by `LiveGameFixture` through `demo/tester.cfg`).
- CI (`.github/workflows/builder.yml`): Linux/macOS/Windows builds, `make test`
  under `xvfb`, a demo run, an AppImage run on `gemrb/tests/minimal`.
- Platforms: Linux, macOS, Windows, Android, Vita, Amiga (see `platforms/`).
