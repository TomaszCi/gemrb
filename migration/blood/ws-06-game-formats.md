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
  reader returns plain data structs (`CreFile`, `AreFile`, ...) defined here;
  WS-11 builds the live objects from them. This breaks the dependency on the
  world model and lets WS-06 run in parallel with WS-11 design.
- Use `@derive(bind.Pack)` for fixed headers; keep field order and padding.

## Tests

New, written against C++ first: for each format and each game version present
in fixtures, read → write → byte-compare; JSON field dump compare
(`@derive(std.Json)`) between C++ (debug dump) and Blood.

## Split

One format per person. CRE, ARE, GAM first (save games need them).
