## Code changes

- `blood/world/`: the package `gemrb.world`, one file per area as listed under "Stages", each with its `_tests.blood`. It depends on `gemrb.collections`,
  `gemrb.formats`, `gemrb.geom`, `gemrb.ie`, `gemrb.image`, `gemrb.log`, `gemrb.res`, `gemrb.rng`, `gemrb.streams` and `gemrb.strings`, not on `gemrb.audio` and `gemrb.host`.
- `blood/testkit-world/`: the package `gemrb.testkit.world` with `with_demo_game`. It depends on `gemrb.world`, and `gemrb.world` has it in `test_deps`.
  Blood 0.0.23 accepts this cycle through `test_deps` (probed with two packages).
- `blood/testkit/testkit.blood`: the placeholder `with_demo_game` and its test go away.
- `blood/e2e/WorldVectors.h`: the vectors of this workstream. `Vectors.cpp` only includes it before `main` and calls it there.
- `blood/e2e/core_tests.py`, new: runs `Test_gemrb_core` in 4 parts, see "How to run". Its function that makes a folder for one engine is also used by `vectors_e2e.py`.
- `blood/e2e/vectors_e2e.py`: names the new scenarios, and starts each `blood_vectors` in a folder of its own. `gemrb/tests/resources/foundations/`: `world.txt`, `world_ticks.txt`, `known_differences_world.txt`.
- `blood/AGENTS.md`: a section "World" with the replacements, the interfaces for later workstreams and the differences. `migration/blood/ws-11-world.md`,
  `01-strategy.md` (owner of the actors) and `02-test-parity.md` (`with_demo_game`): the deviations.

No file of the C++ engine changes.

## Data model (11a)

```
World
 ├─ rules: Rules            tables and feature flags of the game, read only after loading
 ├─ tables: Tables          the cache of gemrb.formats
 ├─ rng: Rng                one generator, as the order of draws has to be that of C++
 ├─ next_id: u32            10000 at first, raised before each use
 ├─ game: Game              party and NPCs as Vec<ActorId>, variables, journal, time, own ScriptCore
 ├─ areas: Vec<Area>        doors, containers, regions, animations, projectiles, particles; actors as Vec<ActorId>
 ├─ actors: Arena<Actor>    all live actors
 ├─ paths: Paths            waiting requests and results
 ├─ control: Control        what the later workstreams set: viewport, dialog and cutscene flags, options
 └─ events: Vec<WorldEvent>
```

- **Ids** are `struct { id: u32 }` with one type per kind: `ActorId`, `AreaId`. A door, container or region has its area too: `DoorId { area, id }`. The number is the global
  id of C++ and unique over all kinds. `Arena<T>` maps ids to slots. A slot is used again, an id never. Overflow is an error, as in C++.
- **`ScriptableRef`** is `Actor(ActorId)`, `Door(DoorId)`, `Container(ContainerId)`, `Region(RegionId)`, `Area(AreaId)` or `Game`. `World.find(id: u32) -> Option<ScriptableRef>`
  replaces `GetScriptableByGlobalID`. Scripts and effects store the bare number, as saved games do.
- **Gone objects:** `World.actor(id)` and the other lookups give an `Option`. References are never cleared, and nobody may keep a view across a call that takes `mut World`.
  Actors marked for removal during a tick leave the arena where C++ deletes them.
- **`ScriptCore`** is embedded in all scriptables: names of the 8 scripts, queue of `Action`, current action with its state and ticks, triggers, timers, wait, flags `IF_*`,
  locals, last objects, dialog, spell being cast, text over the head, position and box. `Action` and `Trigger` are plain data, with the fields of the C++ classes and
  `ObjectSelector` as numbers and a name. WS-13 parses into them.
- **`Actor`** has `ScriptCore`, `Motion` (of `Movable`), base and modified stats as `Vec<u32>` of 256, `Inventory`, `Spellbook`, `EffectList`, `ArmorClass`, `ToHit`,
  `PersonalStats`, the animation state and names. Stage 1 declares all fields. A later stage adds fields only to the struct in its own file.
- **Borrowing:** a function that needs one object takes it as `mut` with `Rules`. One that needs the object and the world takes `mut World` and an id. Where both are needed at
  once, take the object out with `std.mem.take` or `replace` and put it back; code called meanwhile sees it missing, so such a section must not call a service.

## Interfaces to later workstreams

| Interface | Operations | Used for | Taken by |
|---|---|---|---|
| service `Effects`, layer `Effects.Off` | `apply_all(mut world, actor)`, `apply(mut world, effects, target, caster, at)`, `clean_up(mut world, actor)` | `ApplyAllEffects`, `core->ApplyEffect`, `ApplyEffectQueue`, `Cleanup`, dispelling | WS-12 |
| service `Scripts`, layer `Scripts.Off` | `run(mut world, who, slot, continuing) -> ScriptResult`, `execute(mut world, who, action)`, `compile(text) -> Option<Action>`, `check(mut world, who, trigger) -> bool` | `GameScript::Update`, `ExecuteAction`, `GenerateAction`, triggers of stores | WS-13 |
| service `GuiRules`, layer `GuiRules.Off` | `can_level_up(world, actor) -> bool`, `apply_feats(mut world, actor)` | `LUCommon.CanLevelUp` and `ApplyFeats`, whose result the world needs at once | WS-15 |
| list `World.events` of `WorldEvent` | `Message` (text or reference, color, speaker, tokens), `Sound` (name, preset, channel, place), `StopSound`, `Song`, `Refresh` (flags `EF_*`), `Window` (death, reform, load screen, clock, maze), `Pause`, `Fade`, `Viewport`, `Ambients`, `Movie` | `displaymsg`, audio, `SetEventFlag`, `RunFunction` without a result, `GameControl` | WS-10, WS-15, WS-16 |
| data `World.control` | viewport, flags of the dialog, cutscene, frozen scripts, options of the player, difficulty | questions to `GameControl`, the dictionary and `core->HasFeedback` | WS-16 sets it |
| draw lists | `World.draw_list(area, viewport) -> Vec<DrawItem>` with kind, id, box, tint, flags and covering walls; `draw_actor`, `draw_projectile`, `draw_particles`, `draw_compound` | everything named `Draw*` | WS-16 draws it |
| data `EffectList` | `add`, `remove_*`, `find_*`, `bonus_*`, `sum_damage_reduction`, `is_immune_to_weapon` | questions and removal that need no opcode | WS-12 extends it |

`Off` layers: effects are neither applied nor removed, an action ends at once, no script or trigger is true, nobody can level up. The numbers of opcodes that C++ finds by
name (`EffectRef`) come from `effects.ids` when the rules load, so created effects have their opcode without WS-12. A missing name gives no effect.

## Boundaries

Everything of the files named in `migration/blood/ws-11-world.md` is ported in the stage given, except for the rows marked "out".

| C++ | Here | Out, and who takes it |
|---|---|---|
| `Map`: tile maps, search map, height, light, `MapNote`, `Entrance`, `Spawn`, `RestHeader`, tracking, fog, queues, all lookups, containers, projectiles, animations | stages 3, 4, 5, 12, 13 | |
| `Map::DrawMap` and all `Draw*`, `RedrawScreenStencil`, `SetDrawingStencil*`, `DrawDebugOverlay` | order, boxes, covering walls (`SelectObject`, `WallsIntersectingRegion`), stage 3 | pixels, stencils, debug overlay: WS-16. `DrawPortal` creates its animation in the tick, so it is here |
| `Map::PlayAreaSong`, `SetupAmbients`, `MapReverb.*` | choice of the song and list of ambients as events; the reverb exists as `gemrb.audio.reverb_of` | playing: WS-16 |
| `Map::MoveToNewArea`, `UseExit`, `ClearTrap`, `SeeSpellCast`, `Shout` | stage 5, as stage 4 did not need them | the action that travel gives to an actor runs with WS-13 |
| `Map::UpdateEffects` | the call at its place in the tick | `apply_all`: WS-12 |
| `TileMap.*`, `TileOverlay.*`, `Tile.h` | objects, sizes, overlays, tiles of doors, stage 3 | `DrawOverlays`: WS-16 |
| `TileProps.*`, `OccupancyBitmap.h`, `PathFinder.*`, `PathFinderRequest.h` | stage 2 | |
| `BucketPriorityQueue.h` | exists as `gemrb.collections.CellQueue` | |
| `PathFinderScheduler.*` | `Paths` with the modes `Immediate` and `Queued`, stage 2 | threads, snapshots, locks and back-off: not ported (see "Paths") |
| `AreaAnimation.*` | stage 3 | `Draw`: WS-16 |
| `Scriptable.*`: queue, triggers, timers, ticking | stage 4 | `SetScript`, `ExecuteScript`, `AddAction(string)` reach `Scripts`; the contents: WS-13. `GetDialog` gives a name; dialogs: WS-13 |
| `Scriptable.*`: `CanCast`, `CastSpell*`, `SpellCast`, `CreateProjectile`, `ModifyProjectile`, wild surges, `SpellcraftCheck` | stage 12 | applying the effects: WS-12 |
| `Selectable`, `Movable`, `Highlightable`, `Door`, `Container`, `InfoPoint`, `TileObject`, `OverHeadText` | stage 4; `SetCursor` as data | `DrawCircle`, `DrawOutline`, `Container::Draw`, text over heads: WS-16 |
| `Actor`: stats, all `pcf_*`, `InitActorTables`, `UpdateActorConfig`, `Refresh*`, `NewStat`, `NewBase`, levels, `CreateDerivedStats*`, `ApplyKit`, `ApplyClab*`, `ApplyFeats` | stage 6 | the effects of abilities are listed; applying them: WS-12. `LUCommon`: WS-15 |
| `Actor`: `GetToHit`, `GetDefense`, `GetSavingThrow`, `InitRound`, `PerformAttack`, damage formulas, `CombatInfo.*`, `Damage`, `Die`, `CheckOnDeath`, `Resurrect` | stage 7 | the opcode "Damage" that calls `Damage` after a hit: WS-12 |
| `Actor`: modal states, hiding, `Turn`, `TryUsingMagicDevice`, skills, `Panic`, `OverrideActions`, `LearnSpell`, experience, verbal constants, sounds, stances, `UpdateActorState`, quick slots and rows of buttons, `PCStatStruct.*` | stage 8 | texts of actions reach `Scripts.compile`: WS-13. Row of buttons on the screen: WS-15 |
| `Actor::Draw`, `DrawActorSprite`, `CopyPortrait` | boxes, tint and parts, stage 11 | pixels: WS-16. Portraits load with `gemrb.image`: WS-10, WS-15 |
| `Actor::UseItem`, `UseItemPoint`, `ChargeItem`, `Unusable`, `Disabled`, `GetItemSlotInfo` | stage 9; those that make a projectile in stage 12 | |
| `Inventory.*`, `Item.*`, `ItemMgr.*`, `Store.*` | stage 9; readers exist in `gemrb.formats` | `BuildGlowEffect` gives an effect: WS-12 applies it |
| `Spell.*`, `Spellbook.*` | stage 10 | blocks of effects are lists: WS-12 applies them |
| `Game.*`: party, selection, areas, time, rest, weather, journal, experience, variables, banter | stage 5 | `DrawWeather`, `ApplyGlobalTint` as pixels: WS-16. `SendHotKey` adds a trigger here; the key comes from WS-16 |
| `Game::ConsolidateParty` | the slots, stage 5 | refreshing the effects: stage 6. Modal spells: stage 8 |
| `Game::DelMap`, unloading areas with `MAX_MAPS_LOADED` | `World.remove_area`, stage 1, and `exit_spawns`, stage 5 | when an area goes, and the familiar who comes to the protagonist: WS-14, as an area that is dropped without the archive loses its changes |
| `Game::PartyMemberDied`, `ReactToDeath` | stage 7 | |
| `Game::ResetPartyCommentTimes` | stage 8 | |
| `Game::SetMasterArea`, `SetFamiliar`, saved and plane locations | public fields: `Game.master_areas`, `familiars`, `places`, `plane_places` | |
| `Game`: saved areas (`saveGameAREExtractor`), state for a save, `CheckForReplacementActor` (`npclevel.2da`), which `PlacePersistents` calls | the `World` loads from `SavedGame` and `Area` values | writing and the archive: WS-14 |
| `GlobalTimer.*` | stage 5, with the time as a parameter and the limits of the viewport from the size of the area | `UpdateProjectiles`: stage 12. Color of the fade on the screen, and the length of a tick by "Maximum Frame Rate": WS-16 |
| `Calendar.*`, `WorldMap.*`, `IniSpawn.*` | stage 5; the parser of spawns exists as `SpawnFile` | icons and background of the map: WS-10 |
| `CharAnimations.*`, `PolymorphCache.h`, `ScriptedAnimation.*` | stage 11 | `GetPaperdollImage` gives its two sprites here; showing them: WS-15 |
| `Projectile.*`, `ProjectileServer.*`, `Particles.*` | stage 12 | `Draw*`: WS-16. Applying the effects: WS-12 |
| `Light.*` | exists as `gemrb.host.light` | |
| all `dump()` | not ported, the vectors have their own lines | the console: WS-10 |

## Paths

`Paths` holds at most one waiting request for each actor. `Immediate` answers inside of the call. `Queued` answers when the tick ends, highest priority first, then the
oldest. A request for a removed actor or area is dropped, and the actor falls back to `NoMovement`. A request older than 60 ticks expires, as in C++. Searches use the live
search map between two ticks, where nothing changes it, so snapshots are not needed. A task pool can be added behind `Paths` later. The benchmark of T572 tells if it is needed.

## Loading

`load_world(rules, SavedGame)` makes the game and party, `World.load_area(name)` an area from ARE, WED, search map, height map and light map. `with_demo_game(body)` in
`gemrb.testkit.world` sets the search order of `Interface` with the paths of `demo/tester.cfg`: `gemrb/override/demo` and `shared`, the override folders of `demo/`, its data,
`chitin.key`, then `gemrb/unhardcoded/demo` and `shared`. Folders that do not exist are left out. It provides `Resources`, the `Off` layers and a log,
reads `gem-demo.gam` and calls the body with `mut World`. It opens neither SDL nor OpenAL. It takes the directory as a second function `with_game(path, body)` for T622.
Loading the game once for each test is the first choice. If it takes more than 200 ms, keep the read files, not the world.

Tests that are named after C++ run on the same maps. `drawn_maps_tests.blood` is the port of `SearchMapBuilder.h` and of `TestGameMap.h`.
An expected failure is a test with the name of C++ including `DISABLED_`, which asserts that the last wanted condition is false.

## Comparison with C++

All sections are written in `WorldVectors.h` before its first compile. They take random input from the shared `Inputs`, print one line per case, and use hashes per 100 lines.
Every game runs in a process of its own with `InChild` and `UseGame`. Private members are read with the access templates of `FormatVectors.h`.

| Sections of `world.txt` | Scenarios |
|---|---|
| questions to `EffectQueue`; features, time and tables per game | T565, T566 |
| paths, adjusted positions, lines and run away on random maps and demo areas | T572 |
| demo areas and fixtures after loading, fog, lookups, draw order, animations over a day | T576 to T581 |
| queue, ticks, triggers; doors, containers, regions; texts | T582 to T584, T587 to T589 |
| party, rest, calendar, journal, experience, world map, spawns | T591, T593 to T597 |
| base and modified stats, reactions, combat formulas, rounds, damage, skills, levels, sounds | T598 to T606 |
| inventory, items, stores, spell books, spells: random steps with the state after each | T607 to T611 |
| avatars, palettes, scripted animations | T613 to T615 |
| projectiles, explosions, casting, particles | T616 to T620 |

`world_ticks.txt` has one line per actor and tick for the walks of T586 and the demo areas of T627 and T628.

**Time.** C++ takes milliseconds from a steady clock. `WorldVectors.h` defines `clock_gettime` in the program, which returns a counter that the vectors advance by 33 ms per frame.
`Trace::Clock` cannot be used, as `Trace::NextFrame` is not exported.

**Isolation.** Scripts are removed from all scriptables and the lists of effects are cleared before a comparison, as their results need WS-12 and WS-13. Where a rule asks the
list (T600 to T603), the vectors put effects into it that are not applied.

| Differential trace | Now | Why |
|---|---|---|
| walks, attacks, projectiles, doors, travel, rest and time in the demo areas with direct orders | yes, T586, T627, T628 | needs no script and no opcode. The creatures of the demo game have no effects of their own |
| replay of recorded input with `GEMRB_TRACE_FILE` | no | input becomes actions through `GameControl` (WS-16) and `GameScript` (WS-13). The scripts of `ar0100` and the rabbits also draw random numbers |
| hash of the effects (`fx=`) in the trace | no | hits, items and spells apply opcodes (WS-12) |
| stats of a party that wears magic items | no | the same. The list of the effects to add is compared instead (T607) |
| areas of the games that are sold | no | their files are not in the repository. The tables of all games are used |

## Stages

Stages run in this order. Those in one row may run at the same time, as they do not share files. `world.blood` and `package.blood` belong to stage 1: later stages hand a needed
change of them to the orchestrator, who applies it between two stages. Tests are next to each file.

| Order | Stage | Files in `blood/world/` | After |
|---|---|---|---|
| 1 | 0 vectors | `blood/e2e/WorldVectors.h`, `Vectors.cpp`, `vectors_e2e.py`, `core_tests.py`, the three text files | – |
| 1 | 1 model (11a) | `package.blood`, `world.blood`, `ids`, `scriptable_core`, `actor`, `game_state`, `area`, `events`, `services`, `effects`, `rules` | – |
| 2 | 2 paths (11c) | `search_map`, `lines`, `path_finder`, `paths`, `drawn_maps_tests` | 1 |
| 2 | 3 areas (11b) | `area_loader`, `area_queries`, `fog`, `area_animation`, `draw_list`, `blood/testkit-world/`, `blood/testkit/` | 1; T574, T575 and T578 also 2 |
| 3 | 4 scriptables (11d) | `scripting`, `movement`, `door`, `container`, `region`, `lock`, `overhead` | 2, 3 |
| 3 | 5 game (11g) | `game`, `party`, `rest`, `timer`, `calendar`, `journal`, `world_map`, `spawns` | 2, 3 |
| 4 | 6 stats (11e) | `actor_loader`, `stats`, `stat_changes`, `levels` | 4, 5 |
| 4 | 9 items (11f) | `inventory`, `items`, `stores` | 4, 5 |
| 4 | 10 spells (11f) | `spells`, `spellbook` | 4, 5 |
| 4 | 11 animations (11h) | `avatars`, `character_animation`, `colors`, `scripted_animation`, `actor_drawing` | 4, 5 |
| 5 | 7 combat (11e) | `combat`, `attack`, `damage`, `death` | 6, 9 |
| 5 | 8 state (11e) | `modal`, `skills`, `learning`, `speech`, `stance`, `personal_stats` | 6, 9, 10, 11 |
| 6 | 12 projectiles (11i) | `projectile`, `projectile_server`, `explosion`, `casting`, `item_use`, `particles`, `compound_animation`, `overlays` | 7, 8 |
| 7 | 13 tick | `tick`, `tick_tests`, `vector_sections_tests` | 12 |

Some scenarios need a later stage. The test coder writes them in the stage given here: contents of containers in T588 with 9, creatures of T585, T590, T591 and T597 with 6,
attacks in T628 with 13, the locked door of T563 with 4,
the demo ticks of T564 and the tick of T561 with 13. Until then the tasks of the earlier stage list them as open, not as passed. T621 without the actors of `ar0100` is ready with 3, and with them after 6.

Each stage ends with a commit. A file with a name that is missing makes Blood refuse the tests of the whole workspace, also those of other packages (seen in stage 1). So stages
that run at the same time each work in a copy of the tracked files outside of the repository, and only the orchestrator brings their files back, one stage after the other, each
with green checks in the repository before the next one. Stage 0 has no Blood code and needs no copy.

## Risks

- **Size:** about 47,000 lines of C++ in 13 stages. If the work stops early, each finished stage is of use, and `tasks.md` tells what is missing.
- **Order of random draws:** one missing draw changes everything behind it. So each section of the vectors has its own seed and prints the number of draws.
- **State in `static` variables of C++:** tables and flags are loaded once per process. `InChild` separates the games, as in WS-06.
- **C++ functions that need a window or the GUI scripts:** `LiveGameFixture.h` avoids some of them. A section that crashes for this reason is replaced by its parts, and the
  report of the stage names what is not compared.
- **The interposed clock** is not tried yet. If it does not reach the libraries, the vectors that depend on frames are taken with fixed frame numbers instead.
- **Speed:** taking objects out and putting them back must not copy them. T629 measures memory, and the benchmark of T572 the time of a search.
- **No files of the sold games:** rules that only their data reaches are compared with fixtures and random values.

## How to run

The baseline in `build/blood-check/cpp` is built. The C++ side compiles again only when `WorldVectors.h` changes, collected to once per round. Never run two C++ builds at the
same time, as the machine has 8 cores and 14 GB:

```sh
cmake --build build/blood-check/cpp --target blood_vectors
```

While working, run only the tests of the stage: `blood test blood/world/<file>.blood`. At the end of each stage, after `blood check` has filled the store, these do not depend on
each other and run at the same time:

```sh
blood check
blood lint & blood test --guard &
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors &   # if the vectors changed, and at the end of a round
wait
```

At the end of a round, the C++ tests join them in the same way, as two more jobs:

```sh
xvfb-run -a python3 blood/e2e/core_tests.py build/blood-check/cpp &                                  # Test_gemrb_core in 4 parts, about 7 s
xvfb-run -a ctest --test-dir build/blood-check/cpp -E Test_gemrb_core --output-on-failure -j4 &   # the other 7 programs
```

- Check the exit status of each job (`wait <pid>`), not only that of the last one.
- `vectors_e2e.py` runs twice, the second time under load, and takes 2 to 4 minutes. Beside all Blood tests it slows `gemrb.formats` T190 and T198 beyond their limit of 60 s, so run `blood/formats` before or after it.
- **One cache folder per engine.** The engine deletes the contents of `CachePath` when it starts and ends. Engines that run at the same time and share it crash, which was seen in
  1 of 5 runs. The core tests and `blood_vectors` both read `../../tester.cfg`, so today they share one. `Test_trace` has its own already.
- `core_tests.py <build>` makes a temporary folder for each part. In it, `tester.cfg` is that of the build plus `CachePath` and `SavePath` inside of the part. The part runs in
  `x/core`, with the link `x/core/tests` to `gemrb/core/tests` of the build, and with `GTEST_TOTAL_SHARDS=4` and its `GTEST_SHARD_INDEX`. All parts share the display of one `xvfb-run`.
- It fails if a part does not exit with 0, or if the parts together did not run 248 tests. On this machine 240 pass and 8 are skipped, as the saved games are not there.
  A round that adds or removes C++ tests changes the number.
- The script is work of the test coder in stage 0, and is run once with a part that is made to fail and once with a wrong total, to show that it notices both.
- `blood/check.sh full` runs once, before the branch is reported.
- A script that measures or checks something takes about a minute, unless a reliable result needs longer. So T629 is a test of its own and not part of each run while working.

## Settled by the tests

### Stage 1

The tests in `blood/world/{world,events,services,effects,rules}_tests.blood` compile only with these names. Everything is `pub` in `gemrb.world`.

**Ids** (`Copy`, `Eq`, `Show`): `ActorId { id: u32 }`, `AreaId { id: u32 }`, `DoorId`, `ContainerId` and `RegionId { area: AreaId, id: u32 }`, and `ScriptableRef` as above.

**`World`**, with the fields `game: Game` and those of the data model. `Self` is left out here:

| Function | Result |
|---|---|
| `World.new(move rules: Rules, seed: u64) -> World` | has a game with the id 10001 |
| `add_area(mut, name: ResRef) -> AreaId`, `add_actor(mut) -> ActorId` | an empty object. The actor is in no area |
| `add_door`, `add_container`, `add_region` `(mut, area: AreaId, name: VarName) -> DoorId, ContainerId, RegionId fails { NotFound }` | a failure takes no id |
| `move_actor(mut, actor: ActorId, area: Option<AreaId>) fails { NotFound }` | leaves the old area, and is the last one in the new area |
| `remove_actor(mut, id: ActorId) -> bool` | also leaves its area, `game.party` and `game.npcs`. False if it is gone already |
| `remove_area(mut, id: AreaId) -> bool` | actors with a `party_slot` or `IF_FROMGAME` stay, with `core.area` as `.None`. All others go |
| `actor`, `area`, `door`, `container`, `region` `(id) -> Option<view T>` | |
| `core(who: ScriptableRef) -> Option<view ScriptCore>`, `find(id: u32) -> Option<ScriptableRef>` | 0 is nobody |
| `modify_actor(mut, id: ActorId, f: \|mut Actor\| -> ()) -> bool` | false, without a call of `f`, if the actor is gone |
| `report(mut, move event: WorldEvent)`, `take_events(mut) -> Vec<WorldEvent>` | |

**Objects**

- `ScriptCore`: `id: u32`, `name: VarName`, `area: Option<AreaId>`, `flags: u32`, `position: Point`, `triggers: Vec<TriggerEntry>`, `last: LastObjects`.
- `TriggerEntry { id: u16, parameter1: u32, parameter2: u32, flags: u32 }` (`Eq`, `Show`). `LastObjects`: `attacker`, `followed`, `target`, `spell_on_me`, all `u32`.
- A new object has the trigger 0x36 (`trigger_oncreation`), and 0xffffffff as `spell_on_me`. Its flags are `IF_ACTIVE | IF_VISIBLE | IF_NOINT`, those of an actor
  `IF_VISIBLE | IF_USEDSAVE`, and `IF_ACTIVE` with the feature `START_ACTIVE`. The constants `IF_*` are `u32` with the names of C++.
- `Actor`: `core`, `base` and `modified: Vec<u32>`, `party_slot: u8` (`InParty`), `effects: EffectList`. `Door`, `Container`, `Region`: `core`.
- `Area`: `core`, `name: ResRef`, `actors: Vec<ActorId>`, `doors`, `containers`, `regions`, each with `len()`. `Game`: `core`, `party` and `npcs: Vec<ActorId>`.

- The name of an area is also its `core.name`, as `AREImporter` sets it.
- `add_actor` draws no random numbers and leaves `IF_USEDSAVE` set, as after the constructor of `Scriptable`. The constructor of `Actor` then draws the time of the next comment
  (0 to 350) and five saving throws, which clears the flag, and fills the hated races 2 to 8 with 0xff. Stage 6 does this in `actor_loader`, directly after `add_actor` and before
  anything else draws. No other code of the engine calls `add_actor`.

**Events** (`Eq`), in `WorldEvent`:

- `Message(Message { text: MessageText, color: u32 = .., speaker: Option<ScriptableRef> = .None, tokens: Vec<Token> = [] })`. `MessageText` is `Reference(u32)` or `Text(str)`,
  and `Token` is `{ name: str, value: str }`.
- `Sound(Sound { name: ResRef, preset: SoundPreset, channel: str, place: Option<Point> = .None })`. `SoundPreset` has `Spatial` and the other presets of C++. The channel is its name in
  `sndchann.2da`, which `gemrb.audio.Channel.named` takes, so the world does not depend on the package for audio.
- `Refresh(u32)` with the bits `EF_*`. The tests do not use the other events of the table above yet.

**Services**, each with a layer `Off`:

- `Effects`: `apply_all(mut world: World, actor: ActorId)`, `clean_up` with the same parameters, and
  `apply(mut world: World, effects: EffectList, target: ActorId, caster: Option<ScriptableRef>, at: Point)`.
- `ScriptResult` (`Copy`, `Eq`, `Show`) is what `GameScript::Update` returns together with its `continuing` and `done`: `Unmatched` (no block, 0 0 0), `Continues` (1 1 0), `Ended` (1 0 1), and
  `Stopped` (0 0 1, the same block still matches or the action cannot be interrupted). `continuing` is true if the script before it gave `Continues`; `Off` hands it on.
- `Scripts`: `run(mut world: World, who: ScriptableRef, slot: u64, continuing: bool) -> ScriptResult`, `execute(mut world: World, who: ScriptableRef, action: Action)`, `compile(text: str) -> Option<Action>`,
  `check(mut world: World, who: ScriptableRef, trigger: Trigger) -> bool`.
- `GuiRules`: `can_level_up(world: World, actor: ActorId) -> bool`, `apply_feats(mut world: World, actor: ActorId)`.
- `Action` and `Trigger` have `id: u16` and defaults for all fields.

**`EffectList { effects: Vec<LiveEffect> }`**, `EffectList {}` is empty. `LiveEffect {}` has `effect: gemrb.formats.Effect` and, with defaults, what C++ has only in memory
(caster, random value, level of the spell, second delay). Parameters are the `u32` of the file. A position in `effects` is `Option<u64>`.

| Function | C++ |
|---|---|
| `add(mut, move LiveEffect)`, `add_first(mut, move LiveEffect)` | `AddEffect` |
| `find_opcode(opcode)`, `find_parameter2(opcode, parameter2)`, `find_parameters(opcode, parameter1, parameter2)`, `find_resource(opcode, ResRef)`, `find_power(opcode, power)`, `find_source(ResRef)`, `find_opcode_from(opcode, ResRef)`, all `-> Option<u64>` | `HasEffect..`: `HasOpcode`, `WithParam`, `WithParamPair` (0 is any first parameter), `WithResource`, `WithPower` (or a higher one), `HasSource`, `WithSource` |
| `bonus_for_parameter2(opcode, parameter2) -> i32`, `max_parameter1(opcode, positive: bool) -> i32` | `BonusForParam2`, `MaxParam1` |
| `sum_damage_reduction(opcode, enchantment: u32) -> Option<DamageReduction { remaining: i32, total: i32 }>` | `SumDamageReduction`, whose -1 is `.None` |
| `is_immune_to_weapon(opcode, enchantment: i32, kind: u32) -> bool`, `has_dispellable() -> bool` | `WeaponImmunity`, `HasAnyDispellableEffect` |
| `lower_parameter1(mut, opcode, amount: u32) -> bool` | `DecreaseParam1OfEffect` |
| `lower_parameter3(mut, opcode, amount: u32, parameter2) -> u32` | `DecreaseParam3OfEffect`, gives what is left of the amount |
| `remove_opcode(opcode)`, `remove_resource(opcode, ResRef)`, `remove_parameter1(opcode, u32)`, `remove_parameter2(opcode, u32)`, `remove_source(ResRef)`, `remove_source_with_timing(ResRef, timing: u8)`, `remove_projectile(u32)` | `RemoveAllEffects..` |
| `remove_equipping(mut, slot: Option<i32>) -> bool` | `RemoveEquippingEffects`, `.None` is every slot |

Removing sets the timing to 11 and leaves the effect in the list, as in C++.

**`Rules`**

- `Rules.new() -> Rules` has no tables, `Rules.load(mut tables: gemrb.formats.Tables) -> Rules needs { std.Log, gemrb.res.Resources }` reads those of the game.
- `has(flag: u32) -> bool` takes a `GFFlags.*`, and is false for an unknown one. `opcode(name: str) -> Option<u32>` is from `effects.ids`.
- `time: TimeRules` (`Eq`, `Show`): `round_seconds`, `turn_seconds`, `round_size`, `rounds_per_turn`, `attack_round_size`, `hour_seconds`, `hour_size`, `day_seconds`, `day_size`,
  `fade_reset`, `fade_default`, `start`, all `u32`.
- `slots: Vec<SlotRules>` (`Eq`): `slot`, `kind`, `id`, `tooltip`, `effects`, `flags` as `u32`, `background: ResRef`. 100 as `effects` marks an alias.
- `classes: Vec<ClassRules>`, one for each row of `clskills.2da`: `name: str`, `abilities: ResRef`, and as `i32` `turn_level_offset`, `book_type`, `casting_stat`, `spell_type`,
  `no_proficiency_penalty`. `class_masks: Vec<u32>` has 13 entries with a bit for each class.
- `kits: Vec<KitRules>`: `class`, `row`, `id` as `u32`, `abilities: ResRef`, `name: str`. `races: Vec<RaceRules>` (`Eq`): `id: i32`, `name: str`, `favored_class: i32`.
- `skill_stats` (`skillsta.2da`) and `skill_dexterity` (`skilldex.2da`), both `Vec<Vec<i32>>`. A row of the second one begins with the number that is its name.
- Without a table, its list is empty, all times are 0 and `fade_default` is 20. C++ stops there for most tables, so these are the values that its fields have before loading.

**Lines of `world.txt`**

Everything comes from `Inputs` and `Vectors` with 20 lines at first. A `ResRef` that is empty is `-`. Numbers are decimal, and those of effects unsigned unless noted.

- **List of effects.** `pick` in this order: the length 0 to 8, then for each effect opcode 1 to 3, power 0 to 3, parameter 1 -2 to 3, parameters 2, 3 and 4 0 to 2, timing 0 to 13,
  resistance 0 to 3, resource 0 to 2, source 0 to 2, projectile 0 to 2, slot -1 to 2. The timing is an entry of 0 to 12 and 0x1000, a name one of nothing, `SPWI101` and `SPWI102`.
- **`[effect questions]`:** `Inputs` 565, 2000 times a list, then opcode 1 to 3, parameter 1 -2 to 3, parameter 2 0 to 2, name 0 to 2, power 0 to 3, enchantment 0 to 3, kind of weapon 0 to 3.
  The line has the number from 0, the positions from `find_opcode`, `find_parameter2`, `find_parameters`, `find_resource`, `find_power`, `find_source` and `find_opcode_from` (-1 is none),
  `bonus_for_parameter2`, the positive and the negative `max_parameter1`, the remaining and the total reduction (`-1 0` without one), the immunity and `has_dispellable` as 0 or 1.
- **`[effect changes]`:** `Inputs` 5650, 500 times a list, then opcode, parameter 1, parameter 2 and name as before, slot -1 to 2, projectile 0 to 2, timing 0 to 15, amount 0 to 3.
  11 lines for each list, each from a fresh copy: number, change, answer, and `timing:parameter1:parameter3` of each effect. The changes 0 to 10 are `remove_opcode`, `remove_resource`,
  `remove_parameter1`, `remove_parameter2`, `remove_source`, `remove_source_with_timing`, `remove_equipping` with the slot and with every slot, `remove_projectile`, `lower_parameter1` and
  `lower_parameter3`. The answer is 0 or 1 for a `bool`, the number for the last one, and `-` for no result.
- **Rules**, one section per game and part, for the games bg1, bg2, bg2ee, bgee, how, iwd, iwd2, pst, iwdee and pstee with the folders of `UseGame`. A part without lines has no section:
  - `[<game> features]`: number of the flag, 0 or 1. `[<game> time]`: one line with the fields in the order above.
  - `[<game> slots]`: row, `slot`, `kind`, `id`, `tooltip`, `effects`, `flags`, `background`.
  - `[<game> classes]`: `name`, `abilities`, `turn_level_offset`, `book_type`, `casting_stat`, `spell_type`, `no_proficiency_penalty`. `[<game> class masks]`: number, mask.
  - `[<game> kits]`: `class`, `row`, `id`, `abilities`, `name`. `[<game> races]`: `id`, `favored_class`, `name`. `[<game> skills]`: the rows of `skill_stats`.

**Dependencies** of `blood/world/package.blood` for these tests: `gemrb.formats`, `gemrb.geom`, `gemrb.ie`, `gemrb.res`, `gemrb.strings`, for tests `gemrb.testkit`, and `test_caps: [.Process, .Stdio]`.

### Stage 2

The tests in `blood/world/{drawn_maps,search_map,lines,path_finder,paths}_tests.blood` compile only with these names. Everything is `pub` in `gemrb.world`. `Point`, `Tile`, `Size`
and `Orientation` are those of `gemrb.geom`, `Rng` is that of `gemrb.rng`. A `Point` is in pixels, a `Tile` in tiles of 16 by 12 pixels. Flags are `u8`.

