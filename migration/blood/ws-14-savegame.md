# WS-14 Save and load

**Depends on:** WS-06, WS-11 · **Unblocks:** 15, 16

## Scope

| Source | Lines |
|---|---|
| `SaveGameIterator.*`, `SaveGame.h`, `SaveGameMgr.h`, `SaveGameAREExtractor.*` | ~1k |
| writers in `GAMImporter`, `AREImporter`, `CREImporter`, `STOImporter`, `WMPImporter`, `SAVImporter` | (in WS-06) |
| savegame screenshot/portrait writing (`BMPWriter`) | small |

## Tests

`Test_SaveGame` (parametrized by game type from `saveTesting.ini`, diff with
`saveDiffer.sh` + `iediff`). Port as a Blood test that reads the same ini,
loads `tests/resources/saves/0 - <game>`, saves, and calls the same diff script.
Add: load → save → load round trip for the demo game, run locally (no install needed).

## Inherited obligations

Earlier workstreams left these to this one. The planner of this workstream reads the sources again, as the lists
grow until WS-11 is merged, and gives each item a requirement or a reason why it is dropped:

- `git grep -n 'shortcut:.*WS-14' -- blood` lists the places in the code that wait for this workstream. At the end
  of the workstream it gives nothing.
- From `gemrb.formats`: collecting the live state for a save, and its SAV archive ("Game formats" in [blood/AGENTS.md](../../blood/AGENTS.md)).
  The TOH and TOT files of custom strings ([WS-04](ws-04-text-tables.md)).
- From WS-11 ("Boundaries" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md)): when an area is unloaded (`Game::DelMap`, `MAX_MAPS_LOADED`), the familiar
  who comes to the protagonist, saved areas (`SaveGameAREExtractor`), traps in a saved area, and
  `CheckForReplacementActor` with `npclevel.2da` (`world/game.blood`, `world/party.blood`).
- `World.areas` only grows until this workstream drops areas: `DelMap` (`Game.cpp:750` to `829`). It needs the archive, or
  the changes of the area are lost. `exit_spawns` and `remove_area` exist. In T628 the test drops `ar0110` itself, and takes the file again instead of the saved copy. Two odd results of C++
  are point 6 of "Unsure" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md).
- Whoever starts or loads a game calls `change_map` once with a member and `forced` (`Interface.cpp:877` to `880`), and makes it `pub`.
  Without it `game.current` stays empty, and no time passes. WS-16 needs the same for its start.
- For PST, `game.beasts` needs its 260 entries, or the bestiary never changes.
- From the code: names that are not UTF-8 need the encoding of the game (`world/actor_loader.blood`).
- `Test_SaveGame` needs the files of BG1 and is skipped without them, in C++ too. So its Blood port has the tag
  `game`, and the round trip of the demo game is the test that always runs.
- Saved games must stay equal byte for byte. If fixing a defect of C++ changes what is written, ask the user
  first, as old saved games and the C++ engine have to read it. See [Known differences](02-test-parity.md#known-differences).

## Open points

For the user. In each of these, C++ does something that looks wrong, and a correction would change what is written to a saved game.
So Blood does the same as C++ in each of them, until the user decides. All were only read, none was run. **Point 8 is the one to decide first**, as it can damage a saved game.

1. **Spawns of BGT.** The difficulty of a spawn with the flag for percent is divided by 100 at each loading, and written divided (`AREImporter.cpp:1016`, 2158). So it becomes smaller with each save, until it is 0.
2. **Hit points with a malus.** If the hit points of an actor with a player class are exactly as many as his malus by constitution, another number is taken away when he is saved than was added when he was loaded (`Actor.cpp:6194` to 6201, `CREImporter.cpp:2033`). He comes back with other hit points.
3. **A familiar in an area that goes** gets the place of the protagonist, but keeps the name of its old area (`Game.cpp:792` to 798). So it waits in the old area, at a place that belongs to another one.
4. **PST.** Both fields for the other area are written with the current one, and the real time is written but passed over when loading, so it begins at 0 after each loading (`GAMImporter.cpp:765` to 855).
5. **Places in the other games.** The number of the saved places of the pocket plane is written for all versions, but the places only for BG2 and ToB (`GAMImporter.cpp:669`, 834). The number that C++ writes for the others has no places behind it. Blood writes the same number.
6. **Flags of things.** In BG and PST the flags from "undroppable" on are lost when a creature is saved, except for a creature with the name "Cespenar" (`CREImporter.cpp:1988` to 2007).
7. **NPCs of IWD2** outside of the party are counted in the file but not written (`GAMImporter.cpp:1054`).
8. **Variables beside unfinished effects.** If a creature has local variables and also effects that store a variable and have not run yet, C++ counts fewer entries than it writes (`CREImporter.cpp:1919` to 1932, 2560). Everything behind the creature in the file then stands at the wrong place, and no engine can read it. Blood does the same: `Creature.uncounted` says how many entries the numbers leave out, and it goes with this defect. **Recommended:** write the right number. The file then differs from C++ only where nobody can read that of C++.
