# WS-06 Game data formats

**Depends on:** WS-04, WS-05 · **Unblocks:** 10 (CHU), 11, 14

## Scope

| Plugin | Lines | Produces |
|---|---|---|
| `CREImporter` | 2.9k | actor stats, inventory, spells (read + write) |
| `AREImporter` | 2.7k | area: actors, doors, containers, regions, ambients (read + write) |
| `GAMImporter` | 1.3k | game state (read + write) |
| `WEDImporter`, `TISImporter` use | 0.5k | tile map overlays, wall polygons |
| `WMPImporter` | 0.5k | world map (read + write) |
| `STOImporter` | 0.4k | stores (read + write) |
| `DLGImporter` | 0.4k | dialogs |
| `ITMImporter`, `SPLImporter`, `EFFImporter`, `PROImporter` | 1.2k | items, spells, effects, projectiles |
| `CHUImporter` | 0.5k | GUI window layouts |

Each format has version variants per game (BG1, BG2, PST, IWD, IWD2, EE).
Writers are needed for save games (WS-14).

## Design notes

- These plugins fill core objects (`Actor`, `Map`, `Item`...). In Blood the
  reader returns plain data structs (`Creature`, `Area`, ...) defined here;
  WS-11 builds the live objects from them. This breaks the dependency on the
  world model and lets WS-06 run in parallel with WS-11 design.
- One function per record reads and writes its fields in order. `@derive(bind.Pack)`
  is not used: names, signed values and versions need code anyway.
- The structs hold the values of the file. `normalize` functions make the changes
  that need only the file or a game flag. The rules left for WS-10, 11, 13 and 14 and the
  differences D60 to D73 are in `blood/AGENTS.md`, section "Game formats".
- There is no bridge for the C++ engine, as in WS-03 to WS-05.

## Tests

- `gemrb/tests/resources/formats/make.py` writes a fixture for every version, with a
  list of its values. Blood has to read exactly these.
- Committed vectors of the C++ importers instead of JSON dumps on both sides
  (`blood/e2e/FormatVectors.h`).
- Files written by the C++ writers (`formats/expected/`): read, write, compare bytes.

## Split

One change for all formats, as they share the binary layouts and the vectors.