**`search_map.blood`**

- `PathMapFlags.*: u8` as in C++: `IMPASSABLE` 0, `PASSABLE` 1, `TRAVEL` 2, `NO_SEE` 4, `SIDEWALL` 8, `DOOR_OPAQUE` 16, `DOOR_IMPASSABLE` 32, `PC` 64, `NPC` 128, and the masks
  `ACTOR` (`PC | NPC`), `DOOR` (both of doors) and `AREAMASK` (the lower 4 bits). `UNMARKED` is `IMPASSABLE`.
- `BUMPABLE_ACTOR: u8` 1 and `SOLID_ACTOR: u8` 15: what an actor adds to each cell of `Traversability`.

| Function | C++ |
|---|---|
| `Terrain.new(size: Size) -> Terrain` | `MakeEmpty`: all four lists are filled with 0, so all tiles are impassable |
| `flags(tile) -> u8`, `set_flags(mut, tile, flags: u8)` | `QuerySearchMap`, `SetTileProp`: the bits as they are stored. Outside of the map 0, and nothing is set |
| `material_at(tile) -> u8`, `height_at(tile) -> u8`, `light_at(tile) -> u8` | `QueryTileProp`. Outside of the map 0, 128 and 0 |
| `elevation_at(tile) -> i32` | `QueryElevation`: -7 to 7 |
| `paint(mut, center: Tile, circle_size: i32, mark: u8)` | `PaintSearchMap` with a size: the radius is the size - 1, only on `PASSABLE` or `TRAVEL`, and replaces the bits of actors. The mark is `PC`, `NPC` or 0 |
| `blocked(tile) -> u8`, `blocked_around(tile, circle_size: i32) -> u8` | `GetBlockedTile`, `GetBlockedInRadiusTile` with `stopOnImpassable` |
| `clear_mark(mut, leaving: MarkedActor, others: [MarkedActor])` | `ClearSearchMapFor`: clears one actor and paints its neighbours again. `others` may have the leaving actor in it. The caller leaves out those that do not block |

- `MarkedActor { actor: ActorId, position: Point, tile: Tile, circle_size: i32, is_pc: bool }` (`Copy`).
- `Traversability { size: Size, cells: Vec<u8> }`: `new(size: Size)`, `add(mut, position: Point, circle_size: i32, bumpable: bool)` (`ComputeActorFootprint`, with the far edge from
  size 2 on), `at(tile) -> u8`. Sums wrap as in C++. It is filled anew for a search and is no cache.

**`lines.blood`**

| Function | C++ |
|---|---|
| `TileWalk.between(from: Point, to: Point)`, `TileWalk.between_tiles(from: Tile, to: Tile)`, `next(mut) -> Option<Tile>` | `GridRayCast`, without the first tile |
| `Terrain.can_see(from: Point, to: Point) -> bool`, `can_see_tile(from: Tile, to: Tile) -> bool` | `IsVisibleLOS` |
| `Terrain.can_walk(from: Point, to: Point, actors_block: bool, circle_size: i32) -> bool` | `IsWalkableTo` |
| `Terrain.blocked_on_line(from: Point, to: Point, stop: bool, circle_size: i32) -> u8`, `blocked_on_tile_line(from: Tile, to: Tile, stop: bool, circle_size: i32) -> u8` | `GetBlockedInLine`, `GetBlockedInLineTile`. Size 0 looks at single tiles |
| `is_line_walkable(flags: u8, actors_block: bool) -> bool` | `IsLineWalkable` |

**`path_finder.blood`**

- `PF_SIGHT` 1, `PF_BACKAWAY` 2 and `PF_ACTORS_ARE_BLOCKING` 4, all `u32`. `AtWall { Stop, Pass, Rebound }` is `GL_NORMAL`, `GL_PASS` and `GL_REBOUND`.
- `PathFinder.new()` has only the buffers of the search, which one search leaves to the next. It knows neither the world nor an area.
- `find_path(mut finder, terrain: Terrain, actors: Traversability, from: Point, to: Point, mut rng: Rng, options: PathOptions) -> Vec<PathNode>`, empty without a path, with
  `PathOptions { circle_size: i32 = 1, bumpable: bool = true, min_distance: u32 = 0, flags: u32 = PF_SIGHT }`. `bumpable` is that of the mover, whose own cells do not block it.
- It draws random numbers only if the goal is blocked and no place in the direction of the start is free. The limit of 15 seconds of C++ is not ported.

| Function on `Terrain` | C++ |
|---|---|
| `adjust_position(goal: Tile, mut rng: Rng, radius: Size = 0 by 0, circle_size: Option<i32> = .None) -> Tile` | `AdjustPosition`, `.None` is its size -1. The last two are labels of a trailing `AdjustOptions` |
| `adjust_position_x(goal: Tile, radius: Size, circle_size: Option<i32>) -> Option<Tile>`, `adjust_position_y` | `AdjustPositionX`, `AdjustPositionY`, whose false is `.None` |
| `adjust_position_directed(goal: Point, direction: Orientation, radius: i32, min_distance: u32, mut rng: Rng) -> Point` | `AdjustPositionDirected` |
| `run_away_point(from: Point, threat: Point, length: i32, speed: i32, circle_size: i32, step_time: i32, mut rng: Rng) -> Option<Point>` | `CalculateRunAwayPoint` |
| `random_walk_point(from: Point, circle_size: i32, radius: i32, speed: i32, step_time: i32, mut rng: Rng) -> Option<PathNode>` | `CalculateRandomWalkPoint` |
| `line_path(from: Point, to: Point, speed: i32, orientation: Orientation, at_wall: AtWall) -> Vec<PathNode>` | `CalculateLinePath` |
| `line_end(from: Point, steps: i32, orientation: Orientation) -> PathNode` | `CalculateLineEnd` |

`step_time` is `gamedata->GetStepTime()`, 566 without the key `StepTime`.

**`paths.blood`**

| Function on `World` | Behaviour |
|---|---|
| `request_path(mut, request: PathRequest) -> u16` | gives the number of the request, which it sets itself, or 0 if the actor or the area is gone. The caller sets `tick`. Replaces a request or a result of the same actor. Sets `motion.request` and `motion.state = .FindPathScheduled`. `Immediate` also searches |
| `cancel_path(mut, actor: ActorId)` | drops the request or the result |
| `search_paths(mut, tick: u32)` | the end of a tick: drops requests of gone actors and areas, answers those of 60 ticks and more with no nodes, and searches for all others, highest priority first, then the oldest |
| `take_path(mut, actor: ActorId) -> Option<FoundPath>` | the result, once, and sets `motion.request` to 0. What it does to the actor is stage 4 |

- `FoundPath { request: PathRequest, nodes: Vec<PathNode> }`. Results wait in `world.paths.found` in the order of their search.
- Where a request goes without a result, `motion.request` becomes 0, and the state `.Moving` if the actor still has a path, else `.NoMovement`, as in `Movable::DoStep`.
- The search takes the mark of the actor off the search map and paints it again, if the actor marks the map at all. With `may_ignore_actors`, a search without a result runs again without
  `PF_ACTORS_ARE_BLOCKING`. Actors that are dead, removed or not scheduled do not count, and those that `GA_ONLY_BUMPABLE` refuses are solid.
  Who kills or removes an actor also takes its mark off the search map, the search does not.

**Changes of the files of stage 1**, for the orchestrator: `Paths` in `world.blood` gets `pub found: Vec<FoundPath> = []` and `pub finder: PathFinder = PathFinder.new()`.
`package.blood` gets the dependency `gemrb.collections`, and for tests `gemrb.image` and `gemrb.streams`, both with `caps: [.Env, .Fs]`.

**For later stages**, in `drawn_maps_tests.blood`: `draw_map(rows: [str], painted: bool = true) -> DrawnMap fails { BadDrawing }`, `drawn_actors(map, bumpable: bool = true) -> Traversability`,
`tile_at(x, y)`, `nav(x, y)` for the middle of a tile, `Search.path(..)`, and `difference`, `path_difference`, `crossed_wall` and `path_flaw`, which give `.None` if all is well.
`TestGameMap.h` needs live actors, so stage 4 ports it to the same file.

### Stage 3

The tests in `blood/world/{area_loader,area_queries,fog,area_animation,draw_list}_tests.blood` and `blood/testkit-world/` compile only with these names and those of stage 2.
Everything is `pub` in `gemrb.world` unless noted. `needs {files}` stands for `needs { std.Log, gemrb.res.Resources }`. `Point`, `Region`, `Size`, `Tile` are those of `gemrb.geom`.

**`area_loader.blood`**

| Function | Behaviour |
|---|---|
| `World.load_area(mut, name: ResRef) -> AreaId needs {files} fails { AreaError }` | reads the ARE file, or gives the area that is loaded already. Night only for areas with flag 0x40, as in C++, which looks at the flags and not at the type |
| `World.build_area(mut, name: ResRef, move data: gemrb.formats.Area, day: bool) -> AreaId needs {files} fails { AreaError }` | the same from data |
| `World.place_door(mut, door: DoorId, open: bool)` | `SetDoorOpen` without sound and triggers |

- `AreaError { file: str }` names what is missing: `ar0100.are`, `ar0100.wed`, or `ar0100sr`, `ar0100lm`, `ar0100ln`, `ar0100ht` without an extension, in any case. No area is added and no id is used.
- `door.open` is `IsOpen`. In PST it is the opposite of bit 0 of `door.flags`, which chooses outline, walls and blocked cells.
- `area.master` comes from `game.master_areas` (`mastarea.2da`), which the caller has filled.
- `closed_index` of a door without an entry in the WED file is 0. C++ leaves it uninitialised.
- `*` in `defsound.2da` is no sound. The sound of a region is kept only if the WAV file exists. Its place is the use point only with flag 0x400 (`USEPOINT_400`), else 0x200 (`USEPOINT_200`).
- IWD2 difficulty: 2 if the average level of the party reaches the low byte, else 1. The second byte never counts, as in C++. C++ divides by zero without a party, here the level is 0.

**`fog.blood` and `area_queries.blood`**

- `World.explore(mut, area: AreaId, tile: Tile, range: i32, by_sight: bool) -> bool` (`ExploreMapChunk`), `World.explore_tile(mut, area, p: Point, only_explored: bool) -> bool`, `World.update_fog(mut, area)`.
- `Area.size() -> Size` in pixels, `fill_explored(mut, explored: bool)`, `is_explored(p)`, `is_visible(p) -> bool`, `search_at(p) -> u8` (`GetBlocked`), `height_at(p) -> i32`,
  `light_at(p) -> gemrb.image.Color`, `cursor_at(p) -> i32`, `edge_at(p) -> Option<Edge>` with `Edge { North, West, South, East }`, `is_behind_wall(p, box: Region) -> bool`,
  `note_at(p, radius: u32) -> Option<view AreaNote>`, `add_note(mut, move note: gemrb.formats.AreaNote)`.
- With `asking: Option<ActorId> = .None` last: `World.actor_at(area, p, flags: u32, asking) -> Option<ActorId>`, `actor_near(area, p, flags, radius: u32, asking) -> Option<ActorId>`,
  `actors_near(area, p, flags, radius, asking) -> Vec<ActorId>`, `object_at(area, p, flags, asking) -> Option<ScriptableRef>`.
- `World.actors_in(area, box: Region, flags) -> Vec<ActorId>`, `unkept_actors(area) -> Vec<ActorId>`, and with `Option<ActorId>`: `last_actor_named(area, name: VarName, flags)`,
  `actor_named(area, name: VarName)`, `actor_of_resource(area, name: ResRef)`. `is_enemy_near(area, p)`, `is_enemy_seen(area) -> bool`.
- `World.objects_near(area, p, radius: u32) -> Vec<ScriptableRef>` (`GetScriptablesInRect`), `object_with_dialog(area, dialog: ResRef) -> Option<ScriptableRef>`.
- `World.door_at(area, p)`, `door_named(area, name: VarName)`, `door_opened_from(area, p) -> Option<DoorId>`.
- `World.container_at(area, p, kind: Option<u16> = .None)`, `container_placed_at(area, p, kind: Option<u16> = .None) -> Option<ContainerId>`, `region_at(area, p, skip_silent: bool) -> Option<RegionId>`.
- `World.light_level(area, p) -> u32`, `World.terrain_sound(mut, area, group: ResRef, p) -> ResRef needs {files}`.
- A gone area gives `.None` or an empty list. An hour of a schedule is that of the time minus half an hour as `u32`, so the first half hour of a game wraps around as in C++.
- Constants: `GA_DEFAULT`, `GA_TALK`, `GA_ATTACK`, `GA_SPELL`, `GA_DEFEND`, `GA_PICK`, `GA_ACTION`, `GA_NO_DEAD`, `GA_NO_ALLY`, `GA_NO_NEUTRAL`, `GA_NO_SELF`, `GA_NO_LOS`, all `u32`,
  `IE_CONTAINER_PILE: u16`, `TRAP_SILENT: u32`.

**`area_animation.blood` and `draw_list.blood`**

- `LiveAnimation.height() -> i32`, `drawing_region() -> Region`.
- `World.add_animation(mut, area, move animation: LiveAnimation) needs {files}` makes the parts and keeps the order of heights.
- `World.shown_animations(area) -> Vec<u64>` gives positions in `area.animations`. `World.advance_animations(mut, area, now: u64, frozen: bool) needs { std.Log }` takes the time in ms.
- `World.draw_list(area, viewport: Region) -> Vec<DrawItem>`. `DrawItem` has `object`, `covering: Vec<u64>` (walls in front) and `covered: Vec<u64>` (walls behind), positions in `area.walls`.
  `object` is an `Eq` and `Show` enum: `Actor(ActorId)`, `Pile(ContainerId)`, `Animation(u64)`, `Projectile(u64)`, `Particles(u64)`, `Scripted(u64)`. The list only reads the world.

**`gemrb.testkit.world`**, in `blood/testkit-world/demo_game.blood`

- `with_demo_game(body: |mut World, gemrb.res.Manager| -> () fails E)` and `with_game(path: str, body)`, both `needs { std.sys.Env, std.sys.Fs } fails { MissingFile, std.sys.IoError, E }`.
- `MissingFile { file: str }` is `chitin.key`, then `gem-demo.gam`. A type of a closure cannot name `needs`, so the body gets the files and provides `gemrb.res.Live(files)` itself.
- The world has the ids of C++ (the game is 10001, `ar0100` is 10002) and the time 36000: the file has 2400 seconds.

**Changes of the files of stage 1 and of other packages**, for the orchestrator:

- `area.blood`: `Area.wall_groups: Vec<Vec<u64>>`, `LiveAnimation.parts: Vec<gemrb.image.Animation>`, `Trap.launch: Point`, the palette of the light map in `Terrain` or `Area`.
  `Door.open_walls` and `closed_walls` have to be positions in `area.walls`, since a door switches the walls of the area.
- `blood/geom/polygon.blood`: `Wall.baseline() -> (Point, Point)`, the right end first.
- `blood/testkit/testkit.blood`: `with_demo_game` and `DemoGameUnavailable` go (T8).
- `blood/world/package.blood`: the dependencies `gemrb.collections`, `gemrb.image` and `gemrb.streams`, the last two with `caps: [.Env, .Fs]`, the test dependency `gemrb.testkit.world` with the same `caps`,
  and `test_caps: [.Process, .Stdio]`.

### Stage 4, movement

**`movement.blood`**, methods of `World` unless said otherwise. All do nothing for an actor that is gone.

- `Actor.is_in_move() -> bool` (moving or waiting for a path), `Actor.is_walking() -> bool` (the stance is walk or run).
- `walk_to(mut, id: ActorId, goal: Point, flags: u32 = 0, min_distance: u32 = 0)`, `add_waypoint(mut, id, goal: Point)`,
  `run_away_from(mut, id, threat: Point, length: i32, back_away: bool = false)`, `random_walk(mut, id, can_stop: bool, run: bool) needs { Scripts }`,
  `move_line(mut, id, steps: i32, orientation: Orientation)`, `clear_path(mut, id, reset_destination: bool = true)`.
- `set_position(mut, id, p: Point, jump: bool = true)`, `move_to(mut, id, p)`, `clear_mark_of(mut, id)`, `mark_actor(mut, id)`, `set_stance(mut, id, stance: u8)`.
- `accept_path(mut, id, found: FoundPath)` gives the actor the answer to its request (`OnPathCalculated`).
- `advance_actor(mut, id, tick: u32)` is the movement of one frame: the backoff and the new path after it, or else a step.

The tests also use `World.update_scriptable(mut, who: ScriptableRef) needs { Scripts }` and `release_action(mut, who)` of the scripting part of this stage.

**Changes of files of earlier stages**

- `paths.blood`: `World.traversability(area: AreaId) -> Traversability` becomes public, with unchanged behaviour. `Actor.blocks_search_map` and `Actor.marked` lose `priv`.
- `area_queries.blood`: `Actor.is_over` becomes public, `World.is_target` and `Actor.distance_from` lose `priv`, all with unchanged behaviour.
  New: `World.is_valid_target(id, flags: u32, asking: Option<ActorId> = .None) -> bool` (`ValidTarget`).
- `rules.blood`: `Rules.step_time: i32 = 566` (`GetStepTime` of the demo).
- `services.blood`: `Scripts.Off.execute` releases the current action.

**The frame of a queued answer.** T573 stays: a request is searched at the end of its own tick, and the actor takes the path in the next one. This is C++ with worker threads, the
default: they search between two ticks, and `DrainCompletedPathsEarly` (`Game.cpp:1611`) hands the path over at the head of the next one. Only C++ without threads searches a tick
later, so the generator runs the search of a worker after each tick. The search clears the mark of the actor at the place where it stood when it asked, so `PathRequest` keeps that
place, and the rest of its newer mark stays an obstacle. It works on a copy, so the mark in the area does not change. An immediate search clears and paints it there. The tests leave the new
field of `PathRequest` out: it has a default, and `request_path` fills it.

**What the implementation has to know**

- A step marks the actor as PC if it is in the party or at most `EA_FAMILIAR`. Every other mark asks for at most `EA_CHARMED`.
- The speed is set in each tick: 1500 divided by the movement rate. Nobody moves in an area without a member of the party. Actors move from top to bottom.
- `walk_to` draws 5 numbers for the next bored comment (10 without `Bored Timeout`), even if the walk is refused afterwards. `run_away_point` of stage 2 agrees with C++.
- An immediate search answers inside of `walk_to`, so the actor steps in the same tick.
- Two paths are equal if points, orientations and the current step are equal. The marks of waypoints do not count.
- A crowd is pushed only if there is no way around it. This is why `BumpTest.DISABLED_ABumpableCrowdIsPushedAsideAndComesBack` is an expected failure.

**The walks of T586** follow `Walks` of `blood/e2e/WorldVectors.h` and read `walks immediate` and `walks queued` of `world_ticks.txt`: the first 200 lines and a hash for each 100 lines.
Until later stages do it, the test draws what else draws in C++: 6 numbers for loading a rabbit and 9 for a protagon, one for each footstep of a walking protagon,
and one for each run of the script `dplayer3` of a protagon outside of the party. It also writes the `spell detect` of the first tick.

### Stage 4, objects

The tests in `blood/world/scripting_tests.blood` compile only with these names, those of stages 1 to 3 and `World.advance_actor`, `walk_to`, `clear_path` and `Actor.is_in_move` of the movement.

**`scripting.blood`**, all on `World` and `pub`

| Function | C++ |
|---|---|
| `modify_core(mut, who, f: \|mut ScriptCore\| -> ()) -> bool` | none. False, without a call, if the object is gone |
| `update_scriptable(mut, who) needs { Scripts }` | `Update` with `TickScripting` and `ExecuteScript` |
| `add_action(mut, who, move action: Action) needs { Scripts }` | `AddAction`. An instant action runs inside of the call |
| `add_action_in_front(mut, who, move action: Action)` | `AddActionInFront` |
| `process_actions(mut, who) needs { Scripts }` | `ProcessActions` |
| `release_action(mut, who)` | `ReleaseCurrentAction` |
| `clear_actions(mut, who, kept: KeptActions = .None)` | `ClearActions`, except D831 |
| `stop(mut, who, kept: KeptActions = .None)` | `Stop`, which also ends the walk of an actor |
| `add_trigger(mut, who, entry: TriggerEntry)` | `AddTrigger` with `SetLastTrigger` |
| `clear_triggers(mut, who)` | `ClearTriggers` |
| `matches_trigger(who, id: u16, parameter: u32 = 0) -> bool` | `MatchTrigger`, 0 is any parameter |
| `matching_trigger(who, id: u16, without_flags: u32 = 0) -> Option<TriggerEntry>` | `GetMatchingTrigger` |
| `send_trigger_to_all(mut, who, entry: TriggerEntry, more_flags: u32 = 0)` | `SendTriggerToAll` |
| `start_timer(mut, who, id: u32, seconds: u32)` | `StartTimer` |
| `timer_active(who, id: u32) -> bool` | `TimerActive` |
| `timer_expired(mut, who, id: u32) -> bool` | `TimerExpired`, which removes the timer |

- `KeptActions { None, Overrides, DialogOverrides, Uninterruptible, Projectile }` are the flags 0 to 4 of `ClearActions`, `Copy`, `Eq` and `Show`.
- D831: `Overrides` and `DialogOverrides` keep the marked actions of the queue wherever they stand, and remove all others. `Uninterruptible` always empties the queue, also in C++.
- `Scripts.execute` releases the action if it is done. `process_actions` goes on until an action stays, waits, starts a fade or a walk.
- `figure.bounds` is the region in the area where the actor was drawn, as in the draw list. While it is empty, nobody sees the actor, and a neutral one without START_ACTIVE runs no scripts.
- Constants, all `u32`: `ACF_OVERRIDE` 1, `AF_SCRIPTLEVEL` 64, `AF_DLG_INSTANT` 4096, `AF_SCR_INSTANT` 8192, `AF_IWD2_OVERRIDE` 16384, `TF_SAVED` 2 (4 is `TF_ADDED`), `DF_IN_DIALOG` 1, `DF_POSTPONE_SCRIPTS` 256,
  `SCREEN_CUTSCENE` 4, `CS_PARTY_AI` 1, `EF_PORTRAIT` 4.
- Not tested here: `OverrideActions`, `IdleActions` and `nextBored` (done in stage 8, T695), `SetCircleSize` after an actor can be selected again (stage 6), Edwin, who runs scripts while he cannot be selected.

**Changes of the files of earlier stages, for the orchestrator**

- `rules.blood`: `Rules.action_flags: Vec<u32>` and `Rules.trigger_flags: Vec<u32>`, by number, `pub`. Too short a list means no flags.
- `world.blood`: `Control.talking: Vec<u32>`, the numbers of those who talk in the dialog.
- `services.blood`: `Scripts.Off.execute` releases the action, else `process_actions` would never get past it.
- `area_loader.blood`: C++ gives a loaded door the trigger of `SetDoorOpen` with the object 0: 0x9e for a closed door without a trap.

**`lock.blood`, `door.blood`, `container.blood`, `region.blood` and `overhead.blood`**, methods of `World` unless said otherwise. All do nothing for an object or an actor that is gone.

| Function | C++ |
|---|---|
| `trap_of(who: ScriptableRef) -> Option<view Trapped>` | the fields of `Highlightable` |
| `trigger_trap(mut, who, by: u32) -> bool` | `TriggerTrap`, for regions the one of `InfoPoint` |
| `sees_trap(who, all: bool = false) -> bool` | `VisibleTrap` |
| `set_trap_detected(mut, who, detected: u16)` | `SetTrapDetected` |
| `detect_trap(mut, who, skill: i32, id: ActorId)`, `disarm_trap(mut, who, id: ActorId)` | `DetectTrap`, `TryDisarm` |
| `Door.is_visible() -> bool`, `Door.tile_index() -> i32`, `Door.nearest_point(p: Point) -> Point` | `Visible`, `ToggleTiles`, `GetClosestApproach` |
| `door_cursor(id, mode: TargetMode, last: i32) -> i32` | `Door::GetCursor` |
| `set_door_open(mut, id, open: bool, sound: bool, opener: u32 = 0, triggers: bool = true)` | `SetDoorOpen` |
| `set_door_locked(mut, id, locked: bool, sound: bool)` | `SetDoorLocked` |
| `use_door(mut, id, actor) -> bool` | `ToggleDoor` for an actor who is near enough. False if the door is locked |
| `unlock_door(mut, id, actor) -> bool`, `pick_door_lock(mut, id, actor)`, `bash_door(mut, id, actor)` | `TryUnlock`, `TryPickLock`, `TryBashLock` |
| `detect_secret_door(mut, id, skill: i32, actor)`, `jump_actors(mut, area, jump: bool)` | `TryDetectSecret`, `Map::JumpActors` |
| `container_cursor(id, mode, last: i32) -> i32`, `set_container_locked(mut, id, locked: bool)` | `Container::GetCursor`, `SetContainerLocked` |
| `unlock_container(mut, id, actor) -> bool`, `pick_container_lock(mut, id, actor)`, `bash_container(mut, id, actor)` | as for doors |
| `add_to_container(mut, id, move item: InventoryItem) needs { Resources }` | `Container::AddItem` |
| `take_from_container(mut, id, slot: u64, count: u32) -> Option<InventoryItem> needs { Resources }` | `Container::RemoveItem`, 0 is the whole stack |
| `pile_at(mut, area, p) -> Option<ContainerId>`, `drop_item(mut, area, p, move item) needs { Resources }` | `GetPile`, `AddItemToLocation` |
| `clean_piles(mut, area) -> u64`, `gather_piles(mut, area, p) needs { Resources }` | `ConsolidateContainers`, `MoveVisibleGroundPiles` |
| `region_cursor(id, mode) -> i32`, `check_travel(id, actor) -> Travel`, `enter_region(mut, id, actor) -> bool` | `InfoPoint::GetCursor`, `CheckTravel`, `Entered` |
| `is_everyone_near(area, p, flags: u32) -> bool`, `is_everyone_stopped() -> bool` | `EveryoneNearPoint`, `EveryoneStopped` |
| `operating_distance() -> u32` | `MAX_OPERATING_DISTANCE`, 120 in PST and else 40 |
| `set_head_text(mut, who, text: str, shown: bool = true, append: bool = true, color: u32 = BLACK)` | `OverHeadText::SetText` |
| `show_head_text(mut, who, shown: bool, index: u64 = 0) -> bool`, `fix_head_text(mut, who, p, index: u64 = 0)` | `Display`, `FixPos` |
| `head_height(who) -> i32`, `draw_head_texts(mut, who) -> Vec<HeadPrint>` | `GetHeightOffset`, `Draw`, once for each picture |

- `TargetMode { None, Talk, Attack, Cast, Defend, Pick }`, `Travel { CannotMove, Active, GoCloser, Whole, Selected, MoveSelected }` (`CT_*`), both `Copy`, `Eq` and `Show`.
  `HeadPrint { box: Region, color: u32, text: str, has_background: bool }`.
- Constants, `u32`: `ENP_CAN_MOVE` 1, `ENP_ONLY_SELECTED` 2, `ENP_FAMILIARS` 4, `CONT_LOCKED` 1, `DOOR_LOCKED` 2, `DOOR_BROKEN` 16, `DOOR_FOUND` 256, `DOOR_KEY` 1024, `DOOR_SLIDE` 2048, `DOOR_LOCKEDINFOTEXT` 0x8000.
- `WorldEvent.DefaultSound(DefaultSound { index: u32, channel: str, place: Option<Point> = .None })` is a line of `defsound.2da`, and `MessageText.Constant(u32)` one of `HCStrings`.
- `Message.over_head: Option<ScriptableRef>`: with ONSCREEN_TEXT, a message belongs over this head. The world has no texts, so the one who shows the events finds the text and calls `set_head_text`.
  `speaker` is then the one whose version of the text PST takes. A `Reference` of a lock also plays the sound of its text.
- The caller does what belongs to the action or the windows: walking to the door, `SetModal`, `SetWait(1)`, releasing the action, `ResetTargetMode`, the pause for a trap (`AUTOPAUSE::TRAP`),
  and closing the window of a container whose pile is gone.
- T563: C++ says nothing about the key. The events are the message about the lock and the failed sound, and with the key the sounds of the lock and of the door and the refresh.
- The number of a roll to bash a lock has no sign in C++, so a sum below 0 breaks each lock but those of 100. This stays, with a test.
- D842: `Map::JumpActors` (`Map.cpp:1984`) moves an actor and leaves `SMPos` behind, so until the actor moves again C++ paints its mark on the old tile when a neighbour leaves,
  and finds it there. Blood uses the new tile. As in C++, the push itself only takes the mark off. "T587 doors of the games" keeps the old tiles itself (`OldTiles` in `door_tests.blood`) for the comparison.
- Left to later stages: the experience for locks and traps (done in stage 8 with `share_skill_experience` of `learning.blood`, T696), the contents that an area file gives to containers, keys in bags and filling up stacks when piles come together (9).
  Removing the key from an actor does not update its weight and IE_ENCUMBRANCE yet (9). Turning an actor does not play the sound of its armor yet (8, `SetOrientation`).
- Left out of `Movable.cpp` and `Scriptable.cpp`, for the stage in brackets: `HandleAnkhegStance` with its wait of 15 ticks (11, which knows the type of the animation), `ModalStateCheck` in a step (8),
  the sound of casting that ends with the stance CONJURE (12, in `set_stance`), `GetNextFace` (8, `Actor.cpp:8440`; 12, `Projectile.cpp:1950`), `GetMostLikelyPosition` (WS-13, `GSUtils.cpp`),
  and the target of the dialog that `ClearActions` clears with the action 70 (WS-13).

**Changes of files of earlier stages, for these objects**

- `rules.blood`: `Rules.colors`, `Rules.strength`, `Rules.extra_strength` and `Rules.strength_bonus(column: u64, strength: i32, extra: i32) -> i32` (`GetStrengthBonus`). `blood/formats/rules.blood`: `Colors.new()`.
- `movement.blood`: `World.draw` and `Actor.is_with_party` lose `priv`, with unchanged behaviour.

### Stage 5

The tests in `blood/world/{game,party,rest,timer,calendar,journal,world_map,spawns,travel}_tests.blood` compile only with these names and those of stages 2 to 4.
Everything is `pub` in `gemrb.world`, functions are methods of `World`, and `needs {files}` stands for `needs { std.Log, gemrb.res.Resources }`.

**`game.blood`**

- `load_game_tables(mut) needs {files}`: `mastarea`, and the movies of `restmov`, as the constructor of `Game`.
- `update_game(mut) needs {files, Creatures, Effects, GuiRules, Scripts}` is the part of `Game::UpdateScripts` that counts the combat down and starts the songs. The song starts again every `Rules.time.round_size`
  ticks while no music plays. Whether music plays is a flag that is false until WS-13 fills it.
- `set_control_status(mut, bits: u32, op: i32) -> bool` (`op` is `BitOp`, false for an unknown one), `set_expansion(mut, value: u32) needs {files}` (0 brings the party to the start of the expansion),
  `random_encounter(mut, base: ResRef) -> Option<ResRef> needs {files}`, `.None` where C++ gives false.
- The song -1 of a subarea loads the last master area. If that has no song either, the area stays silent: each further song of it is `SONG_OF_MASTER`, a line that no list has, so the music ends.

**`party.blood`**

- `party_count(alive: bool) -> u64`, `party_member(index: u64, alive: bool) -> Option<ActorId>`, `living_members() -> Vec<ActorId>`, `member_in_slot(slot: i32) -> Option<ActorId>`, `total_party_level(alive: bool) -> u32`.
- `join_party(mut, id: ActorId, flags: u32) -> Option<u64> needs {files}`, `leave_party(mut, id) -> Option<u64>`, `.None` where C++ gives a negative number. `swap_members(mut, first: i32, second: i32)`.
- `select_actor(mut, id, select: bool, flags: u32) -> bool`, `select_all(mut, select: bool, flags: u32)`, `select_single(mut, slot: i32) -> bool`, `party_overflows() -> bool`.
- `add_npc(mut, id) -> Option<u64> needs {files}` gives `.None` for a member, and with RULES_3ED for everybody who is not an NPC yet, as C++ with `SaveAsOriginal`, its default.
- `consolidate_party(mut)` closes the gaps between the slots. Where C++ never ends, as two members have the same slot, it stops.
- `place_persistents(mut, area: AreaId)`: `load_area` calls it at its end, after the members of the party have entered in the same way. It takes the NPCs who are in no area and whose `area_name` is this one.
- `move_party(mut, area: ResRef, to: Point, orientation: Option<Orientation>) needs {files} fails { AreaError }` is `MovePCs`. It also marks the area on all world maps as seen and visited.
- Constants, `u32`: `JP_JOIN` 1, `JP_INITPOS` 2, `JP_SELECT` 4, `JP_OVERRIDE` 8, `SELECT_NORMAL` 0, `SELECT_REPLACE` 1, `SELECT_QUIET` 2, `DF_FREEZE_SCRIPTS` 8, `DF_IN_CONTAINER` 32.
- `leave_party` of an actor whose quick weapons are not set yet sets them and refreshes the action bar (8). `join_party` with `JP_JOIN` does so each time.
- A loud selection of the only selected actor draws as `PlaySelectionSound`: 1 to 100, which must be at most 20 (`Selection Sounds Frequency` of the demo), and then, for a member only, 1 to 100 for the rare voice.
- C++ can list an actor twice in `selected`. The vectors have such lines, so it stays.

**`timer.blood`**

- `update_timer(mut, now: u64) -> bool needs {files, Creatures, Effects, GuiRules, Scripts}`: the time in ms is a parameter, and true means that the scripts run. `fade_to_black(mut, ticks: u64, factor: u16 = 1)`,
  `fade_from_black(mut, ticks: u64, factor: u16 = 1)`, `step_fade(mut, count: u64)`, `shake_screen(mut, by: Point, ticks: i32)`, `GlobalTimer.is_fading() -> bool`, `GlobalTimer.is_viewport_moving() -> bool`.

**`calendar.blood`**

- `Calendar.new(table: gemrb.formats.Table) -> Calendar`, `Calendar.load() -> Calendar needs {files}`, which is empty without `months.2da`, `Calendar.day_of(day: i32) -> i32`, `Calendar.date_of(day: i32) -> Option<CalendarDate>`.
- `CalendarDate { day: i32, month: i32, name: u32 }`, `Eq` and `Show`. An empty calendar has the day 0 and no date.

**`journal.blood`**

- `add_journal_entry(mut, text: u32, section: u8, group: u8, feedback: Option<u32> = .None) -> bool needs {files}`, `delete_journal_entry(mut, text: Option<u32>)` (`.None` deletes all), `delete_journal_group(mut, group: u8)`.
- `next_chapter(mut)`, `set_reputation(mut, value: u32, minimum: u32) needs {files}`, `add_gold(mut, amount: i32) needs {files}`, `share_experience(mut, amount: i32, flags: u32) needs {files, GuiRules}`.
- `SX_DIVIDE` 1, `SX_CR` 2, `SX_COMBAT` 4. The messages are `MessageText.Constant` with the token `ENTRY` or `VALUE`. The real colors are checked by hand, since the vectors only have the red fallback.

**`world_map.blood`**

- `LiveWorldMap` has at least `data: gemrb.formats.WorldMap`, `reached_by: Vec<Option<u64>>` (the link into each area). `LiveWorldMap.new(move data)`, `distance_to(name: ResRef) -> Option<u32>`, `nearest_area(name) -> Option<u64>`.
- With `map: u64`, the position in `World.maps`: `map_area_named(map, name) -> Option<u64>`, `map_area_status(map, area: u64) -> u32`, `change_map_area(mut, map, name, bits: u32, op: i32)` (`op` is `BitOp`),
  `measure_map(mut, map, from: ResRef, side: Option<Edge>) -> bool needs {files}` (`CalculateDistances`, false where C++ gives -1), `map_link(map, from: ResRef, to: ResRef) -> Option<u64>`,
  `travel_map(mut, map, to: ResRef) -> Option<MapTravel>` (`GetEncounterLink`), `add_encounter_area(mut, map, name: ResRef, link: u64)`, `remove_encounter_area(mut, map)`.
