# WS-11 World model

**Depends on:** WS-04, WS-06 · **Unblocks:** 12, 13, 14, 15, 16

Largest workstream after scripts. Starts with the data model that all later
work uses.

## State

On 2026-12-31: all 13 stages are done, both reviews of stage 13 have ended and the full gate has passed. The user confirmed it,
and the change is archived. What is left over is under [Open points](#open-points). How to use the
world, what it needs from others and its differences from C++ are in "World" of [blood/AGENTS.md](../../blood/AGENTS.md).

- **Equal to C++:** 600 ticks each of `ar0100` and `ar0110` (T627), and 1250 ticks with direct orders (T628), both without
  effects and scripts. In T628 the test undoes D910 from tick 252 on.
- **Long run:** T629 has 20000 ticks with orders by chance: 22 MB after 2000 and after 20000, in 36 s, or 82 s with `--guard`.
- **Search of a path** across `ar0100` (`bench_world_T572`): 0.34 ms, in C++ 0.17 ms. The search is the same and gives the same nodes. No target was set.

## Scope

| Group | Source | Lines |
|---|---|---|
| 11a model | ids, `Engine`/`Game`/`Map` ownership layout (see [01-strategy.md](01-strategy.md#ownership)) | new |
| 11b map | `Map.*`, `TileMap.*`, `TileOverlay.*`, `TileProps.*`, `Tile.h`, `OccupancyBitmap.h`, `AreaAnimation.*`, `MapReverb.*` | ~5k |
| 11c paths | `PathFinder.*`, `PathFinderScheduler.*`, `PathFinderRequest.h`, `BucketPriorityQueue.h` | ~1.5k |
| 11d scriptables | `Scriptable/*` (Scriptable, Selectable, Movable, Highlightable, Door, Container, InfoPoint, OverHeadText, TileObject) excl. Actor | ~7k |
| 11e actor | `Scriptable/Actor.*`, `CombatInfo.*`, `PCStatStruct.*` | ~12k |
| 11f items/spells | `Inventory.*`, `Item.*`, `ItemMgr.*`, `Spell.*`, `Spellbook.*`, `Store.*` | ~5k |
| 11g game | `Game.*`, `GlobalTimer.*`, `Calendar.*`, `WorldMap.*`, `IniSpawn.*` | ~4k |
| 11h anim | `CharAnimations.*`, `PolymorphCache.h`, `ScriptedAnimation.*` | ~4k |
| 11i vfx | `Projectile.*`, `ProjectileServer.*`, `Particles.*`, `Light.*` | ~3.5k |

## Design notes

- No inheritance: `Scriptable` becomes a struct `ScriptCore` (scripts, action
  queue, locals, timers) embedded in `Actor`, `Door`, `Container`, `InfoPoint`;
  an `enum ScriptableRef { Actor(ActorId), Door(DoorId), ... }` addresses them.
- `Actor` stats: keep the `ie_stats.h` index table (array of stats + modified
  stats); port formulas exactly (they drive combat and differential traces).
- Path finding is pure: port first (11c), it has the best tests.
- Game-type differences (`HasFeature(GFFlags)`) stay data-driven.

## Tests

`Test_PathFinder` (92), `Test_Movement` (24), `Test_BucketPriorityQueue` (8),
`Test_Map` (4), `Test_GlobalTimer` (8), `Test_CharAnimations` (3),
`Test_Game` (1). The live ones need `gemrb.testkit.with_demo_game` (finish it
here, headless, null audio). Then differential traces on demo areas.

## Order

11a → 11c (parallel with 11b) → 11d, 11g → 11e, 11f, 11h → 11i.

## Open points

- **A short rest gives no spells back.** To be done as a separate change after stage 10 (decided on 2026-12-29).
  - **C++ defect:** `Actor::Rest` with less than 8 hours should restore 10 spell levels for each hour, the lowest first. It calls `RestoreSpellLevel(level, -1)`,
    which means "allow any" and sets the mask `~0`. In `Spellbook::FindUnchargedSpell` a set bit leaves a book out, so no spell is ever found.
    The mask for all books is 0. The loop over `i` in `RestoreSpellLevel` also asks for `maxlevel` each time and never for a lower level.
  - **Blood:** `World.refresh_actor` in `blood/world/rest.blood` copies the result without a D number. `Spellbook.find_used` and `recharge_at` in
    `spellbook.blood` (stage 10) are what it needs.
  - **Needed:** a decision on the order of books and levels, a D number, a run in `known_differences_world.txt`, a requirement with a scenario, and tests before the code.
    The opcode RestoreSpells (`FXOpcodes.cpp:7259`, WS-12) has the same defect if its type is neither 0 (mage) nor 1 (cleric).
  - **Found in:** `.e2e-first/ws-11-world/review-stage10-books-1.md`, finding 11.
- **Left over from stage 12.** To be done later, as a task of its own (decided on 2026-12-30). The numbers are those of
  `.e2e-first/ws-11-world/review-stage12-2.md`.
  - Finding 1: a projectile jumps ahead after a pause, a dialog or a fade (D986 is only a part of it).
  - Findings 2 and 3, mistakes of Blood: an inner animation that is over ends the outer one, and flames of speed 0 crawl.
  - Points 15 to 17, defects of C++ that are copied: an overlay with a picture of its own stays, an attack has no hit if
    the ninth frame is skipped, and a healing spell that fails counts as healing on a rest.
  - Findings 5 and 6: tests for D994, D989 and D991, where 11 wrong versions survived. Before WS-12, as D994 changes the
    random draws.
- **Left over from stage 13.** Three missing tests, all low, from [review-stage13-2.md](../../.e2e-first/ws-11-world/review-stage13-2.md). No wrong version that was tried survives because of them.
  - Finding 1: T629 runs with `Paths.mode` `.Immediate`, so its check of waiting paths only sees empty lists. It needs `.Queued`, with requests open when the check runs.
  - Finding 2: no case has a backoff that ends in the turn in which the actor leaves the area (`a%backoff=1` beside `a%backoff=3` in `Leavers` of `WorldVectorsTick.h`).
  - Finding 3: the filter for songs in `tick_tests.blood` may accept a wrong kind of song in `ar0110`, which has no songs.
- **Defects of C++ stay in C++** (decided by the user on 2026-12-31): they are fixed only in Blood. The trace of T628 reaches D910 in tick 252 (the morale after a
  hit), and the test undoes it. D921, D922, D842 and D845 are not reached by these traces, but other fights and journeys can reach them, see
  [Known differences](02-test-parity.md#known-differences).
- **Unsure points of stage 13, for the user.** Ported as in C++. The numbers are those of "Unsure" at the end of "Stage 13" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md).
  - 1: an actor whom nobody sees runs "every 3 ticks", but it is every one or two, as the queues are made twice in a tick (`Actor.cpp:8417`). The review found no effect to see.
  - 2: "nobody can leave during a dialog" comes in each tick for everybody on the way to an exit, wherever they are (`Map.cpp:600`).
  - 3: the bestiary of PST takes the animation id as a row of the avatars (`Map.cpp:1661`). With the files of PST the two are equal, except for three rows.
  - 4: an area that loads a master area during a tick runs twice in it (`Game.cpp:1616`).
  - 5: without any member the death window opens in each tick (`Game.cpp:1661`).
  - 6: `ExitSpawn` runs in each tick for an area that stays loaded beside the current one, and `DelMap` skips the area behind one that goes. For WS-14.
  - 7: the two overrides of a helpless state count in different ways: one is enough in `Map.cpp:505`, both are needed in `Actor.cpp:840`.
  - 8: an enemy that comes into view beside another one causes no pause, also not later (`Map.cpp:1686`).
  - 9: the near thunder never comes, as nothing in C++ sets `WB_INCREASESTORM` (`Game.cpp:2405`).
  - 11, Blood only: with pictures less than 33 ms apart, `WB_INCREASE_STORM` can go one picture early. Nothing sets it, see 9.
  - 12 and 13, for WS-12: the chance to hit of diseases and of level drain, see [WS-12](ws-12-effects.md#inherited-obligations).
  - 14: the comments at `Inventory.cpp:808` and `858` say that a flag also drops what cannot be dropped, but the condition always refuses then.
- **Two possible crashes of C++.** Read, not run, and no known case reaches them. They have no D number. Blood handles both, and C++ stays as it is.
  - `PathFinderScheduler.cpp:621` uses the map of a request without a check. It is null if an actor without an area gets a new destination, for example
    when a script takes him out of the area in his own turn and his backoff ends in the same turn (`Map.cpp:535`). Only with queued
    searches: the immediate mode asks for the map first (line 92). In Blood nobody without an area asks for a path.
  - `Actor.cpp:7907` calls `area->ClearTrap` without a check when `InTrap` is set, so it fails for an actor in a trap whom his script has taken out of the
    area just before. In Blood he is free of the trap then.
