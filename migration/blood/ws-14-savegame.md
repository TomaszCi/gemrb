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