- `MapTravel { link: u64, encounter: bool }`, `Eq` and `Show`. `WMP_ENTRY_VISIBLE` 1, `WMP_ENTRY_ADJACENT` 2, `WMP_ENTRY_ACCESSIBLE` 4, `WMP_ENTRY_VISITED` 8, `u32`.
- D833: C++ takes the first area that has the link for the one the way came from, and areas can share links. Here `measure_map` keeps the area for each link. That alone is not enough: the length of a way wraps around at 2^32,
  so an area can be reached from itself. The way back therefore also ends before an area that it has seen.

**`rest.blood`**

- `rest_refusal(checks: u32) -> Option<MessageText>` (`CanPartyRest`, `.None` allows it), `rest_party(mut, checks: u32, dream: Option<u32>, hit_points: i32) -> bool needs {files, Creatures, Effects, GuiRules}` (true for a cutscene).
- `advance_time(mut, ticks: u32, tiring: bool = true) needs {files, Creatures, Effects, GuiRules}`, `is_day() -> bool`, `stop_time(mut, who: Option<ActorId>, end: u32)`, `is_time_stopped_for(id: ActorId) -> bool`,
  `start_weather(mut, conditional: bool, weather: u16)`, `remaining_time_stop() -> u32`, `is_time_stopped() -> bool`.
- "Heal Party on Rest" counts the modified hit points, as C++. If an effect keeps them below the maximum, C++ rests forever. Here the first repeated rest that heals nobody is the last one.
- A recovery rate of 0 in `intoxcon.2da` removes no intoxication. C++ divides by zero.
- `REST_AREA` 1, `REST_SCATTERED` 2, `REST_IN_CONTROL` 4, `REST_ENEMIES` 8, `u32`.
- The message after a rest has the token `HOUR`. C++ also fills `DURATION`, from a string, so the one who shows the message does that.
- The creature that `rest_party` makes to see whether its file exists takes its id and its random numbers, but never enters an area.

**`spawns.blood`**

- `trigger_spawn(mut, area: AreaId, index: u64) needs {files, Creatures}`, `update_spawns(mut, area)`.
- `spawn_creature(mut, area, place: Point, name: ResRef, mut limits: Option<SpawnLimits>, options: SpawnOptions) -> Option<ActorId> needs {files, Creatures}` gives the last creature of a group.
  `SpawnLimits { difficulty: i32, count: u32 }` is `Copy`, `SpawnOptions { radius: Size = 0 by 0, walk_distance: u16 = 0 }`.
- `enter_spawns(mut, area, move data: gemrb.formats.SpawnFile) needs {files, Creatures} fails { AreaError }`, `check_spawns(mut, area)`, `exit_spawns(mut, area)`, both `needs {files, Creatures}`,
  `respawn_nameless(mut, area) needs {files, Creatures} fails { AreaError }`.
- An entry without any `spec` counts no creatures, so its `spec_qty` never stops it, as in C++.

**`travel.blood`**, from `Map.cpp`, without vectors

- `use_exit(mut, id: RegionId, actor: ActorId) needs {files, Scripts}` (`UseExit`) for an actor for whom `enter_region` was true. It needs `run_scripts` of `scripting.blood` without `priv`.
- `move_to_new_area(mut, from: AreaId, to: ResRef, entrance: VarName, direction: u32, travel: Travel, actor: Option<ActorId>) needs {files, Scripts}` (`MoveToNewArea`). `direction` has the bits `ADIRF_*`.
  `GoCloser` and `Whole` take the party and the NPCs below EA_GOODCUTOFF, `Selected` and `MoveSelected` all who are selected, and the others only `actor`. Each gets the text `LeaveArea("..",[x.y],face)` through `Scripts.compile`,
  after `UseExit(0)` and `stop` (`MovementCommand`), the last member first. A text that does not compile still stops the actor.
- For the whole party, `Game.world_map_area` becomes the nearest area on the map that has the current area, also if the target does not exist. Then `WorldEvent.Autosave` comes, except for a target with AF_NOSAVE (1).
  C++ saves inside of the call, before anybody leaves. The event also comes before the orders, but whoever reads it later finds a world in which they have run.
- `clear_trap(mut, id: ActorId, in_trap: u32)`: the position of the region from 0, so `update_actor_state` passes `Actor.in_trap - 1`. `see_spell_cast(mut, who: ScriptableRef, spell: u32)`, `shout(mut, id: ActorId, number: i32, everywhere: bool)`.
- The message for the whole party has no `over_head`: games with ONSCREEN_TEXT show it in the middle of the screen (`SetDisplayText`).

**Changes of files of earlier stages, for the orchestrator**

- `services.blood`: `pub service Creatures { fn create(mut world: World, name: ResRef) -> Option<ActorId> }` with the layer `Creatures.Off`. The actor is in no area. `.None` if there is no such file.
  Stage 6 has the layer that reads files. Until then `Noted` in `game_tests.blood` makes the three creatures of the demo by hand, with the random numbers that C++ takes for them.
- `world.blood`: `World.maps: Vec<LiveWorldMap>`. `remove_actor` and `move_actor` take the mark of the actor off the search map of the area that it leaves, as `Map::RemoveActor`.
- `area.blood`: `Area.spawn_file: Option<LiveSpawnFile>`, a type of `spawns.blood` with the times of the last spawns.
- `events.blood`: `WorldEvent.DefaultSound(DefaultSound { index, channel, place })` and `MessageText.Constant(u32)`, both from stage 4, and the tests of this stage use them. The vectors have no channel:
  "T593 sounds of the weather" checks it, `AREA_AMB` (`SFXChannel::MainAmbient`) without a place. New: `WorldEvent.Autosave`, see `travel.blood`.
- `game_state.blood`: two counters for the songs, private to the package.
- `movement.blood` of stage 4: `set_position` needs a `radius: Size` for the creatures of a rest (20 by 20). C++ looks at a single tile there, not at the circle of the actor.

**Settled by the implementation of stage 5**

- `World.map_in_use` is the world map used last, which stays if no map has the area. `World.change_area_map(mut, area, day) -> bool` in `area_loader.blood` is `Map::ChangeMap`.
- `select_actor`, `select_all`, `leave_party` and `swap_members` need `{files}` too, as they read tables. "Selection Sounds Frequency" is 0 without an option, and `with_demo_game` reads it from `gem-demo.ini`.
- `move_actor` and `remove_actor` also end the walk and its waiting request, as `Map::RemoveActor`.
- `WorldEvent.Autosave` comes before the orders to travel. C++ saves inside of the call, so WS-14 has to know that the orders may have run when it reads the event.
- `GLOBAL::x` in a spawn file works here and not in C++, which is D39 of `blood/AGENTS.md`.
- For later stages: `LoadIniSpawn` in `load_area` with the creatures of areas, which needs `Creatures` (6), and which gives each area of a game with SPAWN_INI at least `SpawnFile.empty`, or the nameless one does not come back;
  experience for locks and traps, which needs `GuiRules` and `Resources` in the functions of `lock.blood` (8);
  the calls of `update_spawns`, `check_spawns` and `exit_spawns`, and `HasWeather` and `GetWeather` with the part of `DrawWeather` that draws no pixels (13). Other gaps have a comment `shortcut:` with their stage.

### Stage 6

The tests in `blood/world/{stat_changes,stats,levels}_tests.blood` compile only with these names and those of the loader.
Everything is `pub` in `gemrb.world`, functions are methods of `World`, `{files}` stands for `std.Log, gemrb.res.Resources` and `{all}` for `{files}, Effects, GuiRules`.

**`services.blood`**

- `Effects` has a new function `undo_spell(mut world: World, spell: ResRef, target: ActorId)`, which does nothing in `Effects.Off`. `EffectQueue::RemoveAllEffects(ResRef)` does two things: it removes the effects of the spell
  from the list, which stage 6 does itself, and it applies the permanent changes of the first ability (timing 1, opcodes with `EFFECT_SPECIAL_UNDO`) backwards, with 0xffffffff - parameter 1. The second is `undo_spell`, for WS-12.
- The vectors have that second part: the harness only wrote down `ApplySpell`, but the undoing ran. In `[refreshing in how]` a druid who loses levels from 15 on takes back `FATIIMM.SPL`, whose opcode 93 sets the base fatigue to -1.
  The layer `Undoing` in `stats_tests.blood` does this for opcode 93 only, the only one in the files of class tables that can be undone. It goes when WS-12 has the opcodes.

**`stat_changes.blood`**

- `enum StatChange { Add, Set, Percent, Multiply, Divide, Modulo, And, Or, BitAnd, BitOr, Not }`.
- `change_base(mut, id: ActorId, stat: u32, value: u32) -> bool needs {all}` (`SetBase`), `change_base_only(mut, id, stat, value) -> bool` (`SetBaseNoPCF`), `change_stat(mut, id, stat, value, react: bool) -> bool needs {all}` (`SetStat`).
  False for a stat from 256 on and for an actor who is not there.
- `adjust_base(mut, id, stat, value, kind: StatChange) -> i32 needs {all}` (`NewBase`), `adjust_stat` with the same parameters (`NewStat`). Both give the change, and 0 for a stat or an actor that is not there.
  All sums and products wrap at 32 bits. `Divide` and `Modulo` by 0 change nothing.
- The highest armor class is 20 with REVERSE_TOHIT and 199 without, whatever RULES_3ED says.
- An ability of 0 or less kills with DEATH_ON_ZERO_STAT, unless the actor has the effect `MinimumBaseStats` with parameter 2 = 1. Otherwise the modified ability becomes 1.
- `luckbon.2da` is read by the number of the row, not by its name.
- A creature cries out if 3 * old > maximum and 3 * new < maximum, products of 32 bits that are compared with a sign.
- Low morale draws one number from 1 to 3 for the kind of panic, unless the current action has ACF_OVERRIDE, the game is in a cutscene or a dialog, both `state_override_flag` and `state_override_time` are set, or the old value was 0.
  A panic ends, with all actions, if the morale rises over `IE_MORALEBREAK` in this very change, or if that stat is 0. The panic itself and its state are stage 8, and the tests only look at whether a number is drawn.

**`levels.blood`**

- `active_class(actor: Actor) -> u32`, `class_mask(actor) -> u32`, `is_dual_classed(actor) -> bool`, `is_dual_inactive(actor) -> bool`, `class_level(actor, index: u64) -> u32` (the index is `ISFIGHTER` and so on, 0 from 13 on),
  `xp_level(actor, modified: bool) -> u32`, all without `mut`.
- `apply_kit(mut, id, remove: bool, class: u32, levels: i32) -> bool needs {files}, Effects`.
- The class mask of a class without a number in `classes.2da` has the highest bit, since C++ shifts by -1.
- An innate ability or a song that is learned brings its own slot. The slot stays when the ability is taken away. Only IWD2 looks whether the ability is known already.
- `GetFavoredPenalties` puts another class with the level of the favoured one at the end of the sorted list. The test keeps this.
- A psionic spell is learned as a wizard spell. A song has a book only in IWD2 and with IWD_MAP_DIMENSIONS, elsewhere it is not learned.
- `FA_` and `FS_` learn a spell and forget it at once, which leaves a slot for innate abilities or for songs, and then apply it.
- Each class of IWD2 has its own limit of experience (D848).
- The nameless one (`IE_SPECIFIC` 2 with PST_STATE_FLAGS) takes the places of his levels from another row of the classes than his class says.

**`stats.blood`**

- `create_derived_stats(mut, id) needs {files}`, `refresh_effects(mut, id) needs {all}`, `number_of_attacks(mut, id) -> i32 needs {files}`, `calculate_speed(mut, id) -> i32 needs {files}`. `consolidate_party(mut) needs {all}` now refreshes all members.
- `number_of_attacks` of IWD2 also sets the attack bonus and its step. In the lines of the vectors the attack comes after that call.
- `GetHpAdjustment` and `RefreshHP` compare the hit points that are left without a sign, so only a sum of exactly 0 is lifted to 1. Negative ones stay.
- `SetupFist`: a new item goes into the slot, and a table without a name for the class empties it (`KillSlot`). Both weigh again and send `Refresh(EF_ACTION)` for a selected actor.
  In a game with random treasure an item that does not exist changes nothing. The row is `IE_SPECIFIC` in pst and the class elsewhere (`FistStat`).
- Each refresh replaces the bonuses of the armor class for dexterity and wisdom, in all games: `SetDexterityBonus` and `SetWisdomBonus` have `mod` 1 if it is not given (`CombatInfo.h:38`). What an effect gave before does not count.
- `number_of_attacks` of IWD2: a monk with a weapon has the attack bonus of a thief and steps of 5. `State:Diseased` with parameter 2 of 10 and 13 takes 2 each, also below 0.
- Other rules without vectors that the tests have: the feats Blind Fight and Strong Back, `luck.2da` with a column of values, the luck by difficulty, icons that go off unless an effect shows them, the end of a charm by an attack,
  the mark of processed triggers, `step_start` of an actor who cannot move, and the delay of the complaint about fatigue by the length of a round.
- Hard mode changes the base stats once, and not for members of the party. The new levels count in `IE_CLASSLEVELSUM` only after the next `create_derived_stats`.

**`actor_loader.blood` and the loading of areas**

- `load_actor(mut, data: gemrb.formats.Creature) -> ActorId needs {files}`, `load_character(mut, data: gemrb.formats.Character) -> ActorId needs {files}`, and the layer `Creatures.Files`.
- A file that is missing, cut off or wrongly signed gives `.None`. It takes no id, draws nothing and is logged by name. An area leaves that creature out and goes on with the next one.
- `load_area` and the functions of `spawns.blood` need `Creatures`, `Effects` and `GuiRules` too. `enter_area`, `join_party` and `leave_party` need `{all}`.
- The avatar is the last row, by number, that is not above the lower 16 bits of the id. Below the first row there is none (D835): circle size, `IE_DONOTJUMP` and speed are 0, and the actor explores nothing.
- The movement rate comes from `moverate.2da` by the full id, else from the number of walk pictures, else it is 9.
- The first entry into an area has up to two draws: the walk pictures, made in the first refresh unless `moverate.2da` has the animation, and the stance pictures, made again by `SetUsedWeapon`.
  Pictures of one frame draw nothing. The equipped slot does not matter. Later entries draw nothing.
- `load_area` adds the members without settling them, then the NPCs, then all settle in from the last to the first (`InitActors`). With SPAWN_INI it then looks around and enters the spawn file, which is
  `SpawnFile.empty` if the area has none.
- A stack size of 1 counts as 0. A memorized spell that two pages name belongs to the first one.
- `World.control.difficulty` starts at 3, as `Difficulty Level` in `defaults.ini`.
- Left out of T598: the three random items of pst (`ResolveRandomItem`, stage 9) and the fist of iwd2, whose table the generator had not loaded. Left out of T597: the event `effects off` of the nameless one (stage 9).

**What belongs to later stages**

- No section and no field of `[changes of stats in ...]` and `[refreshing in ...]` is left out. Slots with a bonus, circle size, speed and stance come from rules of `Actor` that stage 6 has.
- Stage 6 has only the part of `KillSlot` that empties the slot. Taking off an item with its effects, armor and weapons in `refresh_effects` are stage 9.
- Learning and forgetting is only what the class tables need. The other rules of the books are stage 10.

**Expected values from reading C++, for the next build of the vectors**

- `hard mode`: bg2 and iwd2, an enemy, a controllable one, a member, and both flags. Fields: base stats, attack.
- `kits`: `ApplyKit` with more, equal and fewer levels, for one class, several and two in turn. Fields: known spells, memorized spells, slots, the spells that were applied and taken back.
- `nameless one`: `IE_SPECIFIC` 2 and three levels in pst. Fields: all class levels, active class, average level.
- `experience`: `AddExperience` in iwd2 by race, subrace, sex and mix of classes, and in bg2 at the limit of a class while the old class sleeps. Field: experience.
- `fists`: `SetupFist` with a new item, with an empty name and with an item that does not exist, selected or not, and by `IE_SPECIFIC` in pst. Fields: slot, weight, events.
- `morale`: changes of `IE_MORALE` around `IE_MORALEBREAK` with and without a panic, an order, a cutscene and the override of the game. Fields: state, actions, number of draws.
- `zero stats`: each ability at 0 in bg2ee with and without `MinimumBaseStats`, and in iwd. Fields: ability, flags.
- `armor bonuses`: `RefreshEffects` in iwd2 and bg2 after an effect gave another bonus, which has to be replaced. Fields: bonus, total.
- `first area`: `SetMap` in iwd2 for each equipped number and an item in one slot of the weapon sets, also numbers above 3. Field: the equipped number after it.
- `area actors`: `AREImporter::GetActor` in iwd2 and pst with each flag, the margin of the difficulty, the troll of ar6104 and a dead one whose body goes. Fields: flags, allegiance, `IF_CLEANUP`.
- `skill table`: `GetSkill` in iwd2 with a short row in `skillsta.2da`. Field: skill. Also with a name that is no stat, which counts as a stat of 0.
- `attacks`: `GetNumberOfAttacks` in iwd2 for a monk with and without a weapon, alone and with another class, and with both diseases. Fields: number, attack bonus, step.
- `charm`: `RefreshEffects` after an attack, by allegiance of both and kind of the effect. Fields: allegiance, effects, flags of the triggers.
- `books`: `GA_`, `FA_` and `FS_` for spells of all kinds in bg2, how and iwd2. Fields: known spells, memorized spells, slots.
- `icons`: drink, fatigue and an effect `Icon:Display`. Field: portrait icons.
- `bonus luck`: `luck.2da` with a column of values, at each difficulty. Field: luck.
- `experience limit`: each class of iwd2, to confirm D848. Field: experience.
- `hurt`: hit points from above to below a third, also with values from 2^30 on. Field: messages.
- `speed`: `CalculateSpeed` in pst with an avatar that has a walk scale, walking and running, at each factor of encumbrance. Field: speed. For stage 11.
- `luck`: a change of the wisdom in pst with a `luckbon.2da` whose rows have other names. Field: luck.
**After the merge with stage 11**

- `set_animation` makes `drawing.animation` with its colors, equipment and a locked palette, clears `parts` and `shadow`, and calls `update_circle`. The movement rate comes from the number of real walk pictures, and an actor without `drawing.animation` explores nothing.
- `World.animation_files` is new: every change of a stat can reach `SetAnimationID`, which needs the pictures. The first animation loads them. Drawing takes its files as a parameter, so WS-16 should hand it this field, or both keep the pictures.
- `calculate_speed` with RESDATA_INI uses the walk and run scale of the avatar. The repository has no `resdata.ini`, so in the vectors all scales and speeds of pst are 0.
- Open: overlays and the seven eyes (stage 12). Done since then: the pulse of the circle and the speed per tick (stage 8, T699), two weapons, ranged weapons, their colors and effects of equipment (stage 9).

### Stage 7

Four slices, in this order: **combat** (values), **attack** (rounds), **damage**, **death**, each with a file of that name and its `_tests.blood` in `blood/world/`.
Everything is `pub` in `gemrb.world`, functions are methods of `World`, `{files}` stands for `std.Log, gemrb.res.Resources` and `{all}` for `{files}, Effects, GuiRules`.
Test coders may add names, and write them here. All signatures were compiled as stubs, which are in `.e2e-first/ws-11-world/stage7-stubs.patch`. One name changed: `use_weapon_on`, as `actor_drawing.blood` has a `use_weapon`.

**`combat.blood`** (T601, T680, T682, T683)

- `lucky_roll(mut, id, dice: i32, sides: i32, add: i32 = 0, flags: u32 = LR_CRITICAL, opponent: Option<ActorId> = .None) -> i32`, with the flags `LR_CRITICAL`, `LR_DAMAGELUCK` and `LR_NEGATIVE`. Less than one die or side draws nothing.
- `struct CombatDetails { to_hit: i32, damage: i32, speed: i32, critical: i32, style: i32 }` and `combat_details(mut, id, left: bool, target: Option<ActorId>) -> Option<CombatDetails> needs {files}` (`GetCombatDetails`).
  `.None` is a weapon without an `ability`. It also sets `to_hit` of the actor and `proficiency_damage` of the weapon.
- `to_hit(mut, id, flags: u32, target: Option<ActorId>) -> i32 needs {files}` (`GetToHit`), `defense(mut, id, kind: u32, flags: u32, attacker: Option<ActorId>) -> i32 needs {files}` (`GetDefense`).
- `damage_kind_of(id, header_kind: u32) -> u32` (`ConvertDamageType`), `weapon_damage_bonus(id, weapon: WeaponInfo) -> i32`, `armor_penalty(id) -> (i32, i32) needs gemrb.res.Resources` (armor and shield, `GetArmorSkillPenalty(1)`),
  `racial_enemy_bonus(id, target: Option<ActorId>) -> i32`, `is_behind(id, target: ActorId) -> bool`, `is_within_range(id, target: ActorId, feet: u32) -> bool` (`WithinPersonalRange`), all without `mut`.
- `is_invisible_to(id, viewer: Option<ActorId>, kinds: u32) -> bool` (`IsInvisibleTo`, bits 1, 2 and 4). `is_hidden_from` in `area_queries.blood` becomes this function with 5.
- `backstab_damage(mut, id, target: ActorId, weapon: WeaponInfo, factor: i32, damage: i32) -> i32` and
  `sneak_attack_damage(mut, id, target: ActorId, weapon: WeaponInfo, factor: i32, immune: bool) -> (i32, i32) needs Effects`: the damage and the factor that is left, as C++ changes its parameter.
- `modify_weapon_damage(mut, id, target: ActorId, weapon: WeaponInfo, damage: i32, critical: bool) -> (i32, bool) needs {all}` (`ModifyWeaponDamage`, with `AdjustEnchantment`).
- `roll_saves(mut, id) needs {files}` and `saving_throw(mut, id, kind: u64, modifier: i32, effect: Option<LiveEffect>) -> bool needs {files}`. IWD2 needs the effect: without one C++ stops, and here it counts as an empty one.
  `SavingThrows.previous` becomes `previous_kind: i32 = -1` and `previous_roll: i32 = 0`, as C++ keeps both.
- `matches_ids(target: ActorId, table: u32, value: u32) -> bool` (`match_ids`) and `bonus_against(id, effect: str, target: ActorId) -> i32` (`BonusAgainstCreature`), on `World` because they need classes and opcodes.
- `Rules.damage_kinds: Map<u32, DamageKind>` with `DamageKind { text: u32, resistance: u32, bonus_kind: i32, reduced: bool, chunks_at: i32 }` from `dmginfo.2da`. It replaces `ItemRules.damage_texts`, which only `damage_details` reads.
  A kind without a row in the table has no text and no resistance, as in C++.

**`attack.blood`** (T602, T681)

- `perform_attack(mut, id, time: u32) needs {all}`, `init_round(mut, id, time: u32) needs {files}`, `stop_attack(mut, id)`, `attacked_by(mut, id, attacker: ActorId)`, `reset_state(mut, id) needs {files}, Effects`.
- `use_weapon_on(mut, id, target: ActorId, left: bool, blow: Option<WeaponBlow>) -> bool needs {all}` with `WeaponBlow { damage: i32, critical: bool }` is the part of `UseItem` that an attack uses. `.None` is a miss.
  Stage 12 writes `use_item` in `item_use.blood` and calls this for weapons.
- `auto_pause(mut, id, reason: u32)`: `Pause(true)`, the message and the viewport, by the options `Auto Pause State` and `Auto Pause Center`. The reasons are the numbers of `AUTOPAUSE`.
- `EffectList.weapon_effects(opcode: u32, parameter2: u32) -> Vec<(ResRef, u32)>` in `effects.blood` gives the files and powers that `AddWeaponEffects` loads.
  `use_weapon_on` reads them with `gemrb.formats.read_effect`. A file that is missing or broken adds nothing.

**The projectile of an attack.** The `Projectile` of stage 1 is enough, with two new fields: `shake: i32 = 0` and `timeless: bool = false` (`PTF_TIMELESS`, melee attacks ignore a stop of the time).

- A hit goes to `actor.attack_projectile` and waits there for the end of the animation. A miss of a ranged weapon goes to `area.projectiles` at once, with `state: .New`, without effects.
- Stage 7 fills `kind` (the number of the item), `name`, `range`, `form`, `caster`, `level`, `effects`, `shake` and `timeless`, and for a miss `target`, `origin` and `position`. The rest stays as it is made, and nothing moves it.
- `name` comes from `projectl.ids` (`Rules.projectile_names: Map<u32, ResRef>`). A number above the highest one takes 0, as `GetProjectileByIndex` does. Without the table there is no name, but the projectile is there.
  `gemprjtl.ids` is read after `projectl.ids`, and its names replace those of the same number.
- Stage 12 fills `data` from the PRO file, launches `attack_projectile` and moves what is in `area.projectiles`. It must not read `data` of a projectile of stage 7 before that.
- The first effect is `Damage`: parameter 1 the damage, the kind in the upper half of parameter 2, parameter 3 = 1, `source_type` 1. `is_variable` is the critical hit, in PST the number of `crits.2da`.

**`damage.blood`** (T603, T684, T685)

- `struct Blow { amount: i32, kind: u32, hitter: Option<ScriptableRef> = .None, way: DamageWay = .Add, critical: i32 = 0, save_flags: u32 = 0, flags: u32 = 0 }`, `enum DamageWay { Add, Set, Percent }`.
  `Set` leaves so many hit points, and `Percent` is a part of the highest ones.
- `damage(mut, id, blow: Blow) -> i32 needs {all}` (`Damage`): the damage that was done, below 0 if it healed.
- `modify_damage(mut, id, hitter: Option<ScriptableRef>, damage: i32, kind: u32) -> (i32, i32) needs {all}`: damage and what was resisted, `DR_IMMUNE` for all.
- `get_hit(mut, id, damage: i32, kills: bool) needs {all}`, `is_spell_disrupted(mut, id, damage: i32) -> bool needs {files}`, `check_cleave(mut, id) needs {files}, Effects`,
  `play_damage_animation(mut, id, kind: u64) needs {files}` with `Rules.damage_pictures` from `damage.2da`, and `play_hit_sound(mut, id, kind: u32)`.

**`death.blood`** (T603, T686 to T689)

- `die(mut, id, killer: Option<ScriptableRef> = .None, gives_experience: bool = true) needs {all}`, `check_on_death(mut, id) -> bool needs {all}` (true: the caller removes the actor),
  `resurrect(mut, id, at: Point) needs {all}` (0,0 leaves the actor where it is), `destroy_actor(mut, id)` (`DestroySelf`).
- `party_member_died(mut, id) needs {files}` and `react_to_death(mut, id, dead: VarName) needs {files}`.
- `copy_actor(mut, id) -> ActorId needs {all}` is `CopySelf(true, false)`, for the pieces of a body. `shortcut:` without the things, books and effects of the source, until the opcodes of WS-12 copy them.

**Messages** (the tests read them as text or by their tokens)

- A line with a number behind it is the `Constant` with the token `VALUE`. A roll for an attack is `AttackRoll` or `AttackRollLeft` with the attacker as speaker and the tokens `ROLL`, `BONUS` (with its sign) and `RESULT` (the number of the text `Hit` or `Miss`).
- The details of damage have the tokens of C++: `AMOUNT`, `TYPE` (the number of the text in `dmginfo.2da`), `RESISTED` and `DAMAGER`, immunity `DAMAGEE` and `TYPE`, a miss by concealment `TARGETNAME`, and the shell `AMOUNT` and `DAMAGER`.
  Actors are their ids as decimal numbers, and WS-16 puts the names in.
- `HasStringReference` is true for every text in the vectors, so the world always gives the detailed text. WS-16 takes the older one if a game has no detailed one. No vector shows that case.

**What exists and is used:** `number_of_attacks`, `World.proficiency`, `stars`, `is_dual_wielding`, `used_weapon`, `averts_critical`, `break_item`, `equip_best_weapon`, `charge_item`, `item_projectile`, `item_effects`,
`share_experience`, `set_reputation`, `living_members`, `actors_near`, `send_trigger_to_all`, `add_trigger`, `drop_items`, `destroy_items`, `select_actor`, `clear_mark_of`, `clear_path`, `delay_comment`, `set_stance`, `set_position`,
`load_scripted_animation` with `Actor.add_scripted_animation`, `EffectList.sum_damage_reduction`, `is_immune_to_weapon`, `lower_parameter1`, `lower_parameter3`, `World.has_player_class`, `class_mask`, `active_class`, `Orientation.facing`.

**Changes in files of earlier stages**

- `stat_changes.blood`: `fall_dead` goes, and `settle_hit_points` and `settle_ability` call `die`. Both then need `{all}`. Only `react` calls them (and `settle_ability` the other one), and it has `{all}` already, so no other signature changes.
  C++ gives no killer there, so `die` takes `core.last.hitter`. Its value is written after `die` returns, as in C++, so a dead actor keeps the hit points below 0.
- `spawns.blood` (`respawn_nameless`): the final fight calls `die` before the window, and the return calls `resurrect`. `actor.blood`: `SavingThrows`. `area.blood`: two fields of `Projectile`. `items.blood`: `damage_texts`.
- `priv` hides a name outside of its file, so these lost it, and are visible in the package only: `safe_stat` (`stat_changes.blood`), `has_spell_state`, `sum_to_hit` (`stats.blood`), `matches` (`effects.blood`), `experience_for_rating`,
  `tell_value` (`journal.blood`), `tell_roll`, `roll_die` (`lock.blood`), `race_name` (`party.blood`), `has_magic_weapon`, `area_of`, `clear_stance`, `shield_slot`, `armor_slot` (`inventory.blood`).
- New in `rules.blood`: `Rules.feat_stats: Vec<u32>` from `featreq.2da` (the stat with the level of a feat), and `Rules.hit_armors: Option<Map<u32, i32>>` with the key `armor` of `resdata.ini` or `sounds.ini`.
  Games with one of these features never ask the actor for its armor when a hit sounds, also if the file is missing.
- New in `stat_changes.blood`: `change_base_bits(mut, id, stat, bits, on: bool)` (`SetBaseBit`).
- `number_of_attacks` in IWD2 stops at the sum of the levels, as C++ does. `speak` shows no text in games with ONSCREEN_TEXT.
- `auto_pause`, `stop_attack` and `attacked_by` need `{files}`, as selecting an actor reads tables.
- `party.blood`: next to `speak`, `creature_sound(mut, id, which: u64) -> Option<ResRef>` stands for `GetSoundFromFile` and gives `.None` until stage 8. `die`, `get_hit` and `perform_attack` call it where C++ does, so stage 8 changes one function.
- `rest.blood` sets `modal.kind` itself in `lie_down`. `reset_state` and `die` do the same, and stage 8 replaces all three by its `set_modal`.

**Older tests that change**

- `stat_changes_tests.blood`: `DEATH_TRIGGER` and `death_events_text` add what stage 7 now does. They go, and the lines of `[changes of stats in ...]` have to come from the code. Tests of single deaths there (`limits of the hit points`, `abilities at zero`) look at the flags only.
- `equipment_tests.blood`, `T662 the things of the nameless one`: its `shortcut:` goes, and he dies with `die`. C++ does not raise him in that test, as his stats do not say yet that he is dead, and `resurrect` keeps that.
- Any test that takes the hit points of an actor to 0 now has events, triggers and random draws of the death. Run `stats_tests`, `levels_tests`, `rest_tests`, `party_tests`, `item_spells_tests` and `actor_loader_tests` once after slice death.

**The sections of `world.txt` and the differences.** The committed sections stay as they are. Eight differences reach their lines. The test undoes each of them in one place, named after its number, and a section of `known_differences_world.txt` proves the C++ side:

- D834 in `[attacks and saving throws in iwd2]` and `[rounds in iwd2]`: the random draws differ too, so the test changes the target and not the text. C++ succeeds if the target has `IE_DISABLEBACKSTAB`, a weapon immunity or an uncanny dodge that counts.
  The test gives the target `IE_DISABLEBACKSTAB` exactly if it has none of them, and takes the bit 0x200 of `IE_UNCANNY_DODGE` away.
- D918 in the sections of bg1, how and pst: where C++ would not backstab, the test switches `PROPER_BACKSTAB` on and lets the target look at the attacker.
- D915 in `[attacks and saving throws in ...]` of all games but iwd2: an invisible target has 8 less in the first number of `defense`.
- D919 in `[rounds in ...]` and the new sections of the second edition: C++ applies a spell with the name `*`. For the time of an attack the test gives the spell another name, so the port reports it where C++ does, and the events show it as `*`.
- D910 in `[damage in ...]`: C++ never lowers the morale. The refresh after each blow brings it back to 10 anyway, so the test adds what the rule took.
- D897 in `[damage in how]`: C++ gives the first member what a leaving one carries, and what finds no room lies on the ground, which later lines count. `give_like_cpp` does that after `leave_party`, as `Game.cpp:382` does.
- D926 in `[damage in iwd2]` and `[damage in pst]`: some have highest hit points below 0. `undo_percent` of `damage_tests.blood` gives those the damage that C++ computes.
- D927 in `[attack bonuses in pst]`: three lines have another first number of `defense`. This section proves the C++ side too.

If more than these differ, it is a defect of the port and not a ninth correction.

**What the vectors do not reach.** The pairs have no effects, no feats, no spell states and no options, `Damage` gets no `saveflags` and no `specialFlags`, only targets are members of the party, and in `rounds` the attacker is in no party. By file and line of C++:

| Rule | C++ | Scenario |
|---|---|---|
| bonus against a kind of creature, for attack, damage and armor class; enchantment against a kind | `EffectQueue.cpp:1893`, `Actor.cpp:4349`, `7150`, `7343`, `9595` | T680 |
| feats: weapon finesse, precise shot, rapid shot, ambidexterity and two weapons, expertise, power attack; Tenser and magic weapons | `6930`, `7041`, `7075`, `7155`, `7174`, `7204`, `7237` | T680 |
| Dead Truce and the token of PST | `7331`, `7335` | T680 |
| puppets, smite evil, concealment by the attacker and Blind Fight, eye of the sword, invulnerable targets, a target that cannot move | `7526`, `7534`, `7540`, `7595`, `7604`, `7674` | T681 |
| critical hits: helmets, dirty fighting, the state of PST, immunity, spells on critical hits and misses, the threshold of a miss, shaking | `7083`, `7363`, `7563`, `7633`, `9727`, `9956` | T681 |
| weapons that break, other dice against large creatures, favourite weapon, berserk | `7446`, `7479`, `7579`, `7648` | T681 |
| the option for sneak attacks with `sneakatt.2da` and `crippstr.2da`, hamstring, arterial strike, crippling strike, a spell of the backstab | `9677`, `9691`, `9782` | T682 |
| saves with a bonus against a school, `spin101`, race, feats, traps, paladins nearby, clerics of Bane, difficulty, taming | `3246`, `3299`, `3329` to `3390` | T683 |
| eye of the mage, mirror images, tortoise shell, golems, iron skins, cloak and armor of PST, guardian mantle, damage reduction by enchantment | `4364`, `4373`, `4395`, `7721`, `7761`, `7772`, `7795`, `7808`, `7817` | T684 |
| damage by stunning, waking up, limits and drains, spells that are disrupted, cleave, innocents, morale | `4155`, `4171`, `4250`, `4467`, `4484` to `4549`, `4508`, `4530` | T685 |
| petrified and frozen bodies, pieces of a body | `4268`, `4309`, `4442`, `4455` | T686 |
| experience of the killer, summons and familiars, reputation, `PM_KILLED` | `5600`, `5726`, `5748` | T686 |
| morale of those nearby, `death.2da`, the members of the party | `3625`, `5566`, `Game.cpp:1342` | T687 |
| disintegration, corpses that stay or go, `EXTRACOUNT`, `KAPUTZ` and other variables, death counters, plot, the protagonist | `5753`, `5775`, `5823`, `5834`, `5870` to `5948` | T688 |
| resurrecting in PST, with a name that is too long, with morale | `5497`, `5506` | T689 |

