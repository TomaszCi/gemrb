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
| service `Effects`, layer `Effects.Off` | `apply_all(mut world, actor)`, `apply(mut world, effects, target, caster, at)`, `clean_up(mut world, actor)`, `rest_or_dispel` for removal by level | `ApplyAllEffects`, `core->ApplyEffect`, `ApplyEffectQueue`, `Cleanup`, dispelling | WS-12 |
| service `Scripts`, layer `Scripts.Off` | `run(mut world, who, slot) -> bool`, `execute(mut world, who, action)`, `compile(text) -> Option<Action>`, `check(mut world, who, trigger) -> bool` | `GameScript::Update`, `ExecuteAction`, `GenerateAction`, triggers of stores | WS-13 |
| service `GuiRules`, layer `GuiRules.Off` | `can_level_up(world, actor) -> bool`, `apply_feats(mut world, actor)` | `LUCommon.CanLevelUp` and `ApplyFeats`, whose result the world needs at once | WS-15 |
| list `World.events` of `WorldEvent` | `Message` (text or reference, color, speaker, tokens), `Sound` (name, preset, channel, place), `StopSound`, `Song`, `Refresh` (flags `EF_*`), `Window` (death, reform, load screen, clock, maze), `Pause`, `Fade`, `Viewport`, `Ambients`, `Movie` | `displaymsg`, audio, `SetEventFlag`, `RunFunction` without a result, `GameControl` | WS-10, WS-15, WS-16 |
| data `World.control` | viewport, flags of the dialog, cutscene, frozen scripts, options of the player, difficulty | questions to `GameControl`, the dictionary and `core->HasFeedback` | WS-16 sets it |
| draw lists | `Area.draw_list(viewport) -> Vec<DrawItem>` with kind, id, box, tint, flags and covering walls; `Actor.draw_parts`, `Projectile.draw_parts`, `Particles.points` | everything named `Draw*` | WS-16 draws it |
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
| `Map::MoveToNewArea`, `UseExit`, `ClearTrap`, `SeeSpellCast`, `Shout` | stages 4, 5 | the action that travel gives to an actor runs with WS-13 |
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
| `Game`: saved areas (`saveGameAREExtractor`), state for a save, `CheckForReplacementActor` with a character file | the `World` loads from `SavedGame` and `Area` values | writing and the archive: WS-14 |
| `GlobalTimer.*` | stage 5, with the time as a parameter and the limits of the viewport from the size of the area | color of the fade on the screen: WS-16 |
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
| 4 | 11 animations (11h) | `avatars`, `character_animation`, `colors`, `scripted_animation` | 4, 5 |
| 5 | 7 combat (11e) | `combat`, `attack`, `damage`, `death` | 6, 9 |
| 5 | 8 state (11e) | `modal`, `skills`, `learning`, `speech`, `stance`, `personal_stats` | 6, 9, 10, 11 |
| 6 | 12 projectiles (11i) | `projectile`, `projectile_server`, `explosion`, `casting`, `item_use`, `particles` | 7, 8 |
| 7 | 13 tick | `tick`, `tick_tests`, `vector_sections_tests` | 12 |

Some scenarios need a later stage. The test coder writes them in the stage given here: contents of containers in T588 with 9, creatures of T585, T590, T591 and T597 with 6,
attacks in T628 with 13. Until then the tasks of the earlier stage list them as open, not as passed. T621 without the actors of `ar0100` is ready with 3, and with them after 6.

Each stage ends with a commit. If two stages run at the same time, they share the working copy: `blood test <file>` checks only what it reaches, and the full Blood checks
run when both are ready.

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
- **One cache folder per engine.** The engine deletes the contents of `CachePath` when it starts and ends. Engines that run at the same time and share it crash, which was seen in
  1 of 5 runs. The core tests and `blood_vectors` both read `../../tester.cfg`, so today they share one. `Test_trace` has its own already.
- `core_tests.py <build>` makes a temporary folder for each part. In it, `tester.cfg` is that of the build plus `CachePath` and `SavePath` inside of the part. The part runs in
  `x/core`, with the link `x/core/tests` to `gemrb/core/tests` of the build, and with `GTEST_TOTAL_SHARDS=4` and its `GTEST_SHARD_INDEX`. All parts share the display of one `xvfb-run`.
- It fails if a part does not exit with 0, or if the parts together did not run 248 tests. On this machine 240 pass and 8 are skipped, as the saved games are not there.
  A round that adds or removes C++ tests changes the number.
- The script is work of the test coder in stage 0, and is run once with a part that is made to fail and once with a wrong total, to show that it notices both.
- `blood/check.sh full` runs once, before the branch is reported.
- A script that measures or checks something takes about a minute, unless a reliable result needs longer. So T629 is a test of its own and not part of each run while working.
