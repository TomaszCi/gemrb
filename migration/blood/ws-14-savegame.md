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
So Blood does the same as C++ in each of them that is not settled. Points 2, 4 to 13 were seen in a run, the others were only read. Points 4 and 7 to 10 are settled. On 2027-01-01 the user decided to take the recommendation for each point. Where C++ loses something and the correction is clear, Blood corrects it, with a number in `blood/AGENTS.md`. All others stay as in C++.

1. **Spawns of BGT.** The difficulty of a spawn with the flag for percent is divided by 100 at each loading, and written divided (`AREImporter.cpp:1016`, 2158). So it becomes smaller with each save, until it is 0.
2. **Hit points with a malus.** If the hit points of an actor with a player class are exactly as many as his malus by constitution, another number is taken away when he is saved than was added when he was loaded (`Actor.cpp:6194` to 6201, `CREImporter.cpp:2033`). He comes back with other hit points. Seen in the run, line "malus" of `saved creatures that changed in <game>`: somebody on level 5 with the constitution 3 and 0 hit points has 15 in the file and comes back with 5. From then on it is stable (20 in the file, 5 in the game).
3. **A familiar in an area that goes** gets the place of the protagonist, but keeps the name of its old area (`Game.cpp:792` to 798). So it waits in the old area, at a place that belongs to another one.
4. **Settled: PST.** Both fields for the other area are written with the current one, and the real time is written but passed over when loading, so it begins at 0 after each loading (`GAMImporter.cpp:119`, 765 to 855; seen in the run, line `real` of `loaded games of pst`). Scripts measure with it (`Triggers.cpp:785` to 805, `Actions.cpp:178`), so a real timer that was set before saving ends much too late, or never. The user decided on 2027-01-01 to take the recommendation: Blood reads the real time back: D1212. Both fields for the other area stay as in C++, as the field is used only when an area goes (`Game.cpp:759` to 775).
5. **Places in the other games.** The number of the saved places of the pocket plane is written for all versions, but the places only for BG2 and ToB (`GAMImporter.cpp:669`, 834). The number that C++ writes for the others has no places behind it. Blood writes the same number. Seen in the run (`saved games that changed in <game>`): the place is 0, so the loader passes over them, and nothing behind them is wrong. Only scripts of BG2 use them (`Actions.cpp:665` to 690). **Recommended:** keep.
6. **Flags of things.** In BG and PST the flags from "undroppable" on are lost when a creature is saved, except for a creature with the name "Cespenar" (`CREImporter.cpp:1988` to 2007). Seen in the run with all 32 flags set: 7 is left in BG and PST, and 15 for "Cespenar" and for everybody in IWD and IWD2 (`changed.cre` and `cespenar.cre`). The loader sets most of them again from the file of the item.
7. **Settled: NPCs of IWD2** outside of the party are counted in the file but not written (`GAMImporter.cpp:1054`). After a member has left the party, he is counted, and all places behind him are too large by his size. C++ ends when it loads that file (`a saved game that somebody left in iwd2`; seen in the run). The user decided on 2027-01-01 that this is corrected: D1213.
   The first correction wrote 0 others and saved him with his area. The review showed what he lost there: the name that the player typed, his voice, his statistics, and in Heart of Fury he came back with the upgrade of monsters. So since 2027-01-02 Blood writes him into the game like the others of all other games, at the place that C++ has counted for him, and loading keeps him. The file of his area is that of C++ and does not have him (`Game.cpp:368`, `Map.cpp:178`; seen in the run, `the saved area of somebody who left in iwd2`).
   C++ leaves the section out as the original IWD2 cannot read a file with others in it (the comment at 1056). But the file that C++ writes is broken in the same case, so nothing is lost by it. A game that nobody has left has no others and is the same as before.
8. **Settled: variables beside unfinished effects.** If a creature has a local variable and also an effect that stores another one and has not run yet, C++ counts fewer entries than it writes (`CREImporter.cpp:1919` to 1932, 2560, 2722; seen in the run). Everything behind the creature in the file then stands at the wrong place, and no engine can read it. The user decided on 2027-01-01 that Blood writes the right number: D1203.
9. **Settled: exported characters of BG1 and PST with a local variable.** `WriteChrHeader` asks for the size first, which then counts all effects with 264 bytes, and sets the version of the effects back to 1 afterwards (`CREImporter.cpp:508`, 519, 529; seen in the run). So the effects have 48 bytes, the variable behind them has 264, and the header gives the creature a size that is too large: 1792 for 1360 bytes in BG1. The variable is lost when the character is read, and the reader of Blood refuses the file. The user decided on 2027-01-01 to take the recommendation: Blood writes effects of version 2, as the same creature has in a saved game: D1204.
10. **Settled: recovery of morale in IWD2.** It is multiplied by 60 when a creature is loaded, and cut to a byte before it is divided again (`CREImporter.cpp:1569`, 2226; seen in the run). So 7 is saved as 2. The user decided on 2027-01-01 to take the recommendation: Blood divides first: D1205.
11. **Opcode 187 in PST** is `PlayBAM1` and not the one that stores a variable (`gemrb/unhardcoded/pst/effects.ids`), but local variables are saved with it in all games (`CREImporter.cpp:2566`). So a local variable of a creature does not come back in PST and becomes an effect with a picture, and a real effect of this kind loses its resource (`EFFImporter.cpp:205`) and makes all effects long. The bytes were seen in the run (lines "a resource" and `variable.cre`), what the loader does with them was only read.
12. **The upper half of the timing of an effect** is lost when an effect comes into a list, as the copy leaves it out (`Effect.cpp:40`, `EffectQueue.cpp:412`). The file has 0 there. Seen in the run. No meaning of these bytes is known.
13. **The cells of tiles.** The numbers and places of the cells of a tile are read and dropped, and written as 0 (`AREImporter.cpp:1411` to 1420, 2484 to 2500; seen in the run, section `the tiles of a saved area`). C++ uses them nowhere, and the places would be wrong in the new file. **Recommended:** keep.
14. **The two switches of AR6051 in IWD2** lose at each loading that their trap was found (`AREImporter.cpp:912` to 916; read, not run). The party has to find it again. The comment in C++ says that the data have the trap as found from the start, so the file cannot tell both apart. **Recommended:** keep.
15. **What the file has no place for.** The time of the next spawn (`Map.h:179`) and the level of the owner of a trap (`AREImporter.cpp:2436` to 2476) are not saved (read, not run). After loading, a place for spawns can work again at once, and a trap has the level that its owner has now. **Recommended:** keep, as the format has no field.
16. **Somebody who chases a member** who has left the area does not keep it, although C++ has a rule for that (`Map.cpp:2600` to 2606; seen in the run, line `chaser` of `areas that go`). The rule looks for the target only among the actors of the same area, where a member keeps it anyway. So the area goes at once, and the enemy is saved with it and does not come after the party. **Recommended:** keep, without the rule. Nothing is lost, and an area without a member does not run its actors, so the enemy would hold it without ever coming.