The numbers without a file are lines of `Actor.cpp`. Gore is on in half of the cases of `[damage in ...]`, but the section only prints the first lines, so the test coder looks at a full output before writing T686.

**New sections**, all in `blood/e2e/WorldVectorsCombat.h`, included by `WorldVectors.h` like those of stages 5, 6 and 10. All of them are written before one compile of `blood_vectors`. The seed of a case is its number in its group, from 1:

| Section | Games | Scenario |
|---|---|---|
| `attack bonuses in <game>`: one line for each rule alone and for some together | bg2, how, iwd2, pst | T680 |
| `special attacks in <game>`: `PerformAttack` with one rule each, for members too | bg1, bg2, how, iwd2, pst | T681 |
| `sneak attacks in <game>`: options, tables, states and positions | bg1, bg2, how, iwd2, bg2ee | T682 |
| `saving throws with bonuses in <game>` | bg2, iwd2, pst | T683 |
| `protections from damage in <game>` | bg2, iwd2, pst | T684 |
| `what damage does in <game>` | bg1, bg2, bg2ee, iwd2, pst | T685 |
| `killers in <game>`, `pieces of a body in bg2` | bg2, iwd2, pst | T686 |
| `reactions to a death in <game>` | bg2, how, pst | T687 |
| `the dead in <game>`: line before and after each call of `CheckOnDeath` | bg2, iwd2, pst | T688 |
| `resurrections in <game>` | bg2, pst | T689 |
| `more attack bonuses in <game>`, `more special attacks in <game>`, `more damage in <game>`, `more deaths in bg2`: what the wrong versions of review round 1 showed to be missing | bg1, bg2, bg2ee, iwd2 | T680, T681, T684, T688 |
| `luck in fights in <game>`: luck against concealment, mirror images and disrupted spells, where `LR_CRITICAL` is the default | bg2, bg2ee, iwd2 | T681, T684 |
| `speakers that die in bg2`: the speaker of a dialog that did not begin | bg2 | T688 |
| in `known_differences_world.txt`: one section for each of D910 to D926 that a run can show, and D834 again with a dodge and an immunity | | T625 |

Their files are in `gemrb/tests/resources/combat/`, as the committed sections read `world/`: items, an EFF file and tables, with a folder in it for each other version of a table. `blood/` is for the Blood tests only:
the process that wrote the vectors had looked for `fistweap.2da` in a game without it and then kept `FIST` in all games (`GameData.cpp:793`), and it had copies of four spells under other names. `fight_world` sets the options of `defaults.ini` that a fight asks for. `CastSpellOnCriticalHit` has a name only in `ee/effects.ids` there, as no `effects.ids` of the engine has one.

`fights_tests.blood` reads these sections: a line `== game folder | words` starts a group, `> words` a case, and each line after it is a step, `step = answer | what changed, draws | events`. The words are explained at the top of `WorldVectorsCombat.h`.
A test repeats the steps and compares all of it. What it changes in the lines of C++ is in the test, with the line and the number of the difference.

What the run showed, and the tests now ask for:

- All of D834 and D910 to D926 show in `known_differences_world.txt`. The vectors have no numbers of messages, so D928 has a test without them. D921 and D922 need `creature_sound`, so their tests come with stage 8 (T606).
- D912: a shell that breaks exactly leaves 0 damage, and the blow goes on like others that are absorbed, with a picture and without a sound, a stance or a trigger. D913: the same for the armor spell, which ends at exactly 0 points and lets a healing through, and what is more than its points meets the resistances.
- Without the key of `kaputz` in the table, `CheckOnDeath` sets a variable with an EMPTY name to 1. The port does it too.
- `area.pro` gives its projectile a `shake` of 16573 and the flag for a stopped time, and one that flies loses its target (`Projectile.cpp:NextTarget`). `with_its_file` adds that for this file only, until stage 12 reads the files.

**What stays a shortcut**

- Stage 8: `GetSoundFromFile`, sound sets and `VCMap` in `speak`, `SetModal`, the kind of panic, buttons after an attack, `TryUsingMagicDevice` (an attack always succeeds in it).
- Stage 12: `UseItem` for anything but weapons, the launch and flight of projectiles, the PRO file, and the check for the aura, which attacks do not have.
- WS-12: `Damage` from the opcode, all effects that are only listed, copies of actors with things and effects. WS-13: the actions that call `perform_attack`, and the wait after the sound of `death.2da`, whose length the world does not know.
- WS-16: `GetSoundLength`, text over a head in PST as an event, and pictures of a personal critical hit of PST. C++ asks for fewer than -10 hit points before the blow, which a living actor never has, so `crits.2da` never shows there either.

### Stage 8

Four slices, in this order: **speech**, **modal**, **learning**, **stance**. Each can be built and tested alone, and each uses the ones before it. Every slice has a test file `<name>_tests.blood` in `blood/world/`.
Everything is `pub` in `gemrb.world` unless it says `priv` or "package", functions are methods of `World`, `mut` is `mut world`, `{files}` stands for `std.Log, gemrb.res.Resources` and `{all}` for `{files}, Effects, GuiRules`.
Test coders may add names, and write them here. The signatures were not compiled: the test coder of a slice writes them as stubs first. The numbers without a file are lines of `Actor.cpp`.

For one slice: the test coder writes all C++ sections of the slice, `blood_vectors` is compiled once, then come the Blood tests, then the implementation. The tests of the next slice start when these are green.

**What earlier stages left**

Every place that names stage 8 is here. A row without a slice says who takes it instead.

| Place | What C++ does | Slice, or why not |
|---|---|---|
| `party.blood:489` `play_selection_sound` without the sounds of files; `design.md` "Stage 7", `creature_sound` | `PlaySelectionSound`, 3747; `GetSoundFromFile`, 8910 | 1 |
| `party.blood:511` `speak` without `vcremap.2da` and sound sets | `VerbalConstant`, 3579 | 1 |
| `party.blood:531` `creature_sound` gives `.None` | `GetSoundFrom2DA`, 8925; `GetSoundFromINI`, 8993 | 1 |
| `attack.blood`, `play_swing_sounds`: the sound after a swing count of -2 (`review-stage7-1.md:73`) | `PlaySwingSound`, 4958 | 1: the code repeats `common` already, and is heard as soon as `creature_sound` answers. T690 tests it |
| tests of D921 and D922 (`review-stage7-1.md:95`, `proposal.md:163`) | 5652, 4992 | 1: T690 and T625 |
| `WorldVectorsCombat.h:554`, `IsRenumbered` leaves out cases that `vcremap.2da` renumbers | 3582 | 1: the committed sections do not change. The new sections of slice 1 have these cases |
| `movement.blood`, `set_stance` and `lock.blood`, `face`, without the sound of the armor (`review-stage4-1.md:163`) | `Movable.cpp:88` to `105`, `PlayArmorSound`, 11843 | 1 |
| `timer.blood:212` nobody answers to a banter | `GetPartyComment`, 3712 | 1 for the lines. The dialog of `I_DIALOG` is an event for WS-13 |
| `rest.blood:409` `lie_down`, `attack.blood` `reset_state`, `death.blood` `die` write `modal.kind` themselves (line 899) | `SetModal`, 6584 | 2: all three call `set_modal(id, .None)` |
| `party.blood:381` `consolidate_party` without modal spells (line 88) | `Game.cpp:322` to `335` | 2 |
| `Game::ResetPartyCommentTimes` (line 91, `log.md:48`) | `Game.cpp:2539` | 2: `delay_party_comments` |
| `stat_changes.blood:354`, `stat_changes_tests.blood:469`, `WorldVectors6.h:921`: only the draw for the kind of a panic | `pcf_morale`, 846; `Panic`, 4067 | 2 |
| `attack.blood:437` magical devices never fail (lines 977 and 1042) | `TryUsingMagicDevice`, 9484 | 2, for attacks. `UseItem` and `UseItemPoint` for other things are stage 12 |
| line 547: `OverrideActions`, `IdleActions`, `nextBored` | 4025, 3847, `Scriptable.cpp:328` to `368` | 2 |
| `movement_tests.blood:1310` stands in for the spell that finds traps | `UpdateModalState`, 8014 | 2 brings the function, 4 takes the stand-in away |
| `rest_tests.blood:137` leaves out the spell of each tick | 8014 | 2 |
| `levels.blood:484` `FA_` and `FS_` do not tell the name; line 1354, `Actor::LearnSpell` | `LearnSpell`, 6432 | 3 |
| `lock.blood:227` no experience for locks and traps (line 712, `review-stage5-2.md:34`; line 597, which is corrected) | `Highlightable.cpp:171` to `210` and `270` to `317` | 3 |
| `rest.blood:567` the protagonist learns nothing from a dream | `Game.cpp:1737` to `1756` | 3 |
| `party.blood:132` and `stat_changes.blood:138` no row of buttons | `InitButtons`, 10021; `pcf_class`, 1046 | 3 as data. The row on the screen (`GetActionButtonRow`, 9131) is WS-15 |
| `party.blood:270` and `death.blood:308` quick items | `ReinitQuickSlots`, 6020 | 3 |
| `journal.blood:98` and `stat_changes.blood:138` paladins do not fall, nobody is happy | `pcf_reputation`, 905; `UpdateHappiness`, 870 | 3 |
| `WorldVectors6.h:1375`, `review-stage9-2.md:13`, `review-stage6-2.md:32`: quick slots of the first area | 9408 | 3: only the test is missing. The comment in the header is out of date and is corrected |
| `review-stage10-books-1.md:70` `in_order` sorts the names of "kits" | `ApplyClab`, 535 | 3: with `world.texts` set the lines are compared as they are |
| line 815: pulse of the circle, speed in each tick; `review-merge-6-11.md:104` running is not faster | `UpdateActorState`, 7919; `Actor.h:718`, `Map.cpp:528` | 4 |
| line 1245: `play_walk_sound` from the updates of actors | 7993 | 4 |
| `log.md:74`: after a change of equipment `parts[0]` has no picture until the next update | 7961 | 4: no part counts as `anim.empty()` |
| line 815, overlays and the seven eyes; line 1248, `STATE_INVIS2` | | stage 12, as those lines say |
| launch of `attack_projectile` in the update (7942) | `Map::AddProjectile` | stage 12, which has the flight. The place is marked with a `shortcut:` in `update_actor` |
| hit points over the head (7934), length of sounds, place of the listener, option `Subtitles`, `DS_QUEUE` | | WS-16: the world reports data only. See "What stays a shortcut" |
| `CommandActor` (3813), `SetSoundFolder` (9233) | | WS-15: only the GUI calls them |
| `CheckForReplacementActor` | | WS-14, as the table "Boundaries" says |

#### Slice 1: speech

**`speech.blood`** (T606 without `region`, T690, T691, T692, T625 for D921 and D922). `speak`, `creature_sound`, `play_selection_sound` and their constants move here from `party.blood`. Names and places of the calls stay.

- `speak(mut, id, first: u64, count: i32, circle: bool = true) -> bool needs Resources`, package (`VerbalConstant`, 3579 to 3613). In this order:
  1. `first` becomes `rules.verbal_numbers.get(first) ?? first`. The question for `DYING_SOUND` is asked of the new number.
  2. Anything but dying is silent with `STATE_CANTLISTEN | STATE_SILENCED` in the modified state.
  3. With a sound set: for `count - 1` down to 0 the name of `first + i` is made by `voice_name`, and the first one whose file exists as WAV or OGG ends the search. Then `draw(0, i)` picks a line at or below it, and this one is played even if it has no file.
     The search renumbers a second time (`GetVerbalConstantSound` with `resolved` false, 9111), the sound that is played does not. Both stay as in C++.
     Somebody without an area gets the answer true and the draw, but nothing is reported. Without `MC_EXPORTABLE` a line of the actor is said instead of the voice, and an empty name of a sound falls back to that line.
  4. Without a sound set: the lines from `first` on without a gap, and `draw(0, n - 1)` only if there is one (3564). This is what `speak` does now.
  5. `circle` decides about `Sound.speaker`. `VerbalConstant` turns the flag over (`flags ^= ... DS_CIRCLE`, 3585), so `play_selection_sound` (3781) and `play_war_cry` (3802), which pass it, have no circle, and all others have one.
- `priv voice_name(actor: Actor, number: u64, resolved: bool) -> ResRef` (9080 to 9113): the set `main` has the 13 suffixes of the table there and no others, so another number leaves the name of the set itself (9260): `MAIN.wav` counts as a found file, draws, and plays nothing. Then the letters of `rules.voice_letters`, and else two digits. The folder is that of `GetSoundFolder(1, ...)`, 9260: only with `SOUNDFOLDERS`.
- `creature_sound(mut, id, which: u64) -> Option<ResRef> needs {files}`, package (`GetSoundFromFile`, 8910). `.Some("")` is a found row with nothing in it, and `.None` no answer. Callers treat an empty name as silence, but it is not `.None` for the comparison `own != common` in `play_swing_sounds`.
  - Table (8925 to 8989): the file is the prefix of the animation, or that of `anisndex.2da` for the row `0x{:4X}` of the modified animation. The rows are attack 0, damage 8, dying 10, battle cry 34, dialog and select to select 7 36, attack 4 16, attack 1 22, attack 2 24, attack 3 26. Another number answers `.None` without a draw, and so does a missing table. `draw(0, columns - 1)` picks the column.
  - INI (8993 to 9078): the base animation, only its low byte with `ONE_BYTE_ANIMID`. The keys are in the function. One of `n` values is drawn with `draw(1, n) - 1`, blanks count, and a key without a value answers `.None`.
  - The first sound of an attack never comes from the INI: `PlaySwingSound` (4958) asks `GetSoundFrom2DA(sound, Attack0)` itself, also in games with `SOUNDS_INI` and without a question for the state. So `play_swing_sounds` needs the function for the table alone, and not `creature_sound(ATTACK_SOUND)`. The section for how shows it: the row of the table is heard, and the key `att1` never.
- `play_selection_sound(mut, id, force: bool = false) needs {files}`, package (3747 to 3796): if nobody spoke, the sound of `SELECT_SOUND` from `creature_sound`, preset `EnvVoice`, on the channel of the member. Somebody outside of the party has the channel before `CHAR0`, which is `DIALOG`.
- `play_war_cry(mut, id, count: i32) needs {files}` (3798 to 3810), with the option `Attack Sounds`. Nothing calls it before WS-13 (`GSUtils.cpp:1597`). It is here because T606 names the sounds of a creature.
- `interact(mut, id, kind: i32) -> bool needs Resources`, package (`Interact`, 3516 to 3553) and `party_comment(mut, id, target: ActorId) -> u32 needs {files}`, package (`GetPartyComment` with `CheckInteract`, 3663 to 3744). The answer is one of `I_NONE` to `I_DIALOG`.
  - The field of `interact.2da` in the row of the speaker and the column of the target: with more than one letter `draw(1, (length + 1) / 2) - 1` picks the letter at twice that number, and a digit 1 to 3 behind it is the slot in bits 8 to 15.
  - A slot that is given draws nothing, and else one of 3 lines is drawn. The other one answers only to exactly `I_COMPLIMENT` or `I_INSULT`, so not if a slot was given.
  - The place behind the last letter is the end of the text, and a `*` there is no digit either. `value[x + 1] - '0'` is negative for both (3681), so the number of the line is out of range: the letter is drawn, nothing is said, nobody answers, and the result of `GetPartyComment` is still true. The port stays silent too (cases `LAST` and `BLANKS`).
  - `I_DIALOG` sets `last_talker` and reports nothing more: the action `Interact([-1])` waits for WS-13 with a `shortcut:`. The same holds for `RANDOM_BANTER_DIALOGS`, where `HandleInteractV1` (3705) makes the action.
- `start_banter` (`timer.blood:197`), now package for the tests, goes on with the loop of `Game.cpp:2579` to `2626` and returns whether somebody answered.
- `priv play_armor_sound(mut, id)`, without a capability (11843 to 11861), with `armor_sound` (11808 to 11841). Conditions in this order: the ticks of the actor are not 0, not silenced, the option for footsteps or a member of the party, not in PST, no fight. Preset `Spatial`, channel `ARMOR`.
  - `set_stance` calls it at its very end, after the draw for the kind of attack. `face` calls it only if the direction is another one.
    `face` and the step go through `World.turn` (`SetOrientation`, `Movable.cpp:95`). `move_between_areas` uses it too, because `MoveBetweenAreasCore` turns the actor after it has set the stance (`GSUtils.cpp:1431`). A stance outside of the list makes no sound (`Movable.cpp:61`).
    Each step of a walk calls it as well, because `Movable::DoStep` calls `SetOrientation` (`Movable.cpp:525`). The steps `walks` of the section have these sounds.
  - Draws: `draw(0, max)` with 6, or 8 for the code `4`; with `SOUNDS_INI` `draw(0, max - 1)`. A code of `1`, no armor, and the figures of mages draw nothing.
  - So that `set_stance` and `face` need no files, the letter of the armor (the first of the animation type) is in the new field `Figure.armor: u8 = '1'`. A text would not do: an item without letters has the code 0, which is heard as `ARM_0` with a draw, and no item has the code `1`.
    `equip` writes it before it calls `put_on`, and the branch `WORN_SLOT` of `take_off` sets it back, both only for `armor_slot()`: `GetArmorCode` reads that slot alone (11798), and rings, belts and boots are worn too. C++ reads the item in the slot, equipped or not. Actors from files get it, as they equip their things.
- `set_talking(mut, id, length: u64, now: u64)` (`SetAnimatedTalking`, 11779): for the host, when it knows the length of a sound.

**Fields.** `Sound` (`events.blood:57`) gets `folder: str = ""`, for sound sets in folders, and `speaker: Option<ActorId> = .None`: whose voice it is, so that the host can call `set_talking`. `SoundPreset` gets what is missing of `EnvVoice` and `SpatialVoice`. `Rules` gets
`verbal_numbers: Map<u64, u64>` from `vcremap.2da` (2150 to 2165), `voice_letters: [u8; 100]` (0 is none) from `csound.2da` (1817 to 1836, only without `SOUNDFOLDERS`; `*` is none and `!` takes the second letter), and `sound_files: Option<Ini>`, which `Rules` already reads at `rules.blood:269` and throws away.
All have defaults, so constructors and fixtures stay as they are.

**Who else changes.** All callers of `speak` have `{files}` already (`attack` 173, 375, 397, `damage` 373, `death` 65, 478, 482, `inventory` 1040, `party` 367, 505, `stat_changes` 326, `stats` 702, `timer` 237, 253). `cry` (`damage.blood:385`), `play_swing_sounds` and `react_to_death` need `{files}` where they do not have it yet.

**Older tests that change.** Tests of stages 5 to 7 that compare all events now also have the sounds of `creature_sound` and the armor. The test coder runs them after the stubs and lists each that changes here. A committed vector of C++ is right, so a line that a test filtered out before is compared from now on. The draws of `set_stance` do not change for actors with 0 ticks or in PST.
Result after the stubs: no older test had to change. The 312 tests of attack, combat, damage, death, fights, timer, party, locks, movement, inventory, equipment, stats, events and rest pass, and the committed sections of `world.txt` before slice 1 have no sound of an armor. "T592 comments on the area" keeps its lines, because the demo has no `interact.2da`. If one of them fails with the implementation, the committed vector decides.

**Vectors.** `[stances and sounds in demo|bg2|how|iwd2|pst]` has sounds of steps and hits, but its actors have 0 ticks, so it has no sound of armor, and no sound sets. Slice 4 reads it. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `sounds of creatures in <game>` | bg1, bg2, how, iwd2, pst | each number of the rows above and 5 others, with a table, a row of `anisndex.2da`, an INI, blanks and nothing; answer, name, draws; selections, war cries and attacks | T690 |
| `voices in <game>` | bg1, bg2, how, iwd2, pst | sets `main`, one with letters, one with numbers, one in a folder; files for all, some and no lines; `vcremap.2da`; silenced and dying; answer, sounds, messages, draws | T691 |
| `words between members in <game>` | bg1, bg2, how, pst | each letter of `interact.2da` with and without a slot, `Interact` with each kind, banters; bg1 has `RANDOM_BANTER_DIALOGS`; result, lines, draws | T692 |
| `sounds of armor in <game>` | bg2, how, iwd2, pst | armor with the letters 1 to 4 and none, figures of mages, ticks 0 and 1, option, fight, silenced; for `SetStance`, `SetOrientation` and walks; pst has no sound | T692 |
| `the start of the expansion in <game>` | bg2, iwd2 | `SetExpansion(0)` with three members, each with another armor, who turn or look there already; a slot that is not the place in the party, ticks 0, silenced, a fight; places, directions, sounds from the last member to the first, draws | T692 |

They use the words of the fights of stage 7, with more words and steps at the top of `WorldVectorsState.h` and with the files in `gemrb/tests/resources/state/`. Folders called `voices` have the sound sets. `sndchann.2da` there gives each channel its own volume, so a line shows the channel.
The vectors do not show the preset, whose voice it is, `DS_QUEUE` (the lines have ` interrupt`, which the tests take out) and whether a sound is speech (` speech ` is compared as ` sound `). The first two have a test that is read from C++ (T606), the others wait for WS-16.

#### Slice 2: modal

**`modal.blood`** (T604, T693, T694, T695)

- `set_modal(mut, id, state: Modal, force: bool = true)`, without a capability (6584 to 6641). Order: `first` becomes true if the state changes; with `.None` the effect `ModalStateCheck` and all effects of its source go; a battle song that ends with the feat Lingering Song sets `lingering_spell` and 2 rounds. A selected actor tells the end of the old state with `FT_MISC`, reports `EF_ACTION` unless both states are `.None`, and turns a repeated state off unless `force` is true. Somebody who is not selected only gets the state.
- `set_modal_spell(mut, id, state: Modal, spell: ResRef)` (6643 to 6658). An empty spell means the song of the bard for `.BattleSong`, and else that of the table.
- `update_modal_state(mut, id, time: u32) needs {files}, Effects` (8002 to 8087), once per tick. Order:
  1. Nothing if `last_applied` is `time`.
  2. The part of the round is `(time - last_applied) % adjusted_time(attack_round_size)`, without a sign.
  3. `detect` for members with `AUTOSEARCH_HIDDEN`: in each tick with the rules of the third edition, and else when the part is a multiple of the ticks per second.
  4. The end of an attack: with a target, and a `last_attack` that is not 0 and before `time - 1`, `stop_attack` if the target is gone, dead, or walks with a figure of `IE_ANI_TWO_PIECE`. `last_attack` becomes 0 in any case.
  5. Nothing more without a state and lingering rounds, or if the part is not 0.
  6. A lingering spell is applied first, and with the `aoe` of the state of NOW, which is that of `.None` after the end of a song. Then nothing more without a state.
  7. Held, confused, dead, helpless, in panic, berserk or asleep: nothing, and `last_applied` stays.
  8. `last_applied` becomes `time`. An empty spell becomes `*`. `*` is not checked and tells nothing.
  9. A check that succeeds applies the spell and tells it, for those who belong to the party in a wide sense, if the row says so for each round or if it is the first time. A check that fails tells that, and the state is `.None` without `set_modal`.
  10. `delay_party_comments`, also after a `*`.
- `priv apply_modal(mut, id, spell: ResRef) needs Effects` (8089): `aoe` 1 at the place of the actor, 2 on all within half of the visual range (`actors_near`), and else the actor.
- `priv modal_check(mut, id) -> bool needs {files}, Effects` (`ModalSpellSkillCheck`, 11052). `<= 0` is asked of numbers without a sign, so a negative skill succeeds. It stays, as the vectors have it.
- `try_to_hide(mut, id) -> bool needs {files}, Effects` (11142 to 11211), `priv stay_hidden(mut, id) -> bool needs gemrb.res.Resources, Effects` (`TryToHideIWD2`, 11214 to 11282), `priv is_watched(id) -> bool` (`SeeAnyOne`, 11110, whose only call at 11169 has both arguments true), `priv hide_failed(mut, id, reason: i32, skill, roll, difficulty) needs Effects` (11079).
  - Somebody who is seen and is no shadowdancer gets the effect of a failure, and in IWD2 its message, but goes on: C++ does not return at 11181.
  - A roll of 1 fails without the third edition. `chance` and `roll` have no sign. In IWD2 the roll and the check for the first time use `crelight.2da`, and `roll` grows by 1.
  - The light is that of the own area (D933).
- `turn_undead(mut, id, cleric: ScriptableRef, level: u32) needs {all}` (5414 to 5480). The draw for the level comes after the check of sight. The limits are the rules `TURN_PANIC_LVL_MOD` and `TURN_DEATH_LVL_MOD`. An evil cleric makes a paladin panic with the spell `panic`, and without that spell with `panic`. For undead he makes an effect that controls them, by the first of the names `ControlCreature` and `ControlUndead2` (`Actor.cpp:233` and `238`) that `effects.ids` has: the first in the games of BG and the second in IWD2. Heart of Winter has only `ControlUndead`, which C++ does not look for, and Planescape has none, so undead die there as those of the others do.
- `panic(mut, id, attacker: Option<ScriptableRef>, mode: PanicMode, tells: bool = false) needs {all}` (4067 to 4118). `settle_morale` calls it with `last.attacker` and `tells`, in the place of the shortcut and with the number of the draw as the mode.
  - A state of panic without an action, or with one of the actions 184, 85, 124 and 29, which are literal numbers as in C++ (4070), means that nothing happens. A member is no longer selected. The state is set, and `IE_CHECKFORBERSERK` of the base becomes 3 for a berserk.
  - Without an attacker who is an actor, running away becomes a random walk. The action is `RunAwayFrom` with `IWD_MAP_DIMENSIONS`, and else `RunAwayFromNoInterrupt`.
  - Without a number for the action nothing goes to the queue and the current action stays, but the state is set. `[what a panic does]` shows it for `Berserk`.
- `priv named_action(name: str, number: i32 = 0, object: Option<ObjectSelector> = .None) -> Option<Action>`: the action by its name in the new `Rules.action_names: Map<str, u16>`, from `action.ids` first and then `gemact.ids`, whose numbers win, in small letters up to the parenthesis. This way the callers of `change_base` do not need `Scripts` only for a panic. The confused run away from `Nearest` (4010). The number of this object filter comes from `object.ids` in the same way: `Rules.nearest`, read when the rules load.
- `override_actions(mut, id) -> bool needs Scripts`, package (4025 to 4065), with the charm of 3965 and the confusion of 3996. The checks are in this order: charm, berserk, confusion once per round, feeblemind. Feeblemind adds `NoAction()` and still returns false. Forced actions call `stop` first (3956).
- `idle(mut, id, busy: bool) needs {files}`, package (3847 to 3884) and `priv play_existence_sound(mut, id) needs {files}` (3886 to 3954). `busy` is whether there is an action after the scripts.
  The sound is reported with its `speaker`. The place of the listener is the middle of `world.control.viewport`, where C++ puts it (`GameControl.cpp:1756`), until WS-16 has it, and without texts of the game no sound plays from a line.
- `uses_magic_device(mut, id, item: Item, header: i32) -> bool needs {all}` (9448 to 9526). `header` is -1 or -2 for a weapon, as in `ability_number`. `use_weapon_on` (`attack.blood:437`) calls it before anything else, and a failure ends the blow there, as `UseItem` does at 9893 to 9896: the existing `charge_item`, the wait of the aura for a round, and false. Order: the roll, `ROLL14`, the message, then the damage of `level` dice of 6 without an attacker.
- Changes of existing functions: `armor_penalty(id, with_feats: bool = true)`, which hiding asks without the feats (`GetArmorSkillPenalty(0)`, from 11423); the new `choose_line(mut, id, first, count) -> u32` of `speech.blood` (`GetVerbalConstant`), taken out of `speak` for the draws of an existence sound; and `skill_of`, which gives a stat below 0 as it is, because `GetSkill` (10447) reads it without a sign and so does not raise it to 0.
- `delay_party_comments(mut)` (`Game.cpp:2539`) and `priv adjusted_time(actor: Actor, time: u32) -> u32` (11742: half with the effect of haste 0 or 1, double when slowed).

**`services.blood`:** `Effects` gets `apply_spell_at(mut world: World, spell: ResRef, area: AreaId, at: Point, caster: ActorId, level: i32)` (`ApplySpellPoint`). All layers need it: `Effects.Off`, `Equipping` (`item_spells_tests:17`), `Struck` (`fights_tests:11`), `Noted` (`game_tests:14`), `Hastened` (`equipment_tests:618`), `Recorded` (`services_tests:10`), `Undoing`, `Enchanted` and `Womanly` (`stats_tests:139`, `725`, `881`) and `Kept` (`items_tests:438`).

**Fields.** `Rules.modal_states: [ModalRule; 6]` with `ModalRule { spell: ResRef, entering: u32, leaving: u32, failed: u32, aoe: u32, repeats: bool }` from `modal.2da` (`ReadModalStates`, 1634). In PST the texts of stealth move by the character (`PersonalizePSTString`, 6570). `Actor.panic` is never set in C++ either and stays unused.

**Calls from existing code**

| Place | Call |
|---|---|
| `rest.blood` `lie_down`, `attack.blood` `reset_state`, `death.blood` `die` | `set_modal(id, .None)` in the place of the direct write. `lie_down` passes `force` false, as `Game.cpp:1919` does |
| `movement.blood`, `step`, after the check for a step of 0 and before the search for a free way | with the effect `ModalStateCheck`: `set_modal(id, .None)` (`Movable.cpp:420`) |
| `party.blood`, `consolidate_party`, for each member after his `refresh_effects` (`Game.cpp:322` to `335`) | `set_modal_spell` with the first quick spell if it is a song, and else with nothing |
| `scripting.blood`, `run_scripts`, after the checks | the counter of boredom goes to 0, only the first script without the AI of the party, then `override_actions`, whose true clears the triggers and ends (`Scriptable.cpp:328` to `345`) |
| `scripting.blood`, `run_scripts`, at the end | `idle` (`Scriptable.cpp:365`). It also runs after a script that ended |

`idle` needs `{files}`, so `update_scriptable`, `tick_scripts` and `run_scripts` need `{files}, Scripts` from now on. In the tests this reaches `LiveMap.run_frame`, `walk_until_stopped`, `Bump.walk` and `settles`, `walks`, and three tests of `scripting_tests.blood`. The 26 places with `provide { Scripts.Off }` in `movement_tests.blood` get the layer `NoFiles` of `drawn_maps_tests.blood`, which has no files.

**Older tests that change**

- `T599 the start of a panic` (`stat_changes_tests.blood`) also compares each whole line of `[what a panic does]`, with `Struck`, and no longer only whether a number was drawn.
- `T593 the counter of the combat` (`rest_tests.blood`): the area does not tick before stage 13, so the test calls `update_modal_state` for the member in each tick, and the filter `without_events(["spell "])` is gone. The lines are those of `[counters of the game]`.
- `T564 services that record` (`services_tests.blood`) also calls `apply_spell_at`.
- `movement_tests.blood` and four tests of `scripting_tests.blood` provide `NoFiles`, and `script_ticks` gets its files from the caller. Their expectations are the same.
- No test of the damage left out the panic of the morale, so none of them changes. `T583 ticks of scripts` counts random numbers, so the stand-ins of the tests have a time for their first comment, as each new actor of C++ does (`Actor.cpp:265`).
- The stand-in `searchers` of the walks (`movement_tests.blood`) stays until the tick of an actor calls `update_modal_state`.

**Vectors.** `[modal states in bg2|how|iwd2|pst]` is T604. It has no feat, no lingering, no area of effect and no light that differs. `[what a panic does]` covers the reaction to the morale. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `rounds of modal states in <game>` | bg2 (with a group of bg2ee, as only the enhanced editions have `ModalStateCheck`), how, iwd2, pst | lingering songs, each `aoe` with neighbours, `ModalStateCheck`, held and confused, haste and slow, selected or not, the same state twice with and without `force`, the end of an attack; state, spell, rounds, events, draws in each tick that changes something | T693 |
| `hiding in <game>` | bg2, how, iwd2 | light, armor, disabled button, enemies who see, hear, are blind or deaf, walking, shadowdancer, invisible before | T694 |
| `magic devices in iwd2` | iwd2 | thieves, bards, useless second classes, wands and scrolls, skills and levels; answer, texts, hit points, draws | T694 |
| `turning undead in <game>` | bg1, bg2, iwd2 | undead and paladins, good and evil clerics, seen or not, levels at both limits, with and without the spell `panic` | T694 |
| `panics in <game>` | bg2, how, iwd2 | each mode, attackers of each kind, dead, in panic with and without an action, members | T695 |
| `forced actions in <game>` | bg2, bg2ee | charms by number, berserk with and without a target, confusion over 3 rounds, feeblemind, the flags of an override; actions with objects, draws | T695 |
| `idle actors in <game>` | bg2, how, iwd2, pst | members and others, in a fight, in a cutscene, in another area, delays of -1, 0 and a number, under the fog | T695 |

The words and steps of these sections are explained in `blood/e2e/WorldVectorsState.h`, and `speech_tests.blood` has them in Blood. The tests are in `modal_tests.blood`. The numbers in `gemrb/tests/resources/state/orders/*.ids` are made up where the file says so: the engine finds actions by their names, so they only have to agree on both sides. The time of the first comment is random when a creature is made, so the cases set it with `a%comment=100`.

#### Slice 3: learning

**`learning.blood`** (T605, T696, T697)

- `teach_spell(mut, id, name: ResRef, flags: u32, books: Option<u32> = .None, level: Option<u16> = .None) -> u32 needs {all}` (`Actor::LearnSpell`, 6432 to 6503), with `LS_*` and `LSR_*` as constants. It calls the existing `learn_spell`, which is `Spellbook::LearnSpell`. The order is:
  a spell that is memorized and not cast yet (`LSR_KNOWN`, not with `LS_MEMO`; `HaveSpell`, `Spellbook.cpp:280`, so a spell that is only known is learned again), a missing file, the roll for the intelligence with `LS_STATS` above the normal difficulty and with 15 for the school of a specialist, learning, the message with `LS_LEARN` only if it worked, and the experience of `xpbonus.2da` with `LS_ADDXP` and without `LS_NOXP`, for the whole party.
- `tell_learned(mut, id, name: ResRef) needs {files}`: the message `GotAbility`, `GotSong` or `GotSpell` by the kind of the spell, with the number of its name in the token `SPECIALABILITYNAME`. `teach_spell` and `use_ability` (`levels.blood:485`, for `FA_` and `FS_`) call it, so that `apply_kit` keeps its signature. For a known song C++ says nothing.
- `disarm_trap(mut, who, id) needs {all}`, `picks_lock(...) -> bool needs {all}` and `breaks_lock` as it is: after the sound and the trigger `share_experience` with `XP_LOCKPICK`, and for a trap with `XP_DISARM` between the message and the sound. The callers are `container.blood:61`, `67` and `door.blood:213`, `219`, and the tests `container_tests:72`, `door_tests:196` to `849` and `region_tests:55`, `229`, `362`.
- `share_skill_experience(mut, id, kind: u64) needs {all}`: the experience for a lock or a trap. `Rules` gets `intelligence` from `intmod.2da` and `learning_chance(intelligence: i32) -> i32` (`GetIntelligenceBonus`, `Interface.cpp:3987`).
- `show_text_dream(mut) needs {all}` (`rest.blood:568`, `Game.cpp:1737` to `1756`): the protagonist learns `GOOD_POWER` from a reputation of 100 on, and else `BAD_POWER` (D934 without a protagonist).
- `set_feat(mut, id, feat: u32, on: bool)` and `set_feat_value(mut, id, feat: u32, value: i32, applies: bool = true) needs {all}` (10044 to 10074). `Rules` gets `feat_limits: Vec<u8>` from the second column of `featreq.2da`, which is at least 1 for a feat with a stat (1885 to 1887). Both lists have all 96 feats: those behind the last row have the default of the table, as in C++.

**`personal_stats.blood`** (T697, T698)

- `init_buttons(mut, id, class: u32, forced: bool)` (10021 to 10042, D930): the row of `qslots.2da` or of `qslot2.2da`, and else the default row (of IWD2 14, 16 and 28 in the first three, which `iwd2/Start.py:28` sets), into the new field `PersonalStats.buttons: [u8; 12]`, whose first number is 0xff if there is no row yet. `NO_ACTION` is 100. `load_character` fills the other nine from `quick.buttons` and leaves the first one at 0xff, so the next `init_buttons` makes a new row (`CREImporter.cpp:682`). No reader of saved games fills the world yet: WS-14 does it, with the first three as `GAMImporter.cpp:414` has them.
  The rows are in `Rules.button_rows` and `Rules.default_buttons`.
  `keep_in_game` calls it before the quick weapons (`SetPersistent`, 5795), `join_party` after it (`Game.cpp:440`), and the reaction to a class (`pcf_class`, 1046), forced except in IWD2.
- `check_quick_slots(mut, id) needs gemrb.res.Resources`: `check_quick_weapons` with a new name and the items (6020 to 6127). The buttons are walked from the last to the first, with those of IWD2 translated by `button_of` (`IWD2GemrbQslot`, 9173). A weapon button checks its weapon there and again below. `make_items` fills the lists of the quick items up to 5 before the first check, as `PCStatsStruct` has them: 0xffff in the first place and 0 in the others.
  An empty slot always writes the quick item and reports `EF_ACTION`, a filled one only if the slot or the ability is another one. The third and fourth weapon of those with two go away only if their button is not at its place.
- `reputation_changed`, part of `react`: `IE_REPUTATION` with another value (908), also in a first refresh, which runs all reactions, a member, and at most ten times `REPUTATION_FALL_CUT_OFF` makes a ranger or a paladin fall (`remove_ranger_hood` and `remove_paladin_hood`, `Actions.cpp:4076` to `4104`), unless `fallen.2da` has 0 for the kit. Then `update_happiness` for everybody (D935).
- `priv update_happiness(mut, id) needs {all}` (870 to 902), also for `IE_ALIGNMENT` (1445): a member in a game with `HAPPINESS` whose value from `happy.2da` changes. The line is said only with ticks above 0. At -300 he leaves the party, unless he has the effect `IgnoreReputationBreakingPoint` or is the protagonist. `set_reputation` needs no change, as it goes through `change_base`. It has a copy of the party, so a member may leave in the loop.

**Vectors.** `[learning in bg2|how|iwd2|pst]` is T605. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `learned spells in <game>` | bg2, how, iwd2 | each flag, difficulties, intelligence, specialists, kinds of spells, missing files; answer, book, experience of all, texts, draws | T696 |
| `class abilities that are told in <game>` | bg2, iwd2 | `GA_`, `FA_`, `FS_`, known and new songs, removing | T696 |
| `experience for locks and traps in <game>` | bg2, how, iwd2 | locks that open and do not, traps, members and others; order of the events | T696 |
| `dreams that teach in bg2` | bg2 | reputation 99 and 100, with and without the spells | T696 |
| `quick slots in <game>` | bg2, how, iwd2, pst | items put into and taken out of quick slots, with and without a change, 2, 3 and 4 weapons, things that are gone after a death; slots, abilities, whether `EF_ACTION` is reported (the events have no number) | T697 |
| `buttons of classes in <game>` | bg2, how, iwd2, pst | each class with and without a row, forced or not. One process for each case, as C++ keeps the last row (D930) | T697 |
| `levels of feats in iwd2` | iwd2 | values below 0 and above the limit, with and without a stat | T697 |
| `happiness in <game>` | bg2 (with a group of bg2ee, as only the enhanced editions have `IgnoreReputationBreakingPoint`), pst, which has no happiness | each step of the reputation and alignment, ticks 0 and 1, the effect, the protagonist | T698 |
| `the fallen in bg2` | bg2 | rangers, paladins, kits with a row in `fallen.2da`, at the limit and above; kit, flags, effects, texts | T698 |
| `the fallen who are raised in bg2` | bg2 | a paladin and a ranger with a reputation of 60, fallen already and not: death, resurrection and two refreshes, of which the first runs all reactions to the stats, and then a reputation of 59; stats, flags, effects, texts, draws | T698 |

`[first area with quick slots]` has its test already, T591 in `party_tests.blood`. `in_order` of "kits" is gone since stage 10, and T600 in `levels_tests.blood` compares these lines as they are.

The words and steps are explained in `blood/e2e/WorldVectorsState.h`. `learning_tests.blood` has the steps and the tests of T605, T696, D934 and the feats, `personal_stats_tests.blood` those of T697, T698, D930 and D935. The actor of IWD2 has made-up numbers of slots in all pages of his book, so the lines leave out the pages without a spell. The loop of the feats ends with the 75 rows of `featreq.2da`: behind them C++ reads the default of the table (4) as a stat and as a limit.

**Older tests that change**

- The first sentence of T600 "abilities with a name of their own" changes: the messages `GotSpell` and `GotSong` come before the two spells (`Actor.cpp:560` to `574`). `T603` in IWD2 was made without `SetDefaultActions` of `Start.py`, so the buttons were not translated and `EF_ACTION` came from the quick items (`Actor.cpp:9187`): the test has to undo that. `T587` and `T588` in `door_tests`, `container_tests` and `region_tests` provide `NoFiles` and `Struck` for `pick_door_lock`, `pick_container_lock` and `disarm_trap`, which need the files and the effects now.
- `use_abilities`, `modify_trap`, `add_experience` and `show_text_dream` are no longer private to their file, as the new tests call them.

#### Slice 4: stance

**`stance.blood`** (T606, T585 with live creatures, T586, T699)

- `update_actor(mut, id, now: u64) needs {files}, Effects` (`UpdateActorState`, 7904 to 8000). `now` is in ms, as for `update_drawing`. Order: `clear_trap` for somebody in a trap; no longer selected if he cannot be a target, but not with `IE_CASTERHOLD`; the time that is left for talking, with `update_circle`; the launch of a projectile (stage 12); then the stance and the sound of steps; at last `update_modal_state` with the time of the game, in every branch.
  - Without a part in `drawing.parts`: `end_of_stance` if `auto_switch` is set, and else the stance `AWAKE`. Nothing more but the modal state.
  - The end of the first part is asked with `end_reached`. If `end_of_stance` is true, the first part and the first shadow start again at frame 0. If it is false, `end_reached` stays, so a new number is drawn in each tick.
  - Not at the end: `play_walk_sound` with the option, in `WALKING`, and without `DF_IN_DIALOG` and `DF_FREEZE_SCRIPTS`.
- `priv end_of_stance(mut, id) -> bool` (8880 to 8908): `next_stance` of the animation first, without a draw. Then ALWAYS `draw(0, 24)`, also in stances where it does not count. 0 turns the head of an `AWAKE` actor. `READY` without any action becomes `AWAKE`, and the five stances of attacks become `figure.attack_stance`.
- `set_speed(mut, id) needs {files}` (`Actor.h:718`): `figure.walk_scale = calculate_speed(id)`, in each tick after `update_actor` and before the step (`Map.cpp:526` to `528`). Running is faster only in PST, as only `resdata.ini` has a scale for it (`RESDATA_INI`, `Actor.cpp:5360` to `5412`). In the other games it is another stance at the same speed.

**Tests with live creatures.** `drawn_maps_tests.blood` gets `LiveMap.spawn_file` `run_live_frame(mut live, now: u64) needs {files}, Effects, Scripts` and `file_map(rows, mode)`: `update_scriptable`, `update_actor`, `set_speed`, `advance_actor`, for the actors from top to bottom (`Map.cpp:526` to `540`).
It does not call `update_drawing`: `TestGameLoop::RunFrame` calls only `Map::UpdateScripts`, and the main loop draws after the scripts (`Interface.cpp:1064`, then `1071`, down to `Map.cpp:1028`). The hashes of `[walks immediate]` and `[walks queued]` prove this order without drawing.
T586 uses it, and its stand-ins go: `searchers`, the 6 and 9 numbers for loading, and the number for the sound of a step. In T585 there is a second version, with creatures from files, of the tests `DrawnMapCarriesARealActor`, `EveryDrawnSizeHasACreature`, `WalksToItsDestination`, `LeavesNoStaleFootprintWhereItStarted` and `ABumpableCrowdInAChokepointIsBumped`. Drawn maps have no sounds of steps, so these look at the speed, the selection and the modal state. The others keep `run_frame`, whose question is the path and not the creature. The order of the whole tick is stage 13.

**Vectors.** `[stances and sounds in demo|bg2|how|iwd2|pst]` is T606, `[walks immediate]` and `[walks queued]` of `world_ticks.txt` are T586. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `updates of an actor in <game>` | demo, bg2, iwd2 | 60 ticks for each stance, with and without pictures, a next stance, an action in the queue, traps, held, talking, not to be selected, in a dialog; stance, frame, end, selection, circle, events, draws | T699 |
| `speeds in <game>` | bg2, iwd2, pst | walking and running, haste, load, for 5 ticks each; speed, place and stance | T699 |

The fields `drawn`, `trap` and `talk`, the word `:Frozen=1` and the steps `updates` and `moves` are explained in `blood/e2e/WorldVectorsState.h`, and `stance_tests.blood` has them. The pictures are in `gemrb/tests/resources/state/looks/`. The clock is the stub of the vectors and goes on by 33 ms with each tick, so the lines have the time that is left for talking.

**Older tests that change**

- `run_frame` draws no number for the sound of a step any more. T585 with stand-ins passes without it.
- `fight_events_text` gives the volume 0 to a channel without a row in `sndchann.2da`, as `ReadSoundChannelsTable` (`Interface.cpp:972`) sets only the rows that are there. `[stances and sounds in demo]` has `sound FIRE 0`.

#### For all slices

**New header.** `blood/e2e/WorldVectorsState.h`, included in `WorldVectors.h` behind `WorldVectorsCombat.h`, with one function `StateVectors(file)` that `WorldVectors` calls behind `CombatVectors(file)` and before `Joined(file)`. It has the table `kinds` of `CombatVectors` (`WorldVectorsCombat.h:1612`): title, games, function. `KnownState` writes the differences behind `KnownCombat`.
Files are in a new folder `gemrb/tests/resources/state/`, with a folder in it for each other version of a table, as in `combat/`. The committed sections do not change: after each compile `git diff` of `world.txt` and `known_differences_world.txt` has only new lines at the end. The seed of a case is its number in its group, from 1.

**Traps for the generator**

- C++ keeps tables and rules in `static` variables: `reputationFallCutOff`, `turnPanicLevelMod`, `turnDeathLevelMod`, the numbers of effects, `avPrefix`, `DefaultButtons`, `VCMap`, `csound`. Another version of a table needs a process of its own (`InChild`).
- A new actor draws a number for `nextComment` (265), and loading its figure draws more. The seed is set after the actor is there.
- An actor has 0 ticks until `Update` ran. With 0 there is no sound of armor and no line about happiness.
- `area->GetActorByGlobalID` at 8023 and `GetCurrentArea()` at 11186 need an area. `core->GetGame()->GetCurrentArea()` is not the area of the actor in a drawn map, so `idle` does nothing there, and in Blood `game.current` stays unset for these worlds.
- The demo has `csound.2da` and `action.ids`, but no `interact.2da`, `happy.2da`, `crelight.2da`, `xpbonus.2da`, sound sets or spell `panic`, and its `action.ids` has no `Berserk`. `fallen.2da` is in no game of the engine. `happy.2da`, `interact.2da`, `crelight.2da`, `wwand.itm` and `wsong.spl` are in `gemrb/tests/resources/world`, `xpbonus.2da` in `tables`.
- `ForceOverrideAction` stops the program if a name is missing in `action.ids` (3959). The fixture needs `Attack`, `AttackReevaluate`, `Berserk`, `NoAction`, `RandomWalk`, `RunAwayFrom`, `RunAwayFromNoInterrupt` and the one of `gemact.ids` for the Enhanced Editions. In Blood a missing name gives no action.
- `TryUsingMagicDevice` stops the program with a skill of 0 and reads outside of a list without effects (9494, 9499). These cases go only into the Blood test (D931). So does a huge level, for which C++ overflows (9510 and 9525): the numbers wrap around, and the values of that test are read from C++.
- `GetMilliseconds` in 7920 is the stub clock of the vectors, not the real one. The field `talk` sets `lastTalkTimeCheckAt` from it.
- Where a section does not set the option `Subtitles`, lines of `VerbalConstant` give no text in the vectors, while `speak` reports a `Message`. `is_unseen_line` of `fights_tests.blood` takes it out.

**Differences.** D930 to D935, see `proposal.md`. Each that a run can show gets a section in `known_differences_world.txt` (T625): D930, D933 with an actor who hides in another area than the one on the screen, and D935. D931, D932, D934 and the rest of D933 end the program in C++, so they have a Blood test only.

**What is not tested, and why:** the texts of the log; the exact place of the listener, which is WS-16; `play_war_cry` in a script, which is WS-13; the texts of PST for each character beyond two of them, as it is one table.

**What stays a shortcut**

- Stage 12: the launch of `attack_projectile`, `UseItem` and `UseItemPoint` with a magic device, overlays, sanctuary.
- WS-12: `set_modal` ends no permanent changes of the spell that the effect of the state made (`RemoveAllEffects`), as no effect needs it yet.
- Stage 13: who calls `update_actor` and `set_speed` in the tick of an area.
- WS-13: the action of a banter with a dialog, scripts that call `set_modal`, `play_war_cry` and `turn_undead`.
- WS-15: `CommandActor`, the row of buttons on the screen, `SetSoundFolder`.
- WS-16: hit points over a head, the place of the listener, the length of sounds, the sound of a line in `dialog.tlk`, `Subtitles`, and `DS_QUEUE`: C++ lets a line wait for the one before, and here all are reported at once with their `speaker`.

**Forty rules for wrong versions.** At most 40 at the end, chosen from rules that a player notices or that change a draw:

1. `speak` renumbers the first line. 2. The search in a sound set is from the last line down. 3. The draw in a sound set is from 0 to the found line. 4. Dying is said by the silenced. 5. The column of a sound table is drawn also for `*`. 6. A missing row draws nothing. 7. `anisndex.2da` wins over the prefix.
8. A swing count of -2 repeats the common sound. 9. The slot of `interact.2da` draws no line. 10. A target answers only without a slot. 11. The armor is silent in a fight. 12. `face` in the same direction is silent. 13. The code `4` has 8 sounds.
14. The same state twice turns it off for a selected actor without `force`. 15. A lingering song has 2 rounds. 16. The lingering spell comes before the check for held actors. 17. `last_applied` stays for a held actor. 18. Haste halves the round. 19. `detect` in each tick only in the third edition. 20. A failed check ends the state. 21. The first round tells it, the others only with `repeats`.
22. A roll of 1 cannot hide. 23. Being seen does not end the try. 24. Moving is needed for the check of noise. 25. A target of `turn_undead` out of sight draws nothing. 26. `turn_undead` kills at the limit and not above it. 27. A magic device needs `level + 20`. 28. Its damage has `level` dice.
29. A panic without an attacker is a random walk. 30. A second panic does nothing. 31. Confusion forces an action once per round. 32. Feeblemind goes on with the scripts. 33. A busy member does not turn the head.
34. A specialist gets 15 and others lose 15. 35. No message if nothing was learned. 36. A lock gives experience once. 37. An empty quick slot is written always, a filled one only after a change. 38. A paladin falls at the limit itself. 39. At -300 the protagonist stays. 40. `end_of_stance` draws in every stance without a next one.

### Stage 9

Names that the slices share. Everything is `pub` in `gemrb.world`, functions are methods of `World`, `{files}` is `std.Log, gemrb.res.Resources` and `{all}` is `{files}, Effects, GuiRules`. Test coders may add names, and write them here.

**`services.blood`**: `Effects` has two new functions, which do nothing in `Effects.Off`:

- `add_equipping(mut world: World, effects: EffectList, target: ActorId)` is `AddAllEffects` within `Actor::AddEffects`. The caller refreshes the actor afterwards, also without any effect.
- `remove_equipping(mut world: World, target: ActorId, slot: i32) -> bool` is `RemoveEquippingEffects`. True makes the caller refresh the actor.

**`items.blood`** (slice 1), only questions, on `gemrb.formats.Item` where they need no world:

- `Item.weapon_ability(ranged: bool) -> Option<u64>`, `Item.equipment_ability(count: u64) -> Option<u64>`, `Item.ability_number(which: i32) -> Option<u64>` (-1 the melee one, -2 the ranged one), `Item.damage_potential(ranged: bool) -> i32` (-1 for none),
  `Item.casting_distance(which: i32) -> u32`, `Item.name_text(identified: bool) -> u32`, `Item.description_text(identified: bool) -> u32`, `Item.use_charge(mut usages: Vec<u16>, which: i32, expend: bool) -> u16`.
- `item_effects(mut, id: ActorId, name: ResRef, item: Item, which: Option<u64>, slot: i32, projectile: u32) -> EffectList needs {files}, Effects` (`GetEffectBlock`, `None` for wearing). Effects on the wearer go to `Effects.apply` at once.
- `item_projectile` gives the number, range and form that stage 12 makes a projectile of. `glow_effect(gradient) -> Option<LiveEffect>`, `damage_details(item, which) -> Vec<DamageDetail>`.
- `why_unusable(id, name: ResRef, item: Item) -> Option<u32> needs {files}` (`Unusable`, the number of the text), `check_usability` (`CheckUsability`), `disabled_text(id, name, kind) -> Option<u32>`, `proficiency(id, kind: u8) -> i32`, `stars(id, kind) -> i32`.
- `Rules.items: ItemRules` has the masks of the types (`itemtype`), multipliers and ranges of critical hits, exclusions, usability tables and lists of random treasure. `Rules.fits(kind: u32, slots: u32) -> bool` is `CheckItemType`.
- `find_item` is there already. It loses its `shortcut:`, as the option of melee projectiles comes from the rules.

**`inventory.blood`** (slice 2):

- `enum ItemPlace { Slot(u64), Worn, Backpack }` (a slot, `SLOT_AUTOEQUIP`, `SLOT_ONLYINVENTORY`), `enum AddResult { Added, Partial(InventoryItem), Refused(InventoryItem) }`. Whoever adds an item always gets back what found no room, so nothing is lost.
- `add_item(mut, id, item: InventoryItem, place: ItemPlace, kinds: u32 = 0xffffffff, ranged: bool = false) -> AddResult`, `take_item(mut, id, slot: u64, count: u32) -> Option<InventoryItem>`, `equip_item(mut, id, slot) -> bool`,
  `unequip_item(mut, id, slot, uncurse: bool) -> bool`, `equip_best_weapon(mut, id, flags: u32) -> bool`, `set_equipped(mut, id, number: i16, header: u16, without_effects: bool = false) -> bool`, `break_item(mut, id, slot)`,
  `drop_slot(mut, id, slot: Option<u64>, flags: u32, at: Point) -> bool`, `drop_items(mut, id, name, flags, at) -> bool`, `destroy_items(mut, id, name, flags, count: u32) -> u32`, `enforce_usability(mut, id)`, `check_expiry(mut, id, hour: u32)`, all `needs {all}`.
- `charge_items(mut, id, hours: u32)`, `deplete_items(mut, id, weapons: bool)`, `resolve_expiry(mut, id, hour)`, `count_items(id, name, stacks: bool, bags: bool) -> u32`, `find_stealable(mut, id) -> Option<u64>`, `why_cant_equip(id, slot, two_handed: bool, ranged: bool) -> Option<u32>`,
  `used_weapon(id, left: bool) -> (Option<InventoryItem>, i32)`, `is_dual_wielding(id) -> bool`, `equipment_exclusion(id, slot: Option<u64>) -> u32`, `equipment_list(id, first: u64, count: u64)`, `averts_critical(id) -> bool`, `cache_weapons(mut, id)` (`CacheAllWeaponInfo`), all `needs {files}`.
- `new_item(mut, name, charges: [i32; 3], expiry: u16 = 0) -> Option<InventoryItem> needs {files}` (`CreateItemCore`, with `ResolveRandomItem`).
- `is_slot_blocked(id, slot) -> bool`, `launcher(id) -> u64` and `launcher_for(id, kinds: u32) -> u64 needs {files}` (the slot of the bow, or of the fist), `copy_inventory(mut, from, to) needs {all}` (`CopyFrom`).
  `equipment_list` gives `(Vec<WornAbility>, bool)`, with `WornAbility { name, slot, number, charges }`, and the bool says that there are more. `WeaponInfo.ability: Option<u64>` is `extHeader`.
- C++ rules that the tests keep: the last slot for quivers and the last one for weapons do not count when a ranged weapon is chosen, a thrown dagger has the range of its first ability, the flag 8 drops nothing, and dropping only gold answers false.
- The piles of containers keep their functions in `container.blood`. Both use one `merge` of stacks.

**`stores.blood`** (slice 3):

- `struct Shop { store: gemrb.formats.Store, weights: Vec<i32>, purchased: Vec<u32>, triggers: Vec<Option<Trigger>>, has_triggers: bool, owner: u32 }`. The lists have one entry for each item, and a weight is -1 until it is known.
  `World.shops: Map<ResRef, Shop>` holds those that are open or changed, which is `gamedata`'s cache of stores with bags as well.
  A trigger from a file has the id 0 and the number of its text in `int0`. `supply` keeps that number too.
- `load_shop(mut, name) -> bool needs {files}`. `add_to_shop`, `remove_from_shop` and `take_from_bag` open the store themselves, and the others that take the name of a store need it open.
- `Shop.accepts(world, kind: u32, flags: u32, from_party: bool) -> u32` (`SHOP_*`), `real_stock(mut, name) -> u64` and `shop_item(mut, name, index: u64, by_trigger: bool) -> Option<u64>`, both `needs Scripts`.
  `Scripts.check` gets the one selected member, or `.Game` without one.
- `recharge(name, mut item)` and `identify(name, mut item)`, both `needs {files}`.
- `add_to_shop(mut, name, item) -> bool needs {files}, Scripts`: false without a store, and the caller keeps the item. `remove_from_shop(mut, name, item, count) -> bool needs {files}`: the count 0 takes all.
- `buy_from_shop(mut, id, name, index, count, steal: bool) -> Option<AddResult> needs {all}`: `.None` if there is nothing to buy. An entry whose last piece was bought is gone, otherwise `purchased[index]` says how many are left.
  The caller limits the count, as C++ gives one piece more than the stock if more are asked for.
- `count_in_bag(bag, name) -> u32` and `bag_has(bag, name) -> bool` do not keep a bag that is not open. `take_from_bag(mut, bag, name, count) -> Option<InventoryItem> needs {files}`.

**Equipment in the world** (slice 4):

- `World.read_item(mut, data, hour) -> Option<InventoryItem> needs {files}` is `ReadItem` with `ResolveRandomItem`; `.None` if nothing comes of it. Creatures and containers of areas load their items with it.
  `World.load_treasure(mut, nightmare: bool) needs {files}` is `ReadRandomItems`; `ItemRules.load` takes the usual tables.
- `leave_party(mut, id, return_critical: bool = false)`: the first member gets the critical items in games with SELLABLE_CRITS_NO_CONV. `refresh_actor(mut, id, hours)` is `Actor::Rest`, and charges items.
- Fields of treasure tables are cut to 8 characters: `WSCROLL*10` is `WSCROLL` and keeps its charges. `*` is gold with the number 0. `UP` in a row of an unknown tier draws again from the same row.
  A container is weighed after each item, so only the last one stays marked as new.
- `respawn_nameless` calls `Effects.remove_equipping(id, -1)` if the area changes.
- D895: a missing row, a list that does not exist, or a stack of 0, gives no item. D896: the fists fight. D897: only critical items go to the first member, and nothing happens if nobody is left. D898: the hand counts as empty.

**Boundaries of the stage**

- `UseItem` and `UseItemPoint` always make a projectile, so they are stage 12 (`item_use.blood`). Stage 9 has everything they ask before: `charge_item(mut, id, slot, which: i32, silent: bool, expend: bool) needs {all}`, `item_projectile`, `slot_item(id, which, header) -> Option<SlotItem>`.
- `TryUsingMagicDevice`, `RequiresUMD` and quick items are stage 8. `MoveItemCore` is here for `leave_party`. The other script actions with items are WS-13.
- D836: the item that cannot be worn goes to the backpack, or else to the ground.
- `Effect.normalize` gives effects of version 1 no place and no source (-1,-1), and creatures use it as well. Who reads EFF files or the effects of area traps later has to call it.
  Actors hold the changed effects, so WS-14 has to turn the save flags back when it saves, as `PutEffectV2` does.

### Stage 11, scripted animations

The tests in `blood/world/scripted_animation_tests.blood` (T615) compile only with these names and those of the earlier stages.
Everything is `pub` in `gemrb.world`, and `needs {files}` stands for `needs { std.Log, gemrb.res.Resources }`. `ColorMod` and `changed_palette` come from `colors.blood` of the character animations.

**`scripted_animation.blood`**

- `ScriptedAnimation` is a `ScriptedAnimation` of C++, with its pictures in 3 phases times 16 directions. The fields that the tests use:
  `name: ResRef` (what was asked for), `image: ResRef` (the BAM file), `palette: Option<Palette>`, `sounds: [ResRef; 3]`, `tint: Color`, `fade: i32`, `transparency: u32`, `sequence_flags: u32`, `position: Point`,
  `x_offset`, `y_offset`, `z_offset: i32`, `light: Option<CellLight>` (from the first shown step on), `frame_rate: u32`, `orientations: u32`, `orientation: Orientation`, `orientation_flags: u32`,
  `duration: u32` (0xffffffff has no end), `delay: u32`, `phase: i32`, `sound_phase: i32`, `twin: Vec<ScriptedAnimation>` (none or one, since `Box` cannot be changed in place), `active: bool`, `effect_owned: bool`, `just_created: bool`.
  A test clones one.
- `CellLight { size: Size, intensity: u8 }`, `Copy`, `Eq` and `Show`.
- `World.load_scripted_animation(mut, name: ResRef, pair: bool) -> Option<ScriptedAnimation> needs {files}` is `GetScriptedAnimation`: a VVC file, or else a BAM file. `.None` without a file, with an empty name and with a damaged BAM file.
  `World.read_vvc(mut, reader: Reader) -> ScriptedAnimation needs {files}`, `World.animate_bam(mut, name: ResRef, bam: Bam, cycles: BamCycles) -> ScriptedAnimation needs {files}` with `BamCycles { All, Second, Pair }`, the 0, 1 and 2 of `gettwin`.
- `update(mut, orientation: Orientation, clock: CellClock, mut sounds: PlayingSounds, mut events: Vec<WorldEvent>) -> bool needs { std.Log }` is `UpdateDrawingState`, true at the end.
  `CellClock { now: u64, time: u32, frozen: bool = false, time_stopped: bool = false }`, `Copy`: the time in ms, the game time, `IsFreezed` and `IsTimestopActive`.
- `set_phase(mut, phase: i32, mut events)`, `stop_sound(mut, mut events)`. `stop_sound` is also the destructor of C++: who drops an animation calls it, or its sound goes on.
- `set_sound(mut, phase: i32, sound: ResRef)` (not for the twin, and other phases do nothing), `play_once(mut)`, `set_delay(mut, u32)`, `set_default_duration(mut, u32)`, `set_orientation(mut, Orientation)`, `set_blend(mut)`,
  `set_position(mut, Point)`, `set_effect_owned(mut, bool)`, `set_fade(mut, initial: u8, speed: i32)`, `detach_twin(mut) -> Option<ScriptedAnimation>`.
- `set_full_palette(mut, name: ResRef) needs {files}`, `set_numbered_palette(mut, number: i32) needs {files}`, `set_gradient(mut, colors: [Color], translucent_shadows: bool, start: u64 = 4)` (at least 12 colors, of `pal16`),
  `alter_palette(mut, change: ColorMod, translucent_shadows: bool)`.
- `current_frame() -> u64` and `sequence_duration(multiplier: u32) -> u32` are those of the hold phase in the direction 0, whatever it shows. `shown() -> Option<view Animation>` is the picture of the phase and direction now.
- `place(height: i32) -> Point` in the area, `drawing_region() -> Region`, and
  `draw(viewport: Region, tint: Color, height: i32, flags: u32) -> Vec<CellPart>`, those of the twin first. `flags` has the values of `BlitFlags` in `gemrb.host`, on which this package does not depend.
  `CellPart { picture: CellPicture, image: ResRef, palette: Option<Palette>, place: Point, flags: u32, tint: Color }`, `CellPicture { Frame(gemrb.image.Frame), Light(CellLight) }`. A light has no palette.
- Constants. `i32`: `P_NOTINITED` -1, `P_ONSET` 0, `P_HOLD` 1, `P_RELEASE` 2. `u32`, of `transparency`: `IE_VVC_TRANSPARENT` 2, `IE_VVC_BLENDED` 8, `IE_VVC_MIRRORX` 0x10, `IE_VVC_MIRRORY` 0x20, `IE_VVC_NOCOVER_2` 0x400,
  `IE_VVC_NO_TIMESTOP` 0x800, `IE_VVC_NO_SEPIA` 0x1000, `IE_VVC_TINT` 0x30000, `IE_VVC_GREYSCALE` 0x80000, `IE_VVC_SEPIA` 0x2000000. Of `sequence_flags`: `IE_VVC_LOOP` 1, `IE_VVC_LIGHTSPOT` 2, `IE_VVC_HEIGHT` 4, `IE_VVC_BAM` 8,
  `IE_VVC_NOCOVER` 0x40. The name `FOREVER` is taken by a test.

Oddities of C++ that stay:

- The bits 0x10000 and 0x20000 of `transparency` mean a tint, and they also mirror the frames of a VVC file when it is loaded. The bits that mean mirroring do so only when it is drawn, by the direction, so `drawing_region` does not know of it.
- `set_fade` sets the bit 0x1000, which is the color modulation of `BlitFlags` but here means no sepia. So a fade changes the alpha of `tint` and ends the animation, but is never seen: a tint takes its alpha from the parameter.
- With 5 or 9 directions, a VVC file takes the cycle by the direction alone and ignores the numbers of its phases. It is not mirrored for the other half, unlike a BAM file.
- A cycle without frames is one that is missing. The first empty cycle of a BAM file ends the count. A missing frame ends the phase, also in a loop.
- Each existing cycle draws a random number when it is loaded, 16 for each phase of a VVC file, and starts at frame 0 anyway. A cycle with one frame draws none.
- The first `update` never shows anything, even without a delay. The delay goes on while the game is frozen, the frames do not. When a spell stops the time, the frames of that time are skipped afterwards.
- `duration` is a length until the first shown step, which adds the game time, also to the one of `set_default_duration`.
- The place of a sound ignores `z_offset`. The first step in which a sound plays always moves it.
- "Translucent Shadows" counts from the first VVC file on whose picture exists. It is a static variable in C++, here `World.translucent_shadows`. The vectors have it on.
- The second part of a pair starts only through its parent. A twin that has ended does not end the parent.

Differences from C++:

- D870: a palette from a file is shared by all who use it, so `AlterPalette` and `SetPalette` change it for the others too, and twice for a pair. Here each animation has its own. No code calls them after `SetFullPalette` today.
- D871: `Draw` and `DrawingRegion` read outside of the table in the phase -1 or 3, which a twin reaches when it ends first. Here there is no picture then, only the light and the point.
- D872: `SetPalette` and `AlterPalette` crash for a picture without a palette (BAM V2). Here nothing changes.
- D873: a frame that is missing crashes `Draw`. Here it has no part.
- D874: a VVC file that is cut off gives undefined values. Here it is refused like one with a wrong signature. Offsets and sizes of the light near the ends of `i32` are limited, where C++ overflows. C++ counts very negative numbers of phases up one by one, here the result is computed.
- D958: `BMPImporter` reads 256 colors for 8 bits and ignores that the file ends before, so the others are memory that nobody wrote. Here they are opaque black. A generator that uses a palette of a BMP needs a file with all colors.

**Changes in files of earlier stages**

- `events.blood`: `Sound` gets `loops: bool = false` and `number: u32 = 0`, and `WorldEvent` gets `ChangeSound(SoundChange)`. `SoundChange { number: u32, order: SoundOrder }`, `SoundOrder { Move(Point), EndLoop, Stop }`, both `Copy`, `Eq` and `Show`.
  `PlayingSounds { last: u32 = 0, playing: Vec<u32> = [] }` stands for the handles: a sound that may change later gets the next number, and the host (WS-13) keeps the numbers of those that play in `playing`.
  Without a host nothing plays, as in the vectors, where each step goes on to the next sound.
- `world.blood`: `World.sounds: PlayingSounds`, `World.translucent_shadows: bool = false`.

**For stage 12 and later**

- `DrawnObject.Scripted` needs `place(0)` and `drawing_region()` for the walls. An area keeps its animations sorted by `position.y`, a new one before those with the same or a higher one, and calls `update` with their own direction.
- `VEFObject` (`.vef` files and their 2DA form) is in none of the tables of this design. `Map.vvcCells` and projectiles hold them, not `ScriptedAnimation`.
- `PolymorphCache` gets no struct here. Only `fx_polymorph` uses it (WS-12), which can declare the small one it needs beside itself.

### Stage 11, characters

The tests in `blood/world/avatars_tests.blood`, `character_animation_tests.blood` and `colors_tests.blood` (T612 to T614) compile only with these names and those of the earlier stages.
Everything is `pub` in `gemrb.world`, and `needs {files}` stands for `needs { std.Log, gemrb.res.Resources }`. The drawn actors (T650 to T652) use the same names and have a section of their own.

**`avatars.blood`**

- `Avatar`, `Copy`, is a row of avatars.2da (`AvatarStruct`): `id: u32`, `prefixes: [ResRef; 4]`, `kind: u8` (the `IE_ANI_*` of CharAnimations.h), `circle_size: u8`, `size: u8` (a letter, 0 for `*`), `palette: ResRef`, `blood_color: i8`, `flags: u32`,
  `walk_scale: u32`, `run_scale: u32`, `bestiary: i32`, `walk_sound: ResRef`, `walk_sound_count: u8`, `stances: [u8; 19]`, `shadow: ResRef`. All but the first two have the defaults of C++: 0, empty names, -1 for `bestiary`, and each stance for itself.
- `load_avatars(mut tables: Tables, resdata: Option<Ini>) -> Vec<Avatar> needs {files}` reads avatars.2da and, if they exist, bloodclr.2da, walksnd.2da, stances.2da, shadows.2da, wingbuff.2da and the sections of `resdata`. The result is sorted by `id`.
- `Rules.avatar(rules, animation: u32) -> Option<Avatar>` is the lookup in the constructor of `CharAnimations`: the last row whose number is not above `animation`.

**`colors.blood`**

- `ColorChange { None, Add, Tint, Brighten }`, `Copy`, `Eq` and `Show`, and `ColorMod`, `Copy`, are `RGBModifier`: `kind: ColorChange = .None`, `color: Color` (no default), `speed: i32 = 0`, `phase: i32 = 0`, `locked: bool = false`.
- `Gradients { short: Vec<Vec<Color>> = [], long: Vec<Vec<Color>> = [] }` holds the rows of 16 and of 32 colors. `Gradients.load() needs {files}` takes them from the images `Palette16` and `Palette32` of gemrb.ini.
  `gradient(rows: [Vec<Color>], index: u8) -> view Vec<Color>` is `GetPalette16` and `GetPalette32`.
- `doll_palette(gradients: Gradients, colors: [u32; 7], part: u32) -> Palette` is `SetupPaperdollColours`. Without gradients all colors are clear.
- `changed_palette(palette: Palette, change: ColorMod) -> Palette` is `SetupGlobalRGBModification`. `changed_parts(palette: Palette, changes: [ColorMod]) -> Palette` is `SetupRGBModification`, with the 8 changes of one part.

**`character_animation.blood`**

- `AnimationFiles` has a default for each field, `gradients: Gradients` is `pub`, and it keeps the files that were read. `AnimationFiles.load(mut tables: Tables) -> AnimationFiles needs {files}` reads the gradients and animfps.2da.
  `bam(mut, name: ResRef, silent: bool = true) -> Option<view Bam> needs {files}`.
- `CharacterPart { file: ResRef, cycle: u8, animation: gemrb.image.Animation }`.
- `MissingStance` is the failure of a stance that the kind does not have.
- `CharacterAnimation` is `CharAnimations`. The fields that the tests use: `avatar: Avatar`, `stance: u8`, `next_stance: u8`, `auto_switch: bool`, `sets: Vec<Vec<Option<CharacterPart>>>`, `palettes: Vec<Option<Palette>>` and `changed_palettes: Vec<Option<Palette>>`
  (`PartPalettes` and `ModPartPalettes`: 0 to 4 body, 5 weapon, 6 second hand, 7 helmet), `changed: [bool; 8]`, `change_of_all: ColorMod`, `changes: [ColorMod; 64]`, `last_change: u64`, `locked: bool`.
  For drawing there is also `shadow_palette: Option<Palette>`.
- `CharacterAnimation.new(rules: Rules, id: u32, armor: u8) -> Option<CharacterAnimation> needs { std.Log }`. `.None` and an error in the log if no row fits.
- `set_armor(mut, armor: u8)`, `set_ranged_type(mut, kind: u8)`, `set_weapon_type(mut, kind: u8) needs { gemrb.res.Resources }`, `set_weapon(mut, name: str)`, `set_offhand(mut, name: str)`, `set_helmet(mut, name: str)`.
- `animation(mut, stance: u8, orientation: Orientation, mut files: AnimationFiles, mut rng: Rng) -> Option<u64> needs {files} fails { MissingStance }` is `GetAnimation`. The answer is a position in `sets`, whose parts are `.None` without a file.
  `shadow(mut, stance, orientation, mut files, mut rng) -> Option<u64> needs {files}` is `GetShadowAnimation`, with the picture in the first of its parts. A position holds until the first `animation` after one of the `set_*` functions above changed the files.
- `part_count() -> u64` is `GetTotalPartCount`. `order(orientation: Orientation) -> Vec<u64>` is `GetZOrder`, empty if the parts are drawn as they come. `part_palette(part: u64) -> Option<view Palette>` is `GetPartPalette`.
- `set_colors(mut, colors: [u32; 7], mut files) needs {files}`, `lock_palette(mut, colors: [u32; 7], mut files, mut rng) needs {files}`, `end_color_changes(mut)` (`CheckColorMod`), `pulse(mut, now: u64, mut files) needs {files}` (`PulseRGBModifiers`, in ms).
- `change_color(mut, place: u32, kind: ColorChange, speed: i32, color: Color, phase: i32)` is `Actor::SetColorMod`.

The tests take the numbers of the stances from the constants of `movement.blood` and need these new ones, all `u8`: `DAMAGED` 4, `SHOOTING` 8, `HIDING` 15 and `PST_STARTING` 18, and `WALKING`, which exists already. `CASTING`, `EMERGING` and `SITTING_UP` are new too.
Constants of `character_animation.blood` that the drawn actors use: `KIND_ONE_FILE`, `KIND_TWO_PIECE`, `KIND_TWENTY_TWO`.

Oddities of C++ that stay:

- Rows of avatars.2da with the same number, which `how` has, keep the order of the file, and the last one is found. Tables that name a number (stances, shadows, wingbuff) change only the first one, and tables with ranges change all. The sort has to be stable.
- The sections of resdata.ini count the rows of the file, not the sorted ones.
- A file that is found draws a random number when its cycle has more than one frame, and starts at frame 0 anyway. So every new picture draws, one that is known does not.
  The generator of the vectors loads the game first, which takes one number. The test of T613 takes it before the first avatar.
- Turning the head draws a number for the choice between two cycles (kind 0) or two files (PST). PST draws it for every picture, also when there is no choice.
- Two weapons of a kind 6 whose file for the slash is missing count as one hand. Only that file is asked for.
- The first four colors and the eight from 0xa8 on do not change with the changes of a part. A change of all colors leaves only the first two.
- Brightening in pulses adds the old red where it multiplies the old green and blue.
- The phase 0 locks a change of all colors. For one part it sets no lock, but it passes one, and it makes `end_color_changes` end the change.
- A new stance takes the palette of the picture that it shows (some giants), except for ankhegs. Equipment keeps the palette of its first picture until it changes.
- `lock_palette` does nothing for PST. With a lock, colors still come through. Changes do not, except for avatars whose palette comes from a file.

Differences from C++:

- D860: a stance that the kind of animation lacks, a stance above 18 and an unknown kind end the program. Here `animation` fails with `MissingStance`, the shadow is missing, and the animation can go on with other stances.
- D861: equipment in true color (BAM V2) has no palette, which crashes C++. Here it is drawn without one.
- D862: without avatars.2da the program ends. Here there is an error in the log, and no avatars.
- D863: a body or equipment whose first picture is missing crashes `GetAnimation`. Here the part has no picture.
- D867: "ready" that `stances.2da` maps to turning the head never ends or crashes for PST without these files. Here it takes the file for "ready".
- D868: an armor above 3 counts as 3, and a weapon type above 2 (except 100) changes nothing. C++ reads outside of its tables. The vectors show the armor only.
- D869: a kind of four parts with a name of 8 letters has its digit written behind the end of the name. Here the digit is dropped.
- D832 and D835 are settled here: a body in true color is mirrored like the others, and a number below the first row has no avatar.

**Changes in files of earlier stages**

- `rules.blood`: `Rules.avatars: Vec<Avatar> = []`. `Rules.load` fills it with `load_avatars`, and reads resdata.ini only with `GFFlags.RESDATA_INI`.
- `gemrb.formats`, `table.blood`: `Table.row_uint(table, row: u64) -> u32`, the name of a row as a number, 0 for other text, beside `Table.uint`.

**Time of the tests**

The tests "T613 files of all animations of <game>" have `@tag("slow")`: all eight take 16 s, but one of them takes 50 s with `--guard`, more than half of it for the texts that the test builds. See `blood/AGENTS.md`.

### Stage 11, drawn actors

The tests in `blood/world/actor_drawing_tests.blood` (T650 to T652) compile only with these names, those of the characters and of the scripted animations, and those of the earlier stages.
Everything is `pub` in `gemrb.world` unless it says "package", and `needs {files}` stands for `needs { std.Log, gemrb.res.Resources }`.

**`actor_drawing.blood`**

- `ActorDrawing`, the field `drawing` of `Actor`: `animation: Option<CharacterAnimation>`, `scripted: Vec<ScriptedAnimation>` (sorted by `y_offset`), `parts: Vec<StancePart>` and `shadow: Vec<StancePart>` (`currentStance`, from behind to the front),
  `body: Region` (the box without mirror images, blur and scripted animations). `figure.bounds` is the whole box, `drawingRegion` of C++.
- `StancePart { set: u64, part: u64, palette: Option<Palette> }` is a place in `CharacterAnimation.sets`. `parts[0]` leads the others: stages 7 and 8 ask it whether the stance has ended.
- `Actor.add_scripted_animation(mut, move cell: ScriptedAnimation)` is `AddVVCell`: at the place of the actor, after those with the same `y_offset`.
- `World.update_drawing(mut, id: ActorId, now: u64, mut files: AnimationFiles) -> bool needs {files}` is `UpdateDrawingState`: the scripted animations, `AdvanceAnimations`, and the boxes. False without pictures, and then the boxes stay.
- `World.draw_actor(id: ActorId, viewport: Region, base_tint: Color, tint: Color, flags: u32) -> Vec<ActorPart>` is `Draw`. `base_tint` is the light at the place, `tint` has the global tint too, and `flags` has the values of `BlitFlags`.
  `ActorPart { Picture(CellPart), Circle(Point), Reticle(Point) }`. All places are relative to the viewport. The circle takes its size and color from `motion`.
- `World.shows_circle(id: ActorId) -> bool`, `World.shows_reticle(id: ActorId) -> bool`, `World.has_body_heat(id: ActorId) -> bool`: `ShouldDrawCircle`, `ShouldDrawReticle`, `HasBodyHeat`.
- `World.update_circle(mut, id: ActorId)` is `SetCircleSize`. It sets `circle_size`, `circle_factor`, `selected_color` and `hovered_color` of `motion`, and needs only the avatar. The colors are RGBA. The number of the circle's picture follows from the color (WS-16).
- `World.play_walk_sound(mut, id: ActorId, now: u64) needs {files}` is `PlayWalkSound`. It reports a `Sound` with `actor`.
- `paper_doll(name: ResRef, colors: Option<[u32; 7]>, part: u32, translucent_shadows: bool, mut files: AnimationFiles) -> Option<PaperDoll> needs {files}` is `GetPaperdollImage`, with `PaperDoll { first: Sprite, second: Sprite }`. `part` is that of `doll_palette`.
- Package: `Actor.is_underground() -> bool`, and `World.hide_or_emerge(mut, id: ActorId, emerge: bool)`, which is `HandleAnkhegStance`.
- `SetColorMod` of an actor is `CharacterAnimation.change_color`. T650 tests it.

Order of the parts: scripted animations with `y_offset` below 0, the circle or the reticle, mirror images behind, blur behind (directions 12 to 3), shadow, body, blur in front (directions 4 to 11), mirror images in front, the other scripted animations.

Oddities of C++ that stay:

- `draw_actor` without pictures of the stance still gives the circle and the scripted animations behind the actor, not those in front. In the game this does not happen, see "For later stages".
- The spell trap and the bounce overlays (rows 2 and 24 of overlay.2da) stand still with `IE_DISABLEOVERLAY`, and are drawn and in the box all the same.
- An overlay that belongs under the actor has a `z_offset` of -1, but the order is by `y_offset`. So it is drawn in front.
- `IE_TRANSLUCENT` counts by its lowest byte: 256 is opaque. Blur replaces it with 160, and an invisible actor who is not on the side of the party with 255.
- The ground lifts the body and its copies, not the circle and the scripted animations.
- Infravision tints the body and the copies in front of it, not those behind it.
- The reticle does not ask for the size of the circle, and the target of the dialog has one after the dialog too, until there is another target.
- A target of the dialog has a circle in a cutscene, but not below the ground.
- One draw for the sound of a step comes before it is known whether there is a sound. A name of 8 letters gets no suffix.
- Those who hold still for a while skip frames afterwards, since `LastFrame` changes the start of the animation.
- `ClearPath` lets an ankheg emerge only with `reset_destination`, and only from a path that is not empty. A longer path does not make it hide again.

Differences from C++:

- D864: more than 8 mirror images read outside of a table. Here there are at most 8.
- D865: a paper doll without two different frames, or in true color (BAM V2), crashes C++. Here there is none without two frames, and none in true color with colors.
- D866: an actor without an animation crashes `HandleAnkhegStance`, `ShouldDrawCircle`, `HasBodyHeat` and `IsInvisibleTo`. Here he does not go below the ground, and is warm.

**Changes in files of earlier stages**

- `actor.blood`: `Actor` gets `drawing: ActorDrawing = ActorDrawing {}`.
- `world.blood`: `Control` gets `dialog_target: u32 = 0`, the `targetID` of the dialog. WS-16 sets it.
- `events.blood`: `Sound` gets `actor: Option<ActorId> = .None`, for the sounds of steps.
- `movement.blood`: `clear_path` with `reset_destination` calls `hide_or_emerge(id, true)` before the path goes. `accept_walk` for a new walk, and the answer to `RunAway`, call `hide_or_emerge(id, false)` after the path has come.
- `area_queries.blood`: `is_hidden_from` hides an actor below the ground from everybody, after the exceptions of `RULES_3ED`.
- `draw_list_tests.blood`: T581 now has the animations of its actors, and compares the walls around actors too. No line of its vectors is cut any more.

**For later stages**

- Stage 6 creates `drawing.animation` in `SetAnimationID`, where it also clears `parts` and `shadow`, and calls `update_circle`.
- C++ also clears `currentStance` in `SetUsedShield`, `SetUsedHelmet`, `UnEquipItem` and for a change of armor in `EquipItem` (stage 9), but not in `pcf_armorlevel` (6), which keeps the old pictures until the next update.
  Without `parts`, `UpdateActorState` (8) sets the stance awake or goes on to the next one. `SetUsedWeapon` calls `AdvanceAnimations` at once, so stage 9 makes `advance_stance` visible in the package.
- An actor is drawn only if its last `update_drawing` was true, as `Map::DrawMap` does. Who draws keeps that answer.
- `CharacterAnimation` has a copy of the colors where C++ has a pointer to the stats, so whoever changes a color stat calls `set_colors` (6).
- Stage 8 calls `play_walk_sound` from the updates of actors: with the option "Footsteps", in the stance `WALKING`, and outside of dialogs and pauses.
- WS-13 and WS-16: the caller of `draw_actor` gives the stencil for walls, the gray of a stopped time and the tints. Who plays a `Sound` with an `actor` sets `timers.next_walk_sound` of that actor to its end.
- `AnimationFiles` is a parameter. It belongs next to the world in whoever owns the pictures.
- `is_hidden_from` has only the flags that the drawing and the lookups use. Attacks and spells also ask for `STATE_INVIS2` (flags 3 and 7 of `IsInvisibleTo`): stages 7 and 12 add them. The lines of T651 show the order of the checks, not this state.
- The missing stance of `AddPSTSuffix` has no debug message here.
- `area_animation.blood` of stage 3 takes the rate of an animation from animfps.2da now, as C++. Before, it always had the default.

### Stage 10

Two slices, whose tests are written at the same time: **books** (`spellbook.blood`, T610, T670, T671) and **spells** (`spells.blood`, T611, T672, T673).
The C++ generators are `blood/e2e/WorldVectorsBooks.h` and `blood/e2e/WorldVectorsSpells.h`, included by `WorldVectors.h` like those of stages 5 and 6.

**Fixed before the tests**

- `spells.blood` has `struct LoadedSpell { name: ResRef, data: gemrb.formats.Spell, casting_sound: i32 }` and `World.spell(mut, name: ResRef) -> Option<view LoadedSpell> needs {files}`. The spell is normalized, and kept in
  `World.spells`, as `gamedata->GetSpell` does. A view ends with the next call, as with `Tables.load`. A file that is missing or broken gives `.None`.
- `spells.blood` has `World.book_of_spell(mut, name: ResRef, level: u16, classes: u32, kit: u32) -> (u64, u16) needs {files}`: `CREImporter::FindSpellType`, the book and the level in it.
- A book, a level and a place in it replace the pointers of C++ to known and memorized spells.
- The list for the action bar is made when it is asked for. Only a list of chosen spells (`SetCustomSpellInfo`) is kept, until the book changes.
- `spellbook.blood` takes over what stages 5 and 6 wrote for their needs: `World.learn` and `forget_spell` in `levels.blood`, `Spellbook.charge` in `rest.blood`, `ClearBonus` and the bonus slots in `stats.blood`. They call the new functions.
- `RA_` in the class tables removes spells by their number.
- `EffectList.remove_equipping` stays without the book. A function of the world calls it and takes away the memorized spells (`RemoveBonusMemorizations`), and `spawns.blood` uses that one.

**`spells.blood`**

All `World` functions with a name need `{files}`. A `view` of `World.spell` borrows the whole world, so take what is needed from it first.

| Function | C++ |
|---|---|
| `World.spell(mut, name) -> Option<view LoadedSpell>` | `GameData::GetSpell` and what `SPLImporter` adds |
| `LoadedSpell.ability_index(level: i32) -> Option<u64>`, `LoadedSpell.ability(index: u64) -> Option<view SpellAbility>` | `GetHeaderIndexFromLevel`, `GetExtHeader` |
| `World.spell_effects(mut, name, ability: Option<u64>, level: i32, caster: Option<ScriptableRef>, at: Point, projectile: u32) -> SpellEffects` | `GetEffectBlock`; `.None` is -1, the effects of the spell itself |
| `World.is_damage_spell(mut, name) -> bool`, `World.is_taming_spell(mut, name) -> bool` | `ContainsDamageOpcode`, `ContainsTamingOpcode` |
| `World.visual_range(who: ScriptableRef) -> u32`, `World.casting_distance(mut, name, caster: ScriptableRef) -> u32` | `GetVisualRange`, `GetCastingDistance` |
| `World.base_caster_level(actor, kind: u16, strict: bool) -> i32`, `World.any_caster_level(actor) -> i32` | `GetBaseCasterLevel`, `GetAnyActiveCasterLevel` |
| `World.caster_level(mut, id, kind: u16) -> i32` | `GetCasterLevel` with `GetWildMod` and `CastingLevelBonus` |
| `World.casting_time(mut, name, caster: ScriptableRef, level: i32) -> u32` | the time in `SpellCast` for this level. It never rolls: `SpellCast` asks `World.caster_level` once and uses that level for the time and the effects of the spell itself |
| `World.casting_glow(mut, name, caster: ActorId, ticks: u32, sex: u32) -> Option<LiveEffect>` | `AddCastingGlow`; the sound is an event |
| `World.check_special_spell(mut, name, id) -> i32`, `World.is_silenced(actor) -> bool` | `CheckSpecialSpell`, `CheckSilenced` |
| `World.book_of_spell(mut, name, level: u16, classes: u32, kit: u32) -> (u64, u16)` | `FindSpellType` |

- `SpellEffects { projectile: EffectList, caster: EffectList }`: C++ applies the second list in `GetEffectBlock`. Here the caller hands it to `Effects.apply`. It is empty without a caster.
- `Sound` has a new field `facing: Option<Orientation>`. The glow is a `.SpatialVoice` on the channel CASTING at the place of the caster, with his direction (`PlayDirectional`). WS-13 plays it with `Settings.for_casting`.
- `World.spell` sets what the importer of C++ sets and `Spell.normalize` does not: the target of `splspec.2da` (64 gives 3, 32 gives 4), and for each effect the name of the spell, `source_type` 2 and both types.
  An effect from a file has no place, which C++ prints as -1,-1. An effect for the caster has the place that was asked for.
- D956: `SpellDurationModifier` with parameter 2 of 2 counts for songs (kind 5). `GetEffectBlock` compares the kind with the number of a book, so in C++ it counts for psionic spells (kind 3).
- D951: `ability_index` counts a level below 0 as 0. It is `.None` only for a spell without abilities, whose cast takes no time.
- D957: a school whose stat in `splfocus.2da` is 0 or above 255 has no bonus. C++ reads such a stat behind the end of the list.
- C++ keeps these oddities, and so do the tests:
  - A wild mage rolls when his level is asked for, also for a distance, and also with the rules of IWD2. While the modifier is not 0, the next questions leave it out. So `SpellCast` must not ask twice, and level 0 is an answer like any other.
  - Nobody hears the voice of a cast of up to 1 tick, and BG2 has only the background sound up to 3 ticks.
- The token LEVELDIF goes with the message. C++ sets it also without one.

**For T619 (stage 12)**

- C++ asks for the level of a wild mage more than once for each cast. `SpellCast` asks at the start and sets the modifier back to 0 at its end (`Scriptable.cpp:1402`), and `CastSpellEnd` and `CastSpellPointEnd` ask again for the projectile if no level was given (`:956`, `:1036`).
  So the projectile can have another level than the time and the effects of the spell itself, and there is one more random draw. Stage 12 corrects this: there is one roll for each cast (D994).

- The text `pro -` in the lines of `[spells in ...]` is fixed in the test, as C++ finds no file for these projectiles. `[other casts]` compares the numbers of the projectiles.
- The lines `time` of `[spells in ...]` are compared completely, but `draws 176` (11 for each of 16 casts) and `flags 8` (EF_ACTION) are fixed texts in the test, as they belong to the cast.
- A cast sets `wild_magic_modifier` back to 0. A caster with `IE_AVATARREMOVAL` has no glow, and the sex of an illusion is that of its master (`GetCGGender`).
- The projectile takes `SpellEffects.projectile`, its range is `casting_distance`, and its form that of the ability.

**`spellbook.blood`**

A `kind` is the number of a book. `Option` arguments are filters, and `.None` means all. No function crashes for a book, level or index that is not there. {files} is `std.Log, gemrb.res.Resources`.

- `struct BookRules { count: u64, innate: u64 }` (Copy) from `Rules.books()`: `NUM_BOOK_TYPES` and the book that memorizes without a limit. It is a copy, as a change of an actor cannot ask the world.
- `struct SpellPlace { book, level, index: u64 }`: `CREMemorizedSpell*` or `CREKnownSpell*`. `enum MemorizedState { Any, Used, Usable }`: the flags 0, 1 and 2 of `UnmemorizeSpell`.
- `struct SpellEntry`: `SpellExtHeader`. `slot` is `.None` for a chosen spell (-1 in C++). `Spellbook.chosen: Vec<SpellEntry>` is the list of `SetCustomSpellInfo`, and empty without one, as in C++.
- `Spellbook.level_count(kind)`: `GetSpellLevelCount`. `known_count(kind?, level?)`: `GetKnownSpellsCount`, `GetTotalKnownSpellsCount`.
- `Spellbook.memorized_count(kind?, level?, usable_only)`: `GetMemorizedSpellsCount(type, real)`, `(type, level, real)` and `GetTotalMemorizedSpellsCount`.
- `Spellbook.count_spell(name, kind?, usable_only)`: `CountSpells`, where the flag of C++ is the opposite, and `GetMemorizedSpellsCount(name, type, real)`.
- `Spellbook.slots(kind, level, with_bonus)`: `GetMemorizableSpellsCount`. `set_slots(rules, kind, level, count)` and `add_slots(rules, kind, level, count)`: `SetMemorizableSpellsCount` without and with `bonus`; they make the levels up to this one.
- `Spellbook.add_ability_slots(kind, bonuses)`: `BonusSpells` with the answer of `Tables.bonus_spells`. `clear_bonus_slots()`: `ClearBonus`.
- `Spellbook.knows(name, kind?, level?)` and `knows_number(rules, number)`: `KnowSpell`.
- `Spellbook.has_spell(name)`, `has_number(rules, number)`, `cast(name)`, `cast_number(rules, number)`: `HaveSpell` without and with `HS_DEPLETE`.
- `Spellbook.memorize(rules, KnownSpell, usable) -> bool`: `MemorizeSpell`.
- `Spellbook.unmemorize(name, state)` and `use_up(name, state)`: `UnmemorizeSpell` by name without and with `deplete`. `unmemorize_at(place)`: by pointer. `use_up_highest(kind)`: `DepleteSpell(type)`.
- `Spellbook.find_used(without, level?) -> Option<SpellPlace>`: `FindUnchargedSpell`. `without` is a mask of books. The level counts from 0, but from 1 in C++, where 0 means all.
- `Spellbook.recharge_at(place)` and `recharge(name, kind)`: `ChargeSpell`. `recharge_all()`: `ChargeAllSpells`. `fill_from_known(rules, kind)`: `CreateSorcererMemory`.
- `Spellbook.forget(name, keep_memorized)`, `forget_at(place)` and `forget_number(rules, number)`: `RemoveSpell`.
- `World.learn_spell(id, name, memorize, classes, kit, level?) -> u32 needs {files}`: `LearnSpell`.
- `World.copy_spellbook(from, to) needs {files}`: `CopyFrom`.
- `World.spell_list(id, kinds) -> Vec<SpellEntry> needs {files}`: `GetSpellInfo`, `GetSpellInfoSize` and `FindSpellInfo`. `kinds` is a mask of books, and 0 means all.
- `World.choose_spells(id, names, without, kinds) needs {files}`: `SetCustomSpellInfo`.
- `World.remove_equipping_effects(id, slot?) -> bool`: `RemoveEquippingEffects` with `RemoveBonusMemorizations`. A level whose slots with bonus are not above its own slots loses nothing: an item can only take back what it gave. This covers a level without slots, a bonus of 0 or below, and level 17, where the opcodes give nothing.
  For each other level of the two books it starts with the slots with bonus, without what `add_bonus_spells` gave to this level for the ability, as that comes after all effects.
  Then it undoes the effects that end now, from the last to the first, and adds the bonus for the ability again.
  An effect with a mask of levels takes parameter 1, a signed number, away. One that doubles the slots halves what is there, rounded down: parameter 2 = 0 for the levels below parameter 1, 0x200 for the level parameter 1 - 1 (D902), and a mask with parameter 1 = 0.
  The level keeps the first `max(slots, result)` memorized spells (D907). If the result is not below the slots with bonus, nothing goes.
  A book that needs no memorizing (its bit in `sorcerer`) has each known spell once for each slot, so there the level keeps the first `max(slots, result)` copies of each spell, in the same order. The slots themselves stay until the next refresh, as in C++.
  For example, 2 own slots, doubled to 4, and 2 for wisdom are 6. If the doubling ends, (6 - 2) / 2 + 2 = 4 spells stay.
  Three known limits. If a doubling ends and a later effect of another item stays, the half is too small by a part of that effect, so a spell that has a slot can go.
  If the item that ends also changes the ability, the bonus of the changed ability is added back. If the item raised it, a few spells too many stay until the slots are counted again. If the item lowered it, a spell that has a slot can go.
  Outside of IWD2 a book can know a spell twice. The copies are counted by name, so a book without memorizing keeps only one set of them until the next rest.
- For WS-12, two defects of the opcodes that must not be copied. `fx_bonus_priest_spells` with 0x200 adds parameter 1, although its comment says that it doubles.
  `fx_bonus_wizard_spells` with 0x200 has no `return`, so it doubles the level and also adds parameter 1 to the tenth level, as 0x200 is bit 9 of the mask. The end of the effect here expects that one level is doubled and nothing else.
- For WS-12: `begin_actor` puts the books into a creature from a file after its items, so that the bonus for the ability counts once (D959). An effect of an item that teaches a spell in that refresh (0xab, or a changed level)
  would lose it, as the books of the file replace it. C++ keeps it. Nothing does this before WS-12, which has to join both.
- In IWD2 only the books 8 and 9 bring a slot with a known spell (D906), and `learn_spell` asks whether a spell is known with the level that `book_of_spell` gave (D908).
- A number of a spell from -1 to -999 is looked for in the books of the numbers below 1000. The number in a name is what `atoi` reads behind the first 4 bytes, whatever the other bytes are.
- `World.texts: Option<Vec<str>>` in `world.blood`, by number: the names by which BG2 sorts known spells, in descending order, and a new one after equal ones. Without texts all names are equal.
  C++ compares what the game shows, in the units of UTF-16: decoded, with the tags replaced, without the line feed at the end, and empty if the kind of the text has no bit 0, or for the number 0. WS-16 makes the texts like this, so the world needs no `Iconv`.
  The tests of WS-11 give the decoded texts and compare their order with that of C++. The decoding, the tags, the line feed and the bit of the kind are to be tested in WS-16.
- The list of C++ keeps the old entries in some cases (D901), two lines of "spell books in iwd2" among them. T610 names these two and adds the old entry to them.

**What belongs to other stages**

- `Actor::LearnSpell` with its messages, experience and checks: stage 8. Here is `Spellbook::LearnSpell`.
- The projectile itself, with the damage that C++ adds to projectile 108: stage 12. Here are its number, range, form and effects.
- Casting: stage 12. Here is the time of a cast, with `IE_MENTALSPEED` and the effect that limits it, and the sound and effect of the glow.

### Stage 12

Four slices, in this order: **projectile**, **explosion**, **casting**, **pictures**. Each can be built and tested alone, and each uses the ones before it.
Everything is `pub` in `gemrb.world` unless it says `priv` or "package", functions are methods of `World`, `mut` is `mut world`, `{files}` stands for `std.Log, gemrb.res.Resources` and `{all}` for `{files}, Effects, GuiRules`.
Test coders may add names, and write them here. The signatures were not compiled: the test coder of a slice writes them as stubs first. Numbers without a file are lines of `Projectile.cpp` in slices 1, 2 and 4, and of `Scriptable.cpp` in slice 3.

For one slice: the test coder writes all C++ sections of the slice, `blood_vectors` is compiled once, then come the Blood tests, tried against a throwaway version in a copy, then the implementation. The next slice starts when these are green.

**Where stage 12 ends**

| To | Through | What crosses |
|---|---|---|
| WS-12, effects | `Effects.apply` | a list with its target, its caster and the place: `AddAllEffects`, `ApplyEffectQueue`, `ApplyEffect`. Resistance to magic, saving throws and the opcodes themselves are behind it |
| WS-12, effects | `Effects.apply_spell`, `apply_spell_at` | a spell by name. `caster` becomes a `ScriptableRef` in both, as doors and regions cast too (`Payload`, 465 and 474). WS-12 builds `apply_spell_at` from `launch_spell_at` of slice 3 |
| WS-13, scripts | `cast_spell`, `finish_cast`, `use_item` and the like | the actions `Spell*` and `UseItem*` (`GSUtils.cpp:2276` to `2526`, `Actions.cpp:6888`) call them and wait the ticks that they return. Triggers go to `add_trigger` |
| WS-16, pixels | `draw_projectile`, `draw_compound`, `draw_particles` | parts with picture, place, flags and tint. Blending, stencils and `ApplyGlobalTint` stay there |
| stage 13, tick | `update_projectiles`, `show_portals` | who calls them in the tick of an area. `update_timer` calls the first one already here |

`EffectList.check_immunity` only asks for effects by the name of their opcode and counts them down, so it is here and not in WS-12.

**What earlier stages left**

Every place that names stage 12 is here. A row without a slice says who takes it instead.

| Place | What C++ does | Slice, or why not |
|---|---|---|
| `stance.blood:9`, lines 1024 and 1258: launch of `attack_projectile` | `Actor.cpp:7941` to `7958` | 1 |
| `timer.blood:32`, line 94: projectiles do not move | `GlobalTimer.cpp:159` and `172` | 1 |
| `fights_tests.blood:525` `with_its_file`, lines 856 and 973: `data` from the PRO file | `GetProjectileByIndex` | 1: the helper goes |
| `attack.blood:487`: a miss is pushed to the end of the list | `Map::AddProjectile` | 1: `launch` |
| `area_loader.blood:182`: areas without traps | `AREImporter.cpp:1341` | 2 |
| `rest.blood:453`: spells of a rest | `Game.cpp:2074` | 3 |
| `spells.blood:468`: nobody stops the sound of a cast | `Spell.cpp:125`, `Movable.cpp:66` | 3 |
| lines 978, 1008 and 1333: `UseItem` for anything but weapons, with magic device and aura | `Actor.cpp:9529`, `9862` | 3 |
| line 1590: the level of a wild mage is asked for again | 956, 1036 | 3: one roll for each cast (D994) |
| line 1647: damage of projectile 108 | `Spell.cpp:304` | 3 |
| `Actor.wild_surge` has fields that nobody fills | `HandleHardcodedSurge`, 1495 | 3 |
| `Interface::ApplySpellPoint` makes a projectile | `Interface.cpp:3675` | 3: `launch_spell_at`. The layer that calls it is WS-12 |
| `attack.blood:108`, `stat_changes.blood:138`, `stats.blood:351`, lines 815 and 1023: overlays, sanctuary, seven eyes | `Actor.cpp:1121` to `1443`, 2871, 9298, 10383 | 4 |
| line 1398: `VEFObject` is in no table, `DrawnObject.Scripted` has no list | `VEFObject.cpp` | loading in 1, as trails need it; the rest in 4 |
| `draw_list_tests.blood:53`: sparks end while they are drawn | `Map.cpp:1101` | 4 |
| line 68: `DrawPortal` | `Map.cpp:401` | 4 |
| line 1023: `STATE_INVIS2` | `IsInvisibleTo`, `Actor.cpp:11525` | done: `is_invisible_to` of stage 7 has the kinds 1, 2 and 4 |
| line 713: `HasWeather`, `GetWeather`, the part of `DrawWeather` without pixels | `Game.cpp:2359` | stage 13, as that line says. It calls `Particles.update` of slice 4 |
| `GetTrapLimit`, `Cleanup` and `PointInRadius` for the opcodes of traps and of removing a projectile | `FXOpcodes.cpp:7081`, `7487` | WS-12, the only caller. `World.traps_of` of slice 2 counts |
| other effects that add animations to an area, `CreateVisualEffect` | `GSUtils.cpp:965` | WS-12 and WS-13, with `add_compound` |

#### Slice 1: projectile

**`projectile_server.blood`** (T616)

- `make_projectile(mut, number: u32) -> Projectile needs {files}` (`GetProjectileByIndex`, `ProjectileServer.cpp:108`, `127` to `194`). A number above the highest one gives 0. It reads the PRO file, calls `ProjectileFile.normalize`, and fills spread, center, second spread and both sounds from the row `explosion_kind` of `areapro.2da`, whose flags replace `area_flags`.
  Kind 255, and a kind behind the last row, change nothing. A center from the table also sets `PAF_VVC`. `shake`, `timeless` and `height` come from the file.
- `make_projectile_named(mut, name: ResRef) -> Option<Projectile> needs {files}` (94): the highest number with this name wins, and the number 0 is a found one.
- `default_projectile() -> Projectile` (78): speed 20 and `PSF_FLYING`, as in `Projectile.h`. A file that is missing or broken gives it, with name and number. The defaults of `ProjectileFile` are 0 and stay so for the format.
- `World.projectile_files: Map<u32, ProjectileFile>` keeps what was read. A copy is handed out, so no projectile shares its area with another one (D960).

**`projectile.blood`** (T617, T710, T711, T712)

- `launch(mut, move projectile, area: AreaId, from: Point, to: Target) needs {files}, Effects` (`Map.cpp:2454` to `2478`, without the time: nothing in it reads the clock, and `use_weapon_on` has none), with `enum Target { Place(Point), Object(u32), Unfollowed(u32) }`. Order: `move_to` (893), height (`SetupZPos`, 2029), `aim` (835 to 891), then into the list before the first one whose height is not lower.
  A target that is gone makes it `.Expired`, but it is still in the list until the next update.
- `aim(mut, mut p: Projectile, to: Target)`, package (835 to 891), for a projectile that is not in the list. The tests give one that is not followed a new goal with it, as T617 and `goal=` do.
  `.Unfollowed` flies to the place where the target is at that moment, keeps `target` 0 and hits `fake_target` on arrival. C++ sets no goal there (845 to 849). Without the target in the area nothing else changes, so it stays at its start (D996).
- `update_projectiles(mut, area: AreaId, now: u64) needs {all}` (`Map.cpp:1587`): front to back. One that is added behind the current one while this runs moves in the same tick, one before it does not.
- `priv update_projectile(mut, mut p: Projectile, now: u64) needs {all}` (`Update`, 1303; `World.step` is taken by `movement.blood`) works on a projectile that is not in the list, so it serves children too. `update_projectiles` takes the current one out and leaves a stand-in with `number`, `kind`, `position`, `height`, `state` and both flags, which is written again before each call that can launch another one. Then it looks for the stand-in by `number`, as its index can have moved. If it is gone, so is the projectile.
- `priv set_up(mut, mut p, now)` (215 to 338) in the order of C++, as `CreateAnimations` (45) and each cycle draw numbers: text, height, falling and incoming, wall, cone, delay and count, tint, travel pictures, shadow, smoke, no travel, palette, light, sound, iteration.
  - The iteration (176) makes the number below, with the effects, the speed and `bend + 1`, launches it and updates it once at once. The number 0 has none (D961).
  - Smoke without an avatar clears only its own flag (D839). Its seven colors begin at 4, 16, 28, 40, 52, 64 and 76 of the palette (D987).
- `priv do_step(mut, mut p, now)` (681 to 792). The counter goes down first, and at 0 the path ends. A pixel takes `2 * max(1, ms_of_a_tick / speed)` ms, both divided as whole numbers. The place between two nodes is moved by `delta * way / time`, rounded towards the start in both directions.
  `step_start` moves on in each update while the game is frozen or the time stands still, also that of the children, so the projectile goes on from where it was (D986). Time without an update, as in a pause, a dialog or a fade, is not covered (`review-stage12-2.md`, finding 1).
- `priv next_state` (555), `priv end_travel` (633), `priv payload(mut, mut p)` (411 to 493), `priv effects_for(p, first: bool) -> (EffectList, EffectList)` (`ProcessEffects`, 495: those for the target, and those that go at once through `Effects.apply`).
  The second ones ask `check_immunity` a second time before that, with this list alone (`ApplyEffectQueue`, `Interface.cpp:3716`): it can lower a counter again, and -1 gives them to the caster, or to nobody if he is no actor. `Effects.apply` does not ask.
- `priv hit_line` of slice 2 is needed here already, for `PEF_CONTINUE` (770) in T617 and in the lightning of T710, with the flags of `target_flags` without an area.
- `priv fails_ids(p, target: ActorId) -> bool` (388) with `matches_ids`. A target of the wrong kind is never hit, and needs no roll. One of the right kind is asked with `priv touches(mut, p, target) -> bool` (`TouchAttack`, `Actor.cpp:11887`): true without `PEF_TOUCH` or without a caster who is an actor, else one `lucky_roll` of the caster, 1 misses (D983).
- `priv target_of(mut, mut p) -> Option<ActorId>` (340): an answer of -1 turns the projectile to its caster, and the payload hits him in the same tick.
- `World.start_offset(actor: Actor) -> Point` (2107 to 2256): nothing in PST and without a figure. Big animations (`GA_BIGBAD`) have the table of 9 directions, mirrored for the others. `ellipse.w * 0.6`, `* 1.1` and `sqrt` are cut to whole numbers in this order.
- `Projectile.drawing_height` stays in `draw_list.blood`, and becomes package.
- In `effects.blood`: `EffectList.has_hostile() -> bool` (`EffectQueue.cpp:2343`) and `World.check_immunity(mut, effects: EffectList, target: ActorId) -> Immunity needs Resources` (2280 to 2307 and 777 to 962), `enum Immunity { Resisted, Hit, Bounced }`. Only the first effect of the list is asked. The order of the questions counts, as some lower a counter. An empty list is `Resisted`.
  A counted bounce by name compares the name of the spell (D971).

**`compound_animation.blood`** (T718), the loading only:
`CompoundAnimation { name: ResRef, position: Point, is_single: bool, entries: Vec<CompoundEntry> }`, `CompoundEntry { name, start: u32, end: u32, kind: CompoundKind, single: Vec<ScriptedAnimation>, inner: Vec<CompoundAnimation> }`, `load_compound(mut, name, pair: bool) -> Option<CompoundAnimation> needs {files}` (`GameData.cpp:259`): VEF, then 2DA, then VVC or BAM, and
`add_compound(mut, area: AreaId, move cell: CompoundAnimation)` (`Map.cpp:2509`): before those with the same or a higher `position.y`. `Area.cells: Vec<CompoundAnimation>`.
`priv add_trail(mut, p, name, gradients: Option<[u8]>) -> i32` (650) uses only a single one and answers its length.

**Fields.** `Projectile` gets `number: u32` (from `World.next_projectile`), `pictures`, `shadows: Vec<Option<gemrb.image.Animation>>`, `smoke: ResRef`, `sound: u32` (a number of `PlayingSounds`), `second_sound: bool` (`PSF_SOUND2`), `wall: Option<gemrb.geom.Polygon>`, `palette`, `light: Option<CellLight>`. All have defaults.

**Who else changes.** `use_weapon_on` starts from `make_projectile` and clears `PSF_FLYING` (`Actor.cpp:9927`); a miss goes to `launch`, `.Object(target)`. `update_actor` launches `attack_projectile` after `count_talk` and before the stance (`Actor.cpp:7942`): at frame 8, or at half of 8 frames or fewer, and at once without a picture, at `last.target_persistent`.
`update_timer` calls `update_projectiles` while the screen shakes, and after `apply_all`. All layers of `Effects` in tests take `caster: ScriptableRef`.

**Older tests that change.** `fights_tests` without `with_its_file`; `attack_tests.blood:37` and `38`; tests that count the draws of a miss, as `launch` can draw none but the first update does. The committed vector decides.
With the stubs of 2.12.1 these older tests fail or change: `T602 rounds in BG2` and `T681 attacks with special results in BG2`, as the projectile of the dart has a file, `area.pro`, whose values `use_weapon_on` does not read yet. `T564 services that record` now writes the caster of a spell as a `ScriptableRef`.
`fight_events_text` prints ` loop` for a sound that loops, as `WorldVectors.h` does.

**Tests of this slice.** `projectile_tests.blood` has the steps of `WorldVectorsProjectiles.h`, whose head explains the words, and `check_flights(section, changes)`. Slice 2 adds its sections there: `check_group` of `fights_tests.blood` gives each case with a step of `FLIGHT_STEPS` to `flight_line`, and `flights_text` has the children and cells. The files are in `gemrb/tests/resources/projectiles`, made by `make.py`. In `counted/effects.ids` are two names, `Protection:SpellDec` and `Bounce:SpellDec`, that no game has.
In `projectiles in stopped time in bg2` three lines have `flags 4` from `RefreshEffects`, which is WS-12.

**Not in any vector.** The palette and the tint without its alpha. The colors of `PEF_RGB` (`SetColorMod`) and the light of `set_up` are in `drawn projectiles in bg2` (slice 4). The immunity to projectiles by number: `RefreshEffects` empties `projectileImmunity` (`Actor.cpp:2677`), so `ImmuneToProjectile` never says yes, and `AddProjectileImmunity` writes outside of the list. WS-12 decides about it with the opcode.

**Vectors.** `[projectile numbers of ...]` is T616. `[travel of projectiles]` is T617: 27 flags one at a time, five kinds of targets, made by hand. It never reads a PRO file, has no immunity, no stopped time, no two flags together and no start of a big animal. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `flights of files in <game>` | bg2, iwd2, pst | PRO files of a magic missile, an arrow, a lightning, a scorcher, a dimension door and a comet, launched by number; at a point, at an actor, at one that is not followed; lines as in `Flights` | T710 |
| `starts of projectiles in <game>` | bg2, iwd2, pst | 16 directions, circles 1 to 7, a big animal, no figure; place and height after the launch | T710 |
| `hits of projectiles in <game>` | bg2, iwd2 | one case for each question of `check_type`, with the counters 0, 1 and 2; own spells, level 0, `MagicAttack`; `PEF_TOUCH` with the rolls 1 to 20 and forms 1 to 4; two kinds of IDS with all flags; result, targets, counters, effects, draws | T711 |
| `projectiles in stopped time in bg2` | bg2 | frozen, a stop of the time with and without `PTF_TIMELESS`, a shaking screen, `PEF_DELAY` with trails, 20 ms and 200 ms between two updates | T712 |
| `launched attacks in <game>` | bg2, iwd2 | 3, 8, 9 and 12 frames, no picture; a target that is gone or changed; two projectiles of the same height; list, draws, events | T712 |

#### Slice 2: explosion

**`explosion.blood`** (T618, T713, T714)

- `priv check_trigger(world, mut p, radius: u32)` (969). `priv target_flags(world, p) -> u32` (908 to 966): a caster that is a door has no enemies, any other caster that is no actor, or none at all, turns allies and enemies around, if the area asks for one of them (D985).
- `priv next_explosion(mut, mut p, now)` (1715 to 1806). Order in one explosion: children move, delay, count, line, `hit_area`, shake, fragments, first picture or later sound, new children, next delay.
- `priv hit_area(mut, mut p, now)` (`SecondaryTarget`, 1189 to 1301): the dice first, also without `PAF_AFFECT_ONE`. For each target of `actors_near` in its order one projectile `explosion_projectile` is launched. Effects that are neither for the target nor preset go only with the first one.
  Nobody is their target: `Effects.apply(ActorId { id: 0 }, caster, -1,-1)`, without `check_immunity`. The layer `Noted` writes `-` for it.
  The new projectile gets its way before `launch`, from its start at the caster offset to the center (1273 and 1274). `launch` keeps that way if the target stands exactly in the center, so it flies there and does not hit at once.
  With `PAF_AFFECT_ONE` the count is lowered after each target and then asked, so a count of 1 hits one target (D978). Nobody hit, `APF_SPELLFAIL` and no `PEF_DEFSPELL`: the spell with the name of the projectile hits its caster.
- `priv hit_line(mut, mut p, nodes)` (1039 to 1100), with `line_targets` as the time of the last hit. An empty path hits nobody (D962), and `do_step` empties the path of a line that is at its goal. `priv is_hit_recently` (1018): sums without a sign.
- `Cone.new(width: u16, facing: Orientation)`, `Cone.contains(from: Point, to: Point) -> bool` (1102 to 1149). The angle is cut to a whole number before the remainder, and the offset counts for 0 and 180, too (D992).
- `priv wall_around(p) -> Option<Polygon>` (1152): `wofire` is moved by 20. A projectile without an area has no wall and does not explode (D963). Without a size there is no polygon, and nobody is in it (D975).
- `priv first_picture(mut, p)` (1490 to 1557): the animation that got place, palette and tint is the one that the area gets (D972). `SPCOMEX1` brings `SPCOMEX2`.
- `priv spawn_children(mut, mut p, now)` (1675) and `priv spawn_child(mut, mut p, index, first: bool, offset: Point, now)` (1560). Draws: the flip for `APF_BOTH`; the four followers of `SPCCOLDL`, each with all its draws; `draw(1, radius)` for `APF_FILL`; the angle; `draw(0, 7)` for the speed; the delay; then the draws of the pictures.
  The speed is at least 1 after its draw (D993). A follower that fills the area takes a place of its own (D838). `APF_SCATTER` is set after the first time, for this projectile only (D960).
- `priv spawn_fragments(mut, mut p, now)` (1463 to 1488). The random place of `PEF_RANDOM` is that of the fragment, and the explosion stays where it is (D984). A tile of 0 or less is 64 (D997).
- `traps_of(world, area: AreaId, waiting: bool) -> Vec<u64>` (`Map.cpp:851`): positions of those that wait for somebody, or of the others that have an area.

**`area_loader.blood`**: `priv load_trap(mut, area, entry: AreaTrap) needs {files}, Effects` (`AREImporter.cpp:1341` to `1395`), after the notes. The number is `kind - 1`, so 0 gives the projectile 0. The level is that of the thief of the member `owner + 1`, or else that of the experience. It starts as `.New`: the state 3 of C++ is only for `UseAsLibrary`.
**`blood/formats/area.blood`**: a trap whose effects have a wrong size does not refuse the area any more. `AreaTrap.is_broken` is true then, its effects are empty, and `load_trap` leaves it out, as `GetTrap` does (`AREImporter.cpp:1357`). Places outside of the file are still refused.

**Vectors.** `[explosions in bg2]` and `[explosions in iwd2]` are T618, with ten shapes, one projectile at a time and made by hand. All lines were printed once: `SPCENTER` comes 24 times, each time at `0,0` (D972), so `flights_text` writes `0,0` for the names in `CENTERS`, and puts them first. The test of D972 has the real place. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `explosions of files in <game>` | bg2, iwd2 | each of the 19 kinds of `areapro.2da` (`KIND0` to `KIND18`, the numbers 600 to 618), then the PRO files with an area that GemRB brings: cones, clouds, web, grease, glyph, walls in six directions; at people and where nobody is | T713 |
| `counted targets in bg2` | bg2 | one plain projectile, `PLAIN`, with other values for each case: levels of a mage and a cleric, targets by dice and by level, the allegiance of the caster, cones, the flags of the flames, centers, fragments, traps that are taken back, walls in 16 directions whose victims leave and come back, lines | T713 |
| `traps of areas in <game>` | bg2, iwd2 | `trapped.are` with 7 traps: two with owners, 0, one above the highest, an owner that is not there, a wrong size of the effects, a cloud; the list after loading, then somebody walks in | T714 |

The steps `burn`, `puts`, `seed`, `enters`, `traps` and `with` are new. `burn` writes the ticks with draws, hits or spells, and a hash of all others. To see a tick that only the hash covers, print the line in `burns_text` and run the same case in C++ with more `fly`.
`mpalette.png` in the folder of the files is a copy of `demo/override/pal16.png`, which the vectors have for every game. Without it tinted flames have no color.

#### Slice 3: casting

**`casting.blood`** (T619, T715, T716)

- `can_cast(mut, who: ScriptableRef, name: ResRef, verbose: bool = true) -> bool needs {files}` (1099 to 1178). Order: file, dead magic of the area, indoors, then only for actors silence, own dead magic, failure, concentration. `lucky_roll(id, 1, 100, 0, 0)` is drawn for every actor who comes this far. Kinds of spells other than 1, 2 and 4 always fail.
  Dead magic asks `area.flags` (D964). Without an area there is no cast (D966).
- `cast_spell(mut, who, target: ScriptableRef, deplete: bool, instant: bool, unchecked: bool, level: i32 = 0) -> Option<u32> needs {all}` (1301) and `cast_spell_at(mut, who, at: Point, deplete, instant, unchecked, level) -> Option<u32> needs {all}` (1264). The spell is `core.spell.name`. The answer is the ticks to wait, `.None` for -1.
  A region as target gives only its place. A spell on oneself does not end the invisibility, but one at a point does.
- `finish_cast(mut, who, level: i32 = 0, keeps_stance: bool = false) needs {all}` (1021) and `finish_cast_at(...)` (941). The level is asked for before the header, so a cast that ended meanwhile still draws for a wild mage. The roll of the level is over after both, whatever became of the cast (D994). The projectile of a spell without a distance (0x7fffffff) is launched as `.Unfollowed`, so it flies to the place of the target and does not follow it (D996). `last.trigger` is put back after the triggers.
- `cast_directly(mut, who, target: ScriptableRef, name, level: i32, keeps_stance: bool, deplete: bool) needs {all}` (1241) and `cast_directly_at(mut, who, at, name, level, keeps_stance, deplete)` (1219): targets and header come back, the name of the spell does not. The opcodes put that back themselves.
- `priv begin_cast(mut, who, instant, target: Option<ActorId>, level) -> u32` (`SpellCast`, 1346 to 1409): `caster_level` once, `casting_time`, the glow, the effects of the spell itself on the target or the caster. The roll of a wild mage stays until the end of the cast, also if it is 0 (`Actor.has_wild_roll`), and casts inside of a surge keep it (D994). A cast that fails ends it.
- `priv check_wild_surge(mut, who) -> bool` (1425 to 1493) and `priv apply_surge(mut, id, code: str, ...) -> bool` (1495 to 1607). `draw(1, 100)` for every actor outside of a cutscene. In the code `3`, a place is a target like an actor (D840). D965 has the broken codes.
- `priv create_projectile(mut, who, name, target: Option<u32>, level, unfollowed: bool)` (797 to 879) with `priv modify_projectile` (696 to 795), on a copy of the `LoadedSpell`. A wall of a kind that is there already is dropped without a word. Without a projectile nothing more happens, not even the message.
  A surge that sets the kind of target or takes a random one fetches the projectile only after that, so the effects on the caster are applied once (D979). `ADDTYPE` and a change of the projectile alone keep the first fetch. A random target is that of the projectile and of the message, too (D980). The change of the saving throw goes to the effects of the projectile (D981).
- `spell_projectile(mut, spell: LoadedSpell, caster: ScriptableRef, ability: u64, level: i32, at: Point) -> Option<Projectile> needs {files}, Effects` (`Spell.cpp:291`), with the damage of projectile 108. For it `spells.blood` gets `effects_of(mut, spell: LoadedSpell, ability, level, caster, at, projectile) -> SpellEffects`, and `spell_effects` calls that with the spell from the file. It leaves the effects of the spell as they are, so a second question gives the same bonuses and durations (D982).
- `launch_spell_at(mut, name, area: AreaId, at: Point, caster: ScriptableRef, level: i32, now: u64) needs {files}, Effects` (`Interface.cpp:3675`): for the layer of WS-12.
- `is_aura_polluted(mut, who) -> bool` (1626), `priv check_spellcraft` (1182), `priv check_concentration` (`Actor.cpp:11625`, IWD2 only: it rolls only if an enemy is near), `spell_failure(world, actor, arcane: bool) -> i32 needs Resources` (`Actor.cpp:2339`).
- `cure_invisibility(mut, id)` and `cure_sanctuary(mut, id)`, both `needs {files}, Effects`, package (`Actor.cpp:10965`, `10994`), come out of `reset_state`, which calls them.
- The sound of a cast: `casting_glow` gives its `Sound` a number, `Actor.casting_sound: u32` keeps it, and `set_stance` reports `ChangeSound(Stop)` when somebody leaves `CONJURE` for another stance (`Movable.cpp:66`).

**`item_use.blood`** (T717)

- `use_item(mut, id, slot: u64, which: i32, target: ScriptableRef, flags: u32, now: u64) -> bool needs {all}` (`Actor.cpp:9862`), with the bits `UI_*`, and `use_item_at(mut, id, slot, which, at: Point, flags, now) -> bool needs {all}` (9529). A target that is no actor goes to the second one. The order differs: with an actor the aura is asked before the item, at a place after it.
  Weapons in an attack stay in `use_weapon_on`: only `PerformAttack` uses numbers below 0. The charge goes also if there is no projectile. `UI_FAKE` ends with true after the charge. `PSF_FLYING` is cleared only by `use_item`.

**`rest.blood`**: `cast_on_rest(mut, immediate: bool) -> bool needs {all}` (`Game.cpp:2074` to `2227`) replaces `is_healing_needed`. `immediate` is `until_healed` of `rest_once`. The immediate one heals through `Effects.apply_spell` and looks at the hit points after it, the other one casts and guesses. `special_spells` go from the last row to the first, members by the hit points they miss, and equal ones keep any order in C++ (`std::sort`): here the order of the party.

**Older tests that change.** None: the rests of `rest_tests` and the sounds of `T602` stay as they are.

**Vectors.** `[casting in bg2|how|iwd2|pst]` is T619, `[casts of wild mages]` and `[other casts]` belong to stage 10. All 7 spells there have the projectile 0. State 3 sets the flag in the wrong field of the area (D964), so the test sets `area.flags`. Surges there never have a code, and D840 has a section of its own. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `wild surges in bg2` | bg2 | each code 0 to 8 and `+`, at an actor, a place and oneself, with projectiles from files, chaos shield 1 and 2, spells of the table that exist and do not, a cutscene, `SF_HLA`, a spell that tames | T715 |
| `casts in special places in <game>` | bg2, how, iwd2, pst | indoors, walls twice, hostile spells under a sanctuary, invisible casters, armor with failure and `ArmoredArcana`, deaf, doors and regions with a launch point, two members in a fight with autopause, `STATE_EE_DUPL` in pst, projectile 108 in how, direct casts at both kinds of targets | T716 |
| `healing on a rest in <game>` | bg2, iwd2 | three members with 0 to 3 healing spells, one for all, one that is no healing, a dead one; both ways; books, hit points, projectiles, draws | T716 |
| `things that are used in <game>` | bg2, iwd2, pst | a potion, a wand, a scroll, a thing without an ability, one without a file, one used up for the day; aura, alacrity, stunned, each bit of `UI_*`; result, slot, projectile, aura, draws, events | T717 |

The steps `casts`, `ends`, `direct`, `uses`, `applies`, `aura`, `fails` and `rests` and the words `%book`, `%has`, `%aura`, `%spell`, `:AreaType`, `:AreaFlags` and `:Launch` are new. `casting_tests.blood` has them, and `item_use_tests.blood` only its sections.
A spell heals only during `rests`: `Noted.apply_spell` in `game_tests.blood` looks for an option that the step sets.

What the tests need of the messages, and what the vectors showed:

- A cast is told as `Constant(ActionCast)` with the tokens `SPELL` (the number of the name) and `TARGET` (the id of an actor). An innate spell with a target, and any spell without one, is `Reference` of the name with `TARGET`, which without a target is the caster.
  A wild surge is `Constant(WildSurge)` with `ENTRY` (the text of the row). A spell that a member recognizes is `Constant(Casts)` with `SPELL` and `over_head` of the enemy, so WS-16 makes the text above the head of it.
- `core.spell.header` is -1 in C++ before the first cast, and 0 in `scriptable_core.blood`. The default has to become -1.
- In C++ `create_projectile` never gets `unfollowed`: `GetSpellDistance` compares with 0xff000000 (`GSUtils.cpp:2050`), so `CastSpellEnd` never sees 0x7fffffff, also for a spell at the dead. Here it does (D996). The question itself stays, as `casting_distance` rolls again for a wild mage.
- An effect that `ADDTYPE` applies to the caster has the slot 0xffff, and the bonus of a focus once (D982). The own effects of a door or a region go to `ActorId { id: 0 }`, like those of an explosion.
- A message of a region has the name of a region, and one of a door none.
- `last.trigger` is read after `create_projectile` and before `send_trigger_to_all`, as `see_spell_cast` may set it to the caster.

#### Slice 4: pictures

**`particles.blood`** (T620, T718)

- `Particles.new(count: u16) -> Particles`, `Particles.add(mut, rng, count: i32)` (`Particles.cpp:206`), `World.update_particles(mut world: World, mut sparks: Particles, now: u64) -> bool` (237): false if nothing was drawn. When empty, it does nothing and answers false. Less than 33 ms after the last one it does nothing and answers true, so the sparks stay (D998). A box without width or height adds nothing (D968).
- `sparkle(mut, area: AreaId, ticks: u32, color: u32, kind: u32, at: Point, animation: u32, height: i32)` (`Map.cpp:3309`): before the first one whose lower edge is not above the place. `fade_sparkle(mut, area, at, forced: bool)` (3294) finds the first one whose region begins at this very place.
- `draw_particles(mut, area: AreaId, index: u64, at: Point) -> Vec<SparkPart> needs {files}` (`Particles.cpp:123`), `enum SparkPart { Point(Point, Color), Line(Point, Point, Color), Circle(Point, Color), Figure(CellPart) }`. It changes the world only for figures: these load a set of `Particles.figure` for each direction when it is first drawn, which draws random numbers. The direction is the number of the spark `& 15`.
  Colors are from `sprklclr.2da`, rows in the order of `spark_color_indices`. A color above 12 is the first one (D968). A row that is missing gives `00000000`, but a color at or above the number of rows stays `000000ff` (colors 0 and 12 with the table of the demo). C++ keeps the table of the first game of a program, so only a Blood test has other colors (`projectiles/colors`).

**`compound_animation.blood`** (T718)

- `update_compound(mut, mut cell, ...) -> bool`, package (`VEFObject.cpp:122`): true if it ended. An entry outside of its time is skipped, the first entry that ends, ends all, and one whose time is over stays without a picture. An entry is loaded when its time comes: 2DA, VEF, then VVC or BAM. The length given to it is `end - start` in ticks, and none without an end (D991): C++ gives both in the wrong order (116) and multiplies them by 15, although the length is compared with ticks (75). The whole also ends when no entry is or will be shown.
  D967 has the entries that end the program. A file with a wrong signature is logged and has no entries, so it shows nothing and goes away at once (D991). One that is cut off does the same here.
- `draw_compound(world, area: AreaId, index: u64, viewport) -> Vec<CellPart>` (160), with the light at `position` (alpha 255), the global tint, and gray while the time stands still (`Map.cpp:1080` to `1094`). An entry is drawn at the position of the whole and its own offset, which only tables have (`CompoundEntry.offset`, D990).
- `show_portals(mut, area: AreaId) needs {files}` (`Map.cpp:401` and `568`): for each portal of PST that is open, `EF03TPR3`, a new one when the longest has 15 frames or fewer left. `z_offset` is what is left.
  Nothing calls it yet: in C++ it is the loop over the regions in `Map::UpdateScripts`, and Blood has no such loop. Stage 13 (the tick of an area) has to call it once for each tick, before the regions run their scripts.

**`projectile_drawing.blood`** (T719)

- `draw_projectile(mut, area: AreaId, index: u64, viewport: Region, now: u64) -> Vec<CellPart> needs {files}` (1409 to 2022), once for each picture: C++ moves the frames, the turn of a popping projectile, the light of the area and the sparks while it draws, and a trap with `PAF_TRIGGER_D` waits for its frame 30. Without this call such a trap never goes off.
  `CellPart` of `scripted_animation.blood` has all that is needed. Popping and lines without a picture have no part (D970). Sparks go to the place in the area, not on the screen (D969). One bit of `PTF_TRANS_BLEND` gives only the mode of this bit, and both give only `SRC` (D995).
  The sparks that it adds may change the numbers of the `.Particles` items of a `draw_list` that was made before. WS-16 has to find them again if it draws them behind a projectile in the same picture.
- The tint of a gradient with only 12 colors is its color 6 (D977). `set_up` has that already, but `tint_cell` of slice 1 takes the color 16 there, so trails and the center of an explosion get `00000000` with such a picture. The implementation of this slice corrects `tint_cell`.
- `draw_list` gets the items `.Scripted`, at the height `position.y`, after animations and before actors of the same height (`SelectObject`, `Map.cpp:136` to `141`), with the walls of a single one. It still only reads. `begin_picture(mut, area, now) needs {files}`, in `draw_list.blood`, updates `cells` and, if the time of the game went on, `particles`, and removes those that ended (`Map.cpp:1074`, `1101`).
  Both go in the order of drawing, which decides who draws which random number: the lower height first, and sparks before animations at the same height. The world needs a field with the time of the last picture (`oldGameTime`, one for all areas) for "went on".

**`overlays.blood`** (T719)

- `set_overlays(mut, id, old: u32, new: u32) needs {files}`, package (`pcf_sanctuary`, `Actor.cpp:1367`), `set_overlay(mut, id, which: u32) needs {all}` (10383), `priv show_overlay(mut, id, which: u64)` (1322), `priv overlay_name(mut, actor, which) -> ResRef` (1289: an effect of the Enhanced Editions, and `ORSPHEB` for a circle above 2).
  An overlay that is fading out does not count as there, so it comes back at once (D989). `IE_ENTANGLE` shows its overlay as long as the bit is on (D988).
- `react` (`stat_changes.blood:138`) gets `IE_SANCTUARY`, `IE_ENTANGLE`, `IE_WEB`, `IE_GREASE`, `IE_SHIELDGLOBE`, `IE_MINORGLOBE`, `IE_BOUNCE` (1353 to 1443) and `IE_EXTSTATE_ID` for the seven eyes (1121): each eye turns the two overlays 22 and 23 by one direction, from `NNW` on.
  `refresh_effects` calls `set_overlays(base, modified)` after the reactions (2871), and `cure_sanctuary` takes the picture away before its effect.

**Vectors.** `[particles]` is T620. The pictures are files in `projectiles/pictures` and `projectiles/overlays`, `LONG` with 40 frames, each with a name in the vectors, so `everyAnimation` is off. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `sparks in an area in bg2` | bg2 | `Sparkle` of each type, order in the list, `FadeSparkle` both ways, the same time of the game twice | T718 |
| `compound animations in bg2` | bg2 | VEF with two lists, 2DA, one in the other, late and endless entries, an entry that ends first; 60 ticks | T718 |
| `portals in pst` | pst | open, shut and opened again, 60 ticks | T718 |
| `overlays in <game>` | bg2, bg2ee, how, iwd2 | each bit of the sanctuary on, off and on again, each stat, invisible, in the party, a big circle, 0 to 7 eyes; names, phases, order | T719 |
| `drawn projectiles in bg2` | bg2 | each flag of travel and `PEF_*` that `DrawTravel` asks, bend 0 to 3, stopped time, a trap with `PAF_TRIGGER_D` and `LONG`, children; what `BlitGameSpriteWithPalette` got; the view at `0,0`, and once elsewhere for D969 | T719 |

#### For all slices

**New header.** `blood/e2e/WorldVectorsProjectiles.h`, included in `WorldVectors.h` behind `WorldVectorsState.h`, with one function `ProjectileVectors(file)` that `WorldVectors` calls behind `StateVectors(file)` and before `Joined(file)`, with a table `kinds` as there (`WorldVectorsState.h`, `StateVectors`). `KnownProjectiles(file)` writes the differences behind `KnownState`.
Files are in a new folder `gemrb/tests/resources/projectiles/`. The committed sections do not change: after each compile `git diff` of `world.txt` and `known_differences_world.txt` has only new lines at the end. The seed of a case is its number in its group, from 1. Sections print all lines (`Section::ALL`), so that a wrong line can be found.

**Traps for the generator**

- `ProjectileServer` and `areapro.2da`, the table of overlays, the colors of sparks and the numbers of effects are `static`. Another version needs a process of its own (`InChild`).
- `ProjectileExtension` is shared (D960): a second case with the same number in one process sees `APF_SCATTER` and the wall of the first one. Each case needs `ReturnCopy` with an extension of its own, except for D960. Of the four kinds in that section only the web (`KIND5`, 605) differs in the second run; the kinds 0, 1 and 11 are the same in both.
- `Projectile::Update` uses the stub clock, 66 ms for each tick. `path` is empty until the target is set.
- `UseAsLibrary` puts the traps of an area into the state 3. The generator sets them back to 0.
- Without a call of `Draw` no frame moves: `PAF_TRIGGER_D`, `PEF_POP` and sparks need it.
- The demo has `projectl.ids` and `sprklclr.2da` (`demo/override`), but no PRO file of a real spell: `make.py` in the new folder writes them from the fields that the table above names. No files of a game are committed.
- `AddAllEffects` of the harness only notes what it gets, so counters of immunity change in `check_type` alone.
- Cases of D961, D963, D965, D966, D967, D970 and D975 end the program: only with `CrashOrNot`. D962 and D968 read undefined memory and get no run.

**Differences.** D960 to D998, see `proposal.md`. D976 is in the sections `healing on a rest in <game>`. D960, D961, D963 to D967, D969 to D973 and D975 get a section in `known_differences_world.txt` (T625); D962, D968 and D974 have a Blood test only. D977 is in `drawn projectiles in bg2`, and its trails have a Blood test. D978 to D998 came from the review. Most are in the sections above, and the tests list the lines that differ or do what C++ does between two steps (`*_like_cpp`). D982, D985, D987 and D992 have a section in `known_differences_world.txt`, and D997 has a Blood test only. D838, D839 and D840 are there already, and get their test here.

**What is not tested, and why:** the texts of the log; the pixels, which are WS-16; opcodes, which are WS-12; the light of a projectile beyond its size, as nothing here draws it.

**What stays a shortcut**

- WS-12: a layer of `Effects` that applies, `apply_spell_at` with `launch_spell_at`, the limit of traps.
- WS-13: the actions that cast and use things, and whether the target may be seen (`GSUtils.cpp:2323`).
- WS-14: traps in a saved area.
- WS-16: whether a sound still plays: `UpdateSound` (535) asks for it, and without a host each question starts the next sound, as in the vectors.
- Stage 13: the tick of an area, the weather, and how often `begin_picture` is called.

**Forty rules for wrong versions.** At most 40 for each round of review, chosen from rules that a player notices or that change a draw:

1. A number above the highest gives 0. 2. The table of explosions wins over the file. 3. `launch` puts one of the same height first. 4. One added behind the current one moves in the same tick. 5. The iteration has `bend + 1`. 6. The time for a pixel is doubled. 7. A stopped time holds all but `timeless`. 8. A target that is gone ends the flight. 9. The wrong kind of target is never hit, the right kind needs the roll (D983). 10. A roll of 1 misses.
11. A bounce hits the caster. 12. Own spells are not resisted. 13. A counter at 0 protects no more. 14. An attack flies at frame 8. 15. Eight frames or fewer: at the half.
16. A neutral caster has other enemies. 17. Dice are drawn without `PAF_AFFECT_ONE`. 18. A count of n hits n (D978). 19. A cone leaves out its caster. 20. A wall hits again only after its delay. 21. A revoked trap waits again. 22. The own effects go with the first target only. 23. Scatter begins after the first time. 24. The draw for the speed is 0 to 7. 25. A trap of an area has the number less 1.
26. Dead magic lets `SF_HLA` through. 27. Failure at exactly the roll. 28. Concentration rolls only with an enemy near. 29. The aura is dirty also after a refused cast. 30. A surge at 5 and not at 6. 31. A chaos shield loses 1. 32. The code `7` stays on the level. 33. A second wall is dropped. 34. A spell on oneself keeps the invisibility. 35. A failed device costs the charge. 36. `UI_NOCHARGE` keeps it. 37. The rest casts the strongest healing on the one who misses most.
38. Particles stand still for 33 ms. 39. An overlay goes with its bit. 40. A popping projectile plays backwards at the end.

### Stage 13

Four slices, in this order: **area** (the tick of an area), **game** (the tick of the game, the picture and the weather), **traces** (T627, T628, T561, T564, T593), **checks** (T625, T626, T629). Slices 3 and 4 have no new section of C++.
Everything is "package" in `gemrb.world` unless it says `pub` or `priv`, functions are methods of `World`, `mut` is `mut world`, `{files}` stands for `std.Log, gemrb.res.Resources` and `{all}` for `{files}, Effects, GuiRules`. `{tick}` stands for `{all}, Creatures, Scripts`.
Test coders may add names, and write them here. The signatures were not compiled: the test coder of a slice writes them as stubs first. Numbers without a file are lines of `Map.cpp` in slice 1 and of `Game.cpp` in slice 2.

For one slice: as in stage 12. The test coder writes all C++ sections of the slice, `blood_vectors` is compiled once, then come the Blood tests, tried against a throwaway version in a copy, then the implementation. The next slice starts when these are green.

**Where stage 13 ends**

| To | Through | What crosses |
|---|---|---|
| WS-12, effects | `Effects.apply_all`, `Effects.clean_up` | the first is called by `update_timer`, the second by the tick of an area, before the scripts of each actor and for the bodies |
| WS-13, scripts | `Scripts.run`, `Scripts.execute` | through `update_scriptable` and `process_actions`. `EndDialog` when the area changes (`GameControl.cpp:2770`) is theirs too |
| WS-14, saved games | `remove_area`, `exit_spawns` | dropping the areas that nobody needs (`DelMap`, 750 to 829), as they have to be saved first. `World.areas` only grows until then |
| WS-15, GUI | the event of `SetTimedEvent` (1652 to 1660) | as `game.blood:46` says |
| WS-14 and WS-16, start of a game | `change_map` with `forced` | whoever starts or loads a game calls it once with a member (`Interface.cpp:877` to `880`) and makes it `pub`. Without it `current` stays empty, and `update_timer` lets no time pass |
| WS-16, main loop | `World.tick`, `begin_picture`, `advance_weather`, `draw_particles` | one `tick` for each pass of the loop, then for the current area one `begin_picture`, the parts, and `advance_weather`. Pixels stay there |

**What earlier stages left**

Every place that names stage 13 is here, and every `shortcut:` near the tick. A row without a slice says who takes it instead. No `shortcut:` in `blood/world` names stage 13.

| Place | What C++ does | Slice, or why not |
|---|---|---|
| `compound_animation.blood:232`, lines 1666 and 1858: `show_portals` has no caller | 568 | 1 |
| line 1260: who calls `update_actor` and `set_speed` | 527, 528 | 1 |
| line 713: who calls `update_spawns` | 620 | 1 |
| line 713: who calls `check_spawns` | 913, once for each picture | 2: `begin_picture` |
| line 713: who calls `exit_spawns` | `Game.cpp:766`, when an area goes | WS-14, with `DelMap` |
| lines 713 and 1693, `proposal.md`, `next-stage.md`: `HasWeather`, `GetWeather`, `DrawWeather` without pixels | 3271, 3279, `Game.cpp:2361` | 2 |
| line 1912: how often `begin_picture` is called | `DrawMap`, once for each picture of the current area | 2: the rule. WS-16 has the loop |
| `next-stage.md`: a pause needs `GlobalTimer::Freeze` | `GlobalTimer.cpp:22` | 2: `freeze_timer`. That a projectile jumps after a pause (finding 1) stays a later task |
| `rest_tests.blood:137`, line 1140: the test of the combat counter asks for the modal state itself | `UpdateScripts` | 3: it calls `update_scripts` |
| `drawn_maps_tests.blood:548`, line 1219: `run_frame`, `run_live_frame` | `TestGameLoop::RunFrame` | 3: `run_live_frame` calls `update_area`. `run_frame` keeps its parts, as its actors have no files, and its comment says so |
| `services_tests.blood:75`, line 175: the 100 ticks of T564 | the calls of a tick | 3 |
| line 175: the tick of T561 | | 3 |
| line 174, `02-test-parity.md:190`: T627, T628 | | 3 |
| `tasks.md` 1.1: T625, T626. `02-test-parity.md:156`: T629 | | 4 |
| `draw_list.blood:90`: piles without ground icons | `Container::Draw` | WS-16, which has the pictures. The comment has no number and gets it in 2.13.4 |
| `timer.blood:31` and `179`, `game.blood:33` and `46`, `game_state.blood:109`, `stance.blood:9` | | WS-16, WS-14, WS-15, WS-13, WS-16, as they say |
| "Left over from stage 12" in `migration/blood/ws-11-world.md` | | a later task. No trace reaches one of these points, see slice 3 |

#### Slice 1: area

**`tick.blood`** (T720 to T722), new

- `update_area(mut, id: AreaId, now: u64) needs {tick}` (`Map::UpdateScripts`, 424 to 627). In this order:
  1. Whether a member of the party is in the area (428 to 434), then `update_queues`.
  2. It ends if there is no member and the area is no master area with actors (450). Queues and what they wake up are done by then.
  3. `update_scriptable(.Area(id))` with a member, else only `process_actions` (458 to 466).
  4. It ends if the scripts are frozen, also if the queues or the script just did that (472).
  5. Without a stop of the time `time_stopper` becomes 0 (475 to 478). `tick = world.game.core.ticks` once, for all steps.
  6. `run_actor` for each one of `run_queue`, the lowest `y` first. One who is in another area by now, or gone, is skipped (488).
  7. `Effects.clean_up` for each one of `display_queue` (542 to 548), then `update_scriptable` for all doors, then all containers (550 to 558).
  8. `show_portals(id)` once, then `update_regions`. C++ draws each portal in the loop before the region runs; nothing between two regions looks at them, so once is the same.
  9. `update_spawns(id)`, then `update_queues` again (620 to 622).
- `priv run_actor(mut, id: ActorId, area: AreaId, now: u64, tick: u32) needs {files}, Effects, Scripts` (492 to 540): nothing if `is_time_stopped_for`; `Effects.clean_up`; if neither `state_override_flag` nor `state_override_time` is set and the actor has `STATE_HELPLESS`, `IF_JUSTDIED` goes and nothing else happens, but in the third edition the race 190 (kegs) goes on (509); then `update_scriptable`, `update_actor`, `set_speed`, `advance_actor`, which has the backoff. Whoever has left `area` by then takes no step (659), but his backoff counts on.
- `update_queues(mut, area: AreaId) needs {all}` (`GenerateQueues`, `SetPriority`, `SortQueues`, 2374 to 2452), from the last actor to the first. `check_on_death` comes first, and `delete_actor` if it says so. Then:

  | Flags and stance | Queue |
  |---|---|
  | `IF_ACTIVE`, stance 9 and `IF_IDLE` | display |
  | `IF_ACTIVE`, in its schedule | run |
  | `IF_ACTIVE`, not in its schedule | none |
  | not active, stance 5 or 9 | display |
  | not active, in its schedule, visible or `is_check_due` | run, and it wakes up (`IF_ACTIVE` on, `IF_IDLE` off) |
  | all others | none |

  An active one that is visible and has no `IE_AVATARREMOVAL` is asked with `notice_enemy`, also outside of its schedule or as a body. One that wakes up while it is visible also goes through `spot_beast`, before that. `is_check_due` is only asked if the actor is in its schedule and not visible, as it counts.
  `hostiles_visible` is set at the end, so all enemies of one pass can pause. Both queues are sorted by `y`. Those with the same `y` keep the order of the area, from the first to the last, when they run (`std::sort` keeps it up to 16 entries, and beyond that C++ has no fixed order).
- `priv is_check_due(mut, id) -> bool` (`Actor.cpp:8417`): `last_script_check` starts with the ticks of the actor, goes up by one, and at a difference of 3 or more it is due and starts again. The difference has no sign, so it is due at once after the actor has run for some ticks.
- `priv notice_enemy(mut, id, pauses: bool) -> bool needs {files}` (1681): modified `IE_EA` above `EA_EVILCUTOFF`, no flag of `IF_STOPATTACK`, and in the third edition no `MC_ENABLED`. It calls `auto_pause(id, AP_ENEMY)` if `pauses` and `IF_TRIGGER_AP` is off, and sets the flag in any case.
- `priv spot_beast(mut, id)` (1661): with `HAS_BEASTS_INI`, the row `IE_ANIMATION_ID` of the avatars (its low byte with `ONE_BYTE_ANIMID`) gives the number in `game.beasts`. A number outside of that list changes nothing.
- `priv delete_actor(mut, id) needs {all}` (`DeleteActor`, 1750): `clear_actions` and the walk, `leave_party`, then out of the area, without an area name. A member is an NPC of the game after `leave_party`, so it stays in the world. All others go with `remove_actor`.
- `priv update_regions(mut, area: AreaId) needs {tick}` (560 to 618), by index, as an exit can load another area:
  - A region with `TRAP_DEACTIVATED` is skipped, but not an exit.
  - `.Info` (`ST_TRIGGER`): only `update_scriptable`.
  - `.Trap` (`ST_PROXIMITY`): for each one of `run_queue`, the lowest `y` first, `enter_region`. If true, `in_trap` is the index plus 1 and `IF_INTRAP` is on. After all of them the sound `trap.sound` comes once, at `trap.launch` (`.Spatial`, `ACTIONS`), if somebody entered.
  - `.Travel`: one with another `last_exit`, with `IF_PST_WMAPPING` or without `IF_USEEXIT` is skipped (`CannotPassEntrance`, `Actor.cpp:10866`). In a dialog the message `DialogNoAreaMove` in WHITE with the actor as speaker, and nothing else. Else `enter_region`, then `use_exit`.
  - Then `update_scriptable` of the region.
  - One who has left the area in this tick is skipped (D1000). An exit moves the actors at once, as `MovementCommand` runs `LeaveArea` inside of the call (`Actor::MovementCommand`). The layer `Scripts` of the Blood test has to know this action.

**Fields.** `Area.run_queue: Vec<ActorId>` and `Area.display_queue: Vec<ActorId>`, both in the order in which they run, for slice 2 too. `AP_ENEMY` (7) beside the other constants of `attack.blood:15`.

**Who else changes.** `draw_list` keeps its own `actor_queue`, which only reads.

**Files for the coders.** Test: `blood/e2e/WorldVectorsTick.h` (new), `WorldVectors.h:6509` to `6530`, `tick_tests.blood` (new). Implementation: `tick.blood` (new), `area.blood:243` to `262`, `world.blood:176` to `186` and `265`, `attack.blood:35` to `50`. To read: `Map.cpp:401` to `627`, `1655` to `1700`, `1750` to `1780`, `2374` to `2452`, `Actor.cpp:5815` to `5860`, `8304`, `8415` to `8427`, `10866`.

**Older tests that change.** None.

**Vectors.** Files from `CombatFiles("-", "projectiles")`, map from `InGame`. New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `queues of an area in <game>` | bg2, iwd2, pst | 200 cases of 8 random actors: flags active, idle, just and really died, cleanup; stances 5, 7 and 9; schedule; visible or not; `IE_AVATARREMOVAL`; allegiance; `MC_ENABLED`; the options for the pause. Two actors have the same `y`. `GenerateQueues` and `SortQueues`, three times each. A line has both queues, the flags, the count to the next check, `hostilesVisible`, the actors, party and NPCs, new beasts, draws, events | T720 |
| `who runs in an area in <game>` | bg2, iwd2 | `UpdateScripts` of one area, 6 ticks for each case: no member, in a master area and in another one; frozen; the script freezes; a stop of the time with its owner, one who is immune, and after its end; helpless with each of both overrides; the race 190; backoff 1 and 2. A line has the ticks of the area, of each door, container, region and actor, their waits, places and flags, the owner of the stop, draws, events | T721 |
| `regions in a tick in <game>` | bg2, iwd2, pst | own regions of all three kinds and a portal, switched off or not; members and others who stand in, beside and between them; `lastExit` and the flags for exits; in a dialog; a trap that starts again. 4 ticks each. A line has `InTrap`, the flags, the triggers and ticks of each region, the area of each actor, draws, events | T722 |
| a known difference: `a trap in the area that somebody has left (D1000)` | bg2 | an exit and behind it in the list a trap around the place of arrival. The triggers of the trap after one tick | T625 |

**What the test coder of 2.13.1 changed or found.**

- D1000 shows in the run: `a` stands at 1745,1777 of ar0110, and the trap around that place in ar0100 gets the triggers `36`, `55`, `4c` and `87` for him, plays its sound and marks him (`region 9`, `IF_INTRAP`). If nobody leaves, or if the trap is before the exit in the list, there are none.
- The files come from the folder `projectiles/ticks`, which adds the action 351 `PauseGame` and, in `resdata.ini`, the numbers of the beasts. The cases with a portal are a group of their own with the folder `pictures`, as only that one has `ef03tpr3.bam`.
- ar0100 is a master area already, so the word is `:Master=0` or `1`. The words and steps are explained at the top of `WorldVectorsTick.h`. The steps `seen`, `resume`, `dialog` and `puts` have a line with nothing but the step, or the Blood test would not know them.
- `Game::beasts` has no value in C++ until a saved game of PST is read (`Game.h:236`), so the vectors clear it. It is empty in a new `World`, and then `spot_beast` changes nothing. Whoever starts a game of PST has to give it 260 entries.
- `Game::LeaveParty` selects `PCs[0]` of an empty party if the last member goes (`Game.cpp:354`), which reads behind the end of the list. No case does that. `leave_party` of Blood selects nobody then.
- `delete_actor` also takes `IF_CLEANUP` away from a member who stays as an NPC, as `SetMap(nullptr)` does (`Actor.cpp:5117`).
- The channel `ACTIONS` plays at the height 100, all others at 0. `fight_events_text` prints that now.
- The test coder tried the tests against a version of `tick.blood` that is thrown away. All ten passed, also with `--guard`.

**Not in any vector.** What happens to the selection when the last member is removed after his death. The order of the parts within one tick beyond draws and events: a Blood test with the layer `Recorded` has it, from the lines above. `ActorSpottedByPlayer` with avatars of a real game.

#### Slice 2: game

**`tick.blood`** (T723, T724)

- `pub tick(mut, now: u64) -> bool needs {tick}` (`Interface::GameLoop`, `Interface.cpp:1903` to `1931`): true if the game had a tick. Frozen scripts: `freeze_timer(now)`, and no tick. Else `update_timer(now)`. Then, if somebody is selected, `change_map` with the selected member of the lowest slot, or with the member in slot 1 if only others are selected (`GetFirstSelectedPC`), also while the game is frozen. Then `update_scripts` if the timer said so.
- `pub update_scripts(mut, now: u64) needs {tick}` (`Game::UpdateScripts`, 1602 to 1675): `update_scriptable(.Game)`, which counts `game.core.ticks`; `party_attack` off; `update_area` for each area by index, while the list can grow; `update_game()`. An area that is loaded in this loop runs in the same tick. If it is a master area it goes to the front, and the one that loaded it runs once more, as in C++.
- `update_game` of `game.blood:47` gets `search_paths(world.game.core.ticks)` between the two counters and `is_game_over` (1649, `Sync`). It stays `pub`, as tests call it.
- `change_map(mut, id: ActorId, forced: bool) needs {all}, Creatures` (`GameControl.cpp:2759`): `show_area_of` of `spawns.blood:522` with a new name and a condition. If `forced`, or if `motion.area_name` is not `current_area`: what `show_area_of` does up to the event for the maze, then `CENTER_ON_ACTOR` on, except in a cutscene. After that, in any case, the view goes to the actor if `CENTER_ON_ACTOR` is on, and the flag goes. `respawn_nameless` calls it with `forced`. Without an area of the actor nothing happens.

**`timer.blood`**: `freeze_timer(mut, now: u64)` (`GlobalTimer.cpp:22` to `31`): less than a tick after `start` nothing; else the view and the fade go on, `start = now`, and `real_time` goes up by one. The time of the game and the projectiles stand still.

**`draw_list.blood`** (T724): `begin_picture(mut, area, now) needs {all}, Creatures`:

- First `check_spawns(area)` (`Map.cpp:913`).
- Then as before.
- Last `priv hibernate(mut, area)` (`Map.cpp:1026` to `1049`) for all of `display_queue` and `run_queue`. An actor counts as visible if its picture is shown, its place is explored, and it is on a visible tile, or a bird, or has `IF_REALLYDIED`. One that is not visible, or has both `IF_REALLYDIED` and `IF_ACTIVE`, loses `IF_TRIGGER_AP` and gets `IF_IDLE` if `may_rest(actor)`.
- `Actor.may_rest(world) -> bool` (`Actor.cpp:8387`): none of `IE_ENABLEOFFSCREENAI`, `last.target`, a place as target, `last.spell_target`, `IF_JUSTDIED`, a current or a waiting action, a walk, a wait, and in the third edition no `MC_IGNORE_INHIBIT_AI`.

The caller updates the pictures of the actors with `update_drawing` before `begin_picture`, as `hibernate` asks if there is one.

**`rest.blood`** (T725)

- `Area.has_weather(world) -> bool` (`Map.cpp:3271`): outdoors and with weather in `kind`, and the option "Weather", which is on without a value.
- `priv roll_weather(mut, area: AreaId) -> u16` (3279): a roll of 1 to 100 for the rain, and if it rains one for the lightning (`0x40`); without rain one for the snow. The chance is enough if it is at least the roll.
- `pub advance_weather(mut, now: u64)` (`DrawWeather`, 2361 to 2391), once after each picture, for the current area. Nothing without weather there. The box becomes the size of the view, also while the scripts are frozen, and then it ends. Without rain and snow a weather that grows begins to fade. `update_particles`; if something was drawn, `WB_INCREASE_STORM` goes. Without `WB_HAS_WEATHER` it calls `start_weather(true, roll_weather())` and sets `WB_HAS_WEATHER` (D999).
- `Game.weather` is `Particles.new(200)` (73). `Particles {}` has no points, so nothing would fall.

**D999.** `advance_time` clears `WB_HAS_WEATHER` in each new hour, so that the weather is asked for again (1445). If the answer is rain or snow while it rains, `start_weather` returns early, and in C++ the bit stays off. So C++ rolls again for each picture until the answer is "no rain", and all rain and snow ends within moments after the hour. Here one roll for each hour decides: what falls goes on, or it ends.
`start_weather` itself stays, as its vectors do (T593). The fix is in its new caller only.

**Files for the coders.** Test: `WorldVectorsTick.h`, `tick_tests.blood`, `rest_tests.blood` (new tests at the end). Implementation: `tick.blood`, `timer.blood:30` to `65`, `game.blood:45` to `68`, `game_state.blood:85`, `spawns.blood:478` to `540`, `draw_list.blood:43` to `66` and `90`, `rest.blood:48` to `56` and `203` to `245`. To read: `Interface.cpp:1903` to `1931` and `2486`, `Game.cpp:1430` to `1450`, `1600` to `1675`, `2355` to `2430`, `GlobalTimer.cpp:20` to `195`.

**Older tests that change.** `compound_animation_tests` (four calls), `draw_list_tests:100` and `particles_tests:195` need `Creatures`, `Effects` and `GuiRules` for `begin_picture`. Tests that compare `Game.weather` as a whole.

**Vectors.** New sections:

| Section | Games | Inputs and what a line has | Scenario |
|---|---|---|---|
| `frames of the game in <game>` | bg2, pst | `Interface::GameLoop`, with 10, 33, 66 and 500 ms between two calls: running, frozen, in a dialog, fading, shaking; the selected member in the other area, somebody else selected, nobody; an attack; more members than `partysize`. A line has the time, real time, ticks, the current area, the view, the combat counter, draws, events | T723 |
| `actors that rest in <game>` | bg2, iwd2 | `HibernateIfAble` with each reason alone and none. The answer and the flags | T724 |
| `weather in <game>` | bg2 | `DrawWeather`, pictures 33 and 100 ms apart: chances 0, 1, 50, 99 and 100 for rain, snow and lightning; four kinds of areas; the option; frozen; `WB_INCREASESTORM`; the end of the rain. A case has at most one new hour, and only without rain or snow, so D999 is not in it. A line has the bits, phase, kind, path, color, box, the number of points that fall, draws, events | T725 |
| a known difference: `rain and a new hour (D999)` | bg2 | rain at 90 percent, a new hour, 60 pictures: bits and draws of each | T625 |

**What the test coder of 2.13.3 changed or found.**

- D999 shows in the run. With a chance of 90 percent the rain lasts 3 pictures with the mark for "asked" on. After the new hour the mark stays off, two pictures roll and get rain again, the third gets none, and the rain is over for the rest of the 60 pictures. With snow bits and without the mark C++ rolls in each picture too, so no case of `weather` has that.
- `InCutSceneMode()` counts a dialog as well (`Interface.cpp`), so `change_map` does not center in a dialog either. `is_in_cutscene` has both.
- `change_map` with `forced` or in another area centers in any case but a cutscene, also if `CENTER_ON_ACTOR` was off before. In a cutscene it centers only if the flag was on already.
- `update_timer` has to call `refresh_effects(id)` for each actor, not `Effects.apply_all`: `UpdateEffects` of C++ is `RefreshEffects` (`Map.cpp:1583`). `apply_all` alone leaves out what the stats do with each tick, and the event 4 (`EF_PORTRAIT`) that the vectors have at 36002. `timer.blood` is from before `refresh_effects`. T712 took this event out of three lines as a matter of WS-12, and does not any more. WS-12 has only what is inside of `apply_all`.
- The game has a script in PST, `baldur.bcs` of GemRB, that draws one random number each time it runs. The tests give the game this script, and `TickOrders` draws for it. So `update_scripts` has to run the scripts of `.Game` before the areas.
- The creature of the picture test has no picture of a body, so the test takes the picture first and the stance after it. `hibernate` asks `drawing.parts`.
- The first call of `update_timer` runs the scripts at once and without `advance_time`: ticks 1, time as before, real time as before.
- `freeze_timer` before the first tick counts from 0, so the first call already counts for `real_time`, and a fade or movement that has begun ends there.
- The view does not move if the actor stands exactly at its corner: `MoveViewportTo` compares his place with the corner before it centers (`GameControl.cpp:1782`). Blood centers. No case has that.
- Members are not selected by joining, so the groups of `frames of the game` say `a%selected=1 b%selected=1`. In the second group one member stays in ar0100, or C++ unloads that area (`DelMap`, WS-14).
- `:Queued=1` is the way of the paths with a request and an answer: C++ then calls the search itself at the end of a frame. In the folder `ticks` only `b` can walk to 560,980 (bg2). The avatars of PST do not walk there.
- An area that becomes the current one takes the locks of the ambient sounds. A child process inherits them locked, as the thread of these sounds never sleeps while the clock stands still, and it hung in most runs. `FreeAmbients` of `WorldVectors5.h` renews all three, for each case of `Ticks` and in `Apart`.
- `NIDSpecial3` (72) is an action of the layer `TickOrders`, for a fight that goes on.
- C++ says nothing about ambient sounds and fades, so the test takes these events away. The window of the death has another name in the shared text of the events.
- The test coder tried the tests against a version of the slice that is thrown away. All passed, also with `--guard`.

**Not in any vector.** `check_spawns` and the visible actors of `hibernate` in `DrawMap`, which needs a window. A Blood test has them, from the lines above.

#### Slice 3: traces

`tick_tests.blood` has the traces. The C++ lines of T627 and T628 are there since stage 0: `[ticks in ar0100]`, `[ticks in ar0110]` and `[ticks with orders]` of `world_ticks.txt`. They do not change, and no scenario of this slice needs a new section. T561 and T564 have no C++ lines, as no engine records these calls. Their expected values are read from `Map.cpp` and `GlobalTimer.cpp`.

- `game_tick(mut, tick, lines)` of the tests is `GameTick` of `WorldVectors.h:5034` line by line: 33 ms, `update_timer`, `update_scripts` if it said so, the waiting damage of effects 12 with `damage(id, amount, kind, .None)`, the attacks that still wait, then the lines. It does not call `World.tick`: the generator never changes the area, so `ar0100` stays the current one after the journey in tick 1100.
- **T627** sets up `QuietTicks`. A second test runs the same with `World.tick`, which has to give the same lines, as the member is in the current area.
- **T628** sets up `OrderedTicks` (`WorldVectors.h:5076` to `5165`). The ids of both areas count, so `ar0110` is loaded first.
- **Areas in T628.** C++ keeps one area (`MAX_MAPS_LOADED`), so it drops the empty `ar0110` at the end of tick 0 and loads it again in tick 1100, from the copy it saved. Dropping is WS-14 here. The test calls `remove_area` after tick 0, and tick 1100 loads the file of the demo. If the saved copy differs from the file (order, ids, scripts that the reload brings back), the test makes that difference itself, with a comment.
- **The first tick that differs.** Only the first 200 lines are plain, about 13 ticks of T628. The rest are hashes of 100 lines, about 7 ticks. To find a tick, set the limit of the section to `Section::ALL` in a copy of `WorldVectors.h`, run `only.py tick orders`, and keep that output outside of the repository. The test prints the first hash that differs and the ticks that it covers.

**Which known differences the traces reach**

The defects do not come back, and C++ does not change. The test undoes them between two steps, as `step_like_cpp` of `fights_tests.blood` does, so the hashes stay useful. The ticks are those of a run of both engines, whose lines were compared in full.

| Numbers | T627 | T628 | How |
|---|---|---|---|
| D910, morale at a half and a quarter | no | yes, tick 252: the first hit kills the prey, and its morale differs from then on | `morale_taken` and `add_morale` after each damage |
| D921, sound of dying | no | not seen: the prey dies in tick 252 with the same draws and events in both | nothing to undo |
| D922, attack with a line and a sound | no | not seen: the attack of tick 249 has neither a line nor a sound | nothing to undo |
| D842, an actor that a door pushes away | no | not seen: the door opens in tick 640, and all places stay equal | nothing to undo |
| D845, a member in the lists of two areas | no | not seen: from tick 1100 on both engines have each member in one list | nothing to undo |
| D976, D854 and D846, special spells and rests until healed | no | not seen: the rest of tick 1150 is equal | nothing to undo |
| D911, D923, D925, D926, D928: damage without hit points, reputation, attacks on the dead, percentages, negative healing | no | no: 60 and 6 hit points, the prey is an enemy, the attack ends with its death, no healing below 0 | |
| D834, D915 to D920, D924, D927: backstab, invisible, left hand, kits | no | no: one sword, seen, no such class or feat | |
| D830: marks and paths | no | no: the mode is "immediate" and no order adds a waypoint | |
| D932, sounds of creatures that stand around | no | no: C++ would have ended | |
| D844, D847, D878, D899: long times, drinks, charges | no | no | |
| D960 to D998, projectiles | no | the hit of the sword only. It has no area, no trail and no touch, and no picture is drawn | no tick differs |
| D999, D1000 | no | no: no pictures; no exit is used, as `MovePCs` is called directly | |

**Left over from stage 12.** Finding 1 (a pause, a dialog or a fade) needs a projectile in flight at that time. The only fade is that of the rest, after the fight. Point 16 (the ninth frame) needs pictures. Findings 2 and 3 and points 15 and 17 need animations made of others, flames, overlays or healing spells. If a tick differs because of one of them after all, the tick and the point come here, and the test stops its comparison there and goes on from the next equal state.

**What the traces showed**

- T627 is equal to the end, also with `World.tick`. No point left over from stage 12 shows.
- T628 differs from tick 249 on because of one defect of Blood: `combat_details` keeps the old `to_hit.base` after a change of `IE_TOHIT`. C++ takes it from the base stats before each attack (`SetBaseAPRandAB`, `Actor.cpp:6766`, called in `Actor.cpp:7015`), except in IWD2. With that corrected in a copy, all lines are equal. A small test of T680 has it alone.
- The areas of the demo need only the folders of the demo (`demo_files`). `game_files` has creatures of other games.
- The demo has no `effects.ids`, so C++ applies the cure of `ResetState` and the five cures of a death without an opcode. `trace_events` adds these.
- `ar0110` comes back in tick 1100 with the script `CAV0END` of a region. Each of its turns draws one number (`GameScript::Update`), so T628 has the layer `DrawingScripts`. `demo_area` takes the scripts of areas, doors and containers away, as `Isolate` does.

**Would need the same fix in C++** before both engines give equal ticks without the steps above: D910. These traces do not reach D921, D922, D842 and D845. It is an open point in `proposal.md`, and the live comparison of WS-16 needs the answer.

- **T561** adds: an actor that others target, attack and follow is removed, then the area of others, and 30 ticks of `World.tick` run. No id that is gone appears in a queue.
- **T564** adds 100 ticks of `ar0100` with `Recorded` and with the three layers `Off`. The expected calls are made from this list: for each tick `apply_all` for all actors from the last to the first, then the scripts of the game and of the area, then for each actor from the lowest `y` `clean_up` and the scripts of its slots if its turn has come (`ticks % SCRIPT_INTERVAL == id % SCRIPT_INTERVAL`), then doors, containers and regions. The time of the first call to `update_timer` has no effects.
- **T593** the counter of the combat calls `update_scripts` instead of `update_modal_state` and `update_game`. Its lines stay.
- `run_live_frame` of `drawn_maps_tests.blood:562` calls `update_area` and `search_paths`. T586 has to stay green with its committed lines.

**Files for the coders.** Test: `tick_tests.blood`, `services_tests.blood:60` to `110`, `world_tests.blood:100` to `170`, `rest_tests.blood:137` to `175`, `drawn_maps_tests.blood:535` to `575`. The implementation corrects what the traces show, each time in the file of the defect. No new function is expected.

#### Slice 4: checks

**`vector_sections_tests.blood`**, new. It reads files of the repository with `gemrb.testkit.fixture_path` and `std.sys.Fs`, and calls nothing of the world.

- **T626.** The titles are the lines `[...]` of `world.txt`, `world_ticks.txt` and `known_differences_world.txt`. The names are all string literals in `blood/world/*_tests.blood` without this file. A literal with `$name` or `${...}` is a pattern in which this part stands for one or more characters. It counts only if at least two words are left. A title without a name or pattern that fits fails the test with its title.
  Titles whose name is put together in another way stand in a list `BUILT: [(title, file)]`, and the test checks that the file is there. The list is as short as possible: change the older test if one literal is enough. A title that no test uses gets its test here, or a reason in the report.
  The test proves itself: a made-up title fails, and so does a real one if its file is left out.
- **T625.** The list is the table in `blood/AGENTS.md`, from D830 on. Each number is in a title of `known_differences_world.txt`, or in `BLOOD_ONLY: [(number, file of its test, reason)]`, and not in both. Each title has a number of the list, or stands in `WITHOUT_NUMBER` with its number: `rests before the special spells are loaded` (D854, D976), `a group of creatures without anything` (D852).
  D39 is older than D830 and allowed. For `BLOOD_ONLY` the test looks for the number in the text of the file that is named.
  At the start of this stage these have no title: D852 to D855, D877 to D881, D883, D891, D892, D909, D927, D928, D931, D932, D934, D962, D968, D974, D976 to D981, D983, D984, D986, D988 to D991, D993 to D998. D994, D989 and D991 have too few tests (findings 5 and 6 of stage 12). They stand in the list, and more tests for them stay the later task.
- The rows from D830 on that are only in `proposal.md` are copied into `blood/AGENTS.md` by the implementation of this slice. Until then T625 fails for the right reason. Afterwards the change can be archived, and the test still has its list.

**T629** in `tick_tests.blood`, `@tag("slow")` with a limit of 600 s. It is Blood only and has no C++ lines. The setup is that of T628, with the seed 629 and `World.tick`. Before each tick an order comes with a chance of 1 in 12: walk, attack, open or shut a door, take from or put on a pile, change the area, rest, start a projectile of the kinds 0 to 18, `Sparkle`, `start_weather`, pause and go on, select. A picture (`begin_picture`, `draw_list`, `advance_weather`) comes in every second tick. The events are taken in each tick.
Every 500 ticks the test walks over all ids of the state: queues, party, NPCs, selected ones, targets, projectiles, paths that wait. Each is known or gives `.None`. After 2000 and after 20000 ticks it reads `VmRSS` in `/proc/self/status`. The end is at most a tenth above. The test coder checks first whether `blood test` runs other tests in the same process, and then lets this one run alone.
Areas do not go before WS-14, so the orders use the two areas of the demo only.

**Files for the coders.** Test: `vector_sections_tests.blood` (new), `tick_tests.blood`. Implementation: `blood/AGENTS.md:80` to `470`, rows only.

#### For all slices

**New header.** `blood/e2e/WorldVectorsTick.h`, included in `WorldVectors.h` behind `WorldVectorsProjectiles.h`, with `TickVectors(file)` that `WorldVectors` calls behind `ProjectileVectors(file)` and before `Joined(file)`, and `KnownTicks(file)` behind `KnownProjectiles(file)`. `world_ticks.txt` gets nothing new. The committed sections do not change: after each compile `git diff` of the text files has only new lines at the end. Sections print all lines (`Section::ALL`). Slices 1 and 2 need one compile each.

**Traps for the generator**

- `core->config.UseAsLibrary` is false in `StartWorld`, but `InitActors` depends on it. Do not change it.
- `Isolate` takes the scripts away. A script that freezes the game is a waiting action, not a script.
- `InGame` fills `VisibleBitmap`. The queues need actors that are not visible, so the section clears parts of it. `UpdateFog` runs in `timer.Update` and fills it again.
- `GenerateQueues`, `SortQueues`, `queue`, `hostilesVisible` and `Interface::GameLoop` may be private: `OPEN`, as the header does for others.
- `GameLoop` sets `update_scripts` itself. `StartWorld` sets it for sections without the loop.
- `Autopause` sets the pause of the `GameControl`, which stays for the next case.
- `DrawWeather` draws to a window. If it fails without one, use what `[sparks in an area]` uses, or end the section before `Draw` and call `Update` alone, and say so here.
- `GameControl::ChangeMap` moves the viewport and gives the focus to a window that is not there.
- `spot_beast` needs the feature flag `HAS_BEASTS_INI` and an avatar row with a number. The section sets both itself if the files of the game do not.
- An exit needs `LeaveArea` in `action.ids`, which the demo has. If D1000 does not show in the run, it is no difference: then its number goes, and the check stays out.
- Each case with another version needs a process of its own (`InChild`).

**Differences.** D999 to D1003, see `proposal.md`. D999 and D1000 have a section in `known_differences_world.txt`, the others only a Blood test.

**Unsure, ported as in C++, open points for the user**

1. `ForceScriptCheck` says "every 3 ticks", but the queues are made twice in each tick, so it is due after about one and a half.
2. The message that nobody can leave during a dialog comes in each tick, for everybody on the way to an exit, wherever they are (`Map.cpp:600`).
3. `ActorSpottedByPlayer` takes the animation id as a row of the avatars, not as an id (`Map.cpp:1661`).
4. A master area that is loaded during a tick moves the list, so the area that loaded it runs twice in this tick (`Game.cpp:1616`).
5. Without any member the death window opens in each tick, as `EveryoneDead` asks for members before it asks for the mode, although the comment says "don't check it any more" (`Game.cpp:1661`). The window pauses the game, so a player sees it once.
6. `ExitSpawn` runs in each tick for an area that stays loaded beside the current one, and `DelMap` skips the area behind one that goes. Both are for WS-14.
7. The two overrides of a helpless state count in different ways: either one is enough in `Map.cpp:505` and `FXOpcodes.cpp:2454`, `Actor.cpp:840` and `4031` ask for both.
8. An enemy that comes into view beside another one is marked as noticed without a pause (`Map.cpp:1686`), so it causes none later, until it is out of sight.
9. `StartRainOrSnow` overwrites the bits of the weather before it asks for `WB_INCREASESTORM` (`Game.cpp:2402` to `2404`), so the near thunder of "already raining" only comes if the caller gives this bit, and no caller does.
10. Not unsure any more: D1003 (an actor who has left, in `DrawMap`).
11. Blood only: `update_particles` says "drawn" also if it is too early for a step (D998), so with pictures less than 33 ms apart `WB_INCREASE_STORM` can go one picture earlier than in C++.
12. For WS-12, plain: the penalty to hit of diseases, in the third edition only (`FXOpcodes.cpp:3214`), and of level drain, in all games (`6229`), is written only to the modified stat, and `ToHitStats::RefreshTotal` (`CombatInfo.cpp:207`) overwrites it before each attack.
13. For WS-12, unsure: level drain takes away from `IE_TOHIT`, which helps the drained one where a lower value is better.
14. The comments at `Inventory.cpp:808` and `858` say that `IE_INV_ITEM_UNDROPPABLE` as a flag also drops what cannot be dropped, but the condition then always refuses. Blood has the same condition.

**What is not tested, and why:** the texts of the log; the pixels, the main loop and the options of the window, which are WS-16; the order of more than 16 actors with the same `y`, which C++ does not fix; threads of the path finder, which are not ported.

**What stays a shortcut**

- WS-13: scripts in the ticks, the end of a dialog when the area changes.
- WS-14: dropping areas, with `exit_spawns`, and the familiars that come along.
- WS-15: the event of `SetTimedEvent`.
- WS-16: who calls `tick`, `begin_picture` and `advance_weather`, and the ground icons of piles.

**Rules for wrong versions.** At most 40 for each round of review, chosen from rules that a player notices or that change a draw:

1. The lowest `y` runs first. 2. With the same `y` the first of the area runs first. 3. An area without members runs only if it is a master area with actors. 4. Without members its script does not run, but its actions do. 5. Frozen scripts stop the actors in the same tick. 6. The owner of a stop of the time is forgotten after its end. 7. One who left the area does not run there. 8. One for whom the time stands still does not run, and keeps its effects. 9. A helpless one does not run. 10. Either override lets it run. 11. A keg of IWD2 runs.
12. Effects are cleaned up for bodies too. 13. A body with `IF_IDLE` is only shown. 14. One outside of its schedule does nothing. 15. A visible one wakes up at once. 16. An invisible one wakes up at a difference of 3. 17. The check counts only for those in their schedule. 18. An enemy pauses once, until it is out of sight. 19. No pause if one was in view before. 20. A dead enemy does not pause. 21. A member who is deleted stays as an NPC.
22. A trap that is switched off does not work, an exit does. 23. `in_trap` is the index plus 1. 24. The sound comes once for each trap. 25. An exit needs `IF_USEEXIT` and its own id. 26. No exit in a dialog. 27. One who left triggers no trap (D1000). 28. Regions run after containers, and spawns last.
29. `game.core.ticks` goes up before the areas. 30. `party_attack` is cleared before them. 31. Paths are searched after them. 32. A frozen frame counts the real time and not the time of the game. 33. The current area follows the selected member. 34. Spawns are checked in each picture. 35. Who has a target does not rest.
36. A chance of 100 always rains, and 0 never. 37. Lightning is rolled only with rain, snow only without. 38. Rain goes on after the hour if the roll says so (D999). 39. There is one roll in an hour. 40. Indoors nothing falls.
