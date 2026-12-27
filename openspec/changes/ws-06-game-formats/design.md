## Code changes

- `blood/formats/`: one file per format, each with its `_tests.blood`: `effect`, `item`, `spell`, `projectile`, `creature`, `area`, `wed`, `saved_game`,
  `world_map`, `store`, `dialog`, `windows`. Shared helpers for names and entries go to `binary.blood`. No new dependency: `gemrb.geom`, `gemrb.streams` and
  `gemrb.strings` are there already.
- `gemrb/tests/resources/formats/`: fixtures, the `make.py` that writes them, and `expected/` with the files that the C++ writers make of them.
- `blood/e2e/FormatVectors.h`: the vectors of this workstream. `Vectors.cpp` only includes it before `main` and calls it there.
- `blood/e2e/vectors_e2e.py`: also compares `formats/expected/`.
- `gemrb/tests/resources/foundations/formats.txt` and `known_differences_formats.txt`: the vectors.
- `blood/AGENTS.md`: a section "Game formats" with D60 to D73, the replacements, and the rules left for WS-10 and WS-11.
  `migration/blood/ws-06-game-formats.md`: the deviations.

No file of the C++ engine changes.

## Interface

The tests use these names. All are in `gemrb.formats`. Readers take a `gemrb.streams.Reader` and fail with `BadFormat`, which holds the format and the reason.
Writers return `Vec<u8>`. Fields have the names of the C++ members in Blood style; string references are `u32`, names `ResRef` and `VarName`.

| Blood | C++ |
|---|---|
| `Effect`, `read_effect(reader)` for a file, `read_effect_v1`, `read_effect_v2`, `write_effect_v1`, `write_effect_v2(.., signature: bool)`, `Effect.normalize(ee: bool)` | `EFFImporter` |
| `Item`, `ItemAbility`, `read_item`, `Item.normalize(melee_projectiles: bool)` | `ITMImporter` |
| `Spell`, `SpellAbility`, `read_spell`, `Spell.normalize(icon_hack: bool)` | `SPLImporter` |
| `ProjectileFile`, `ProjectileArea`, `read_projectile`, `ProjectileFile.normalize()` | `PROImporter` |
| `Creature` with `version: CreatureVersion { Bg1, Bg2, Pst, Iwd, Iwd2 }`, `read_creature`, `write_creature`; `Character { name, quick slots, creature }`, `read_character`, `write_character` | `CREImporter` |
| `Creature.attacks()` and `kit()`, which decode the file values; `CarriedItem`, which areas and stores use too | `IE_NUMBEROFATTACKS`, `IE_KIT`, `CREItem` |
| `Area` with `version: AreaVersion { V1, V91 }`, `read_area(reader, game: AreaGame)`, `write_area(area, game)`; `AreaGame { pst, iwd }` says which fields the same version has | `AREImporter`, `AUTOMAP_INI`, `INFOPOINT_DIALOGS`, `IWD2_SCRIPTNAME` |
| `door_flags_from_iwd2(u32)`, `door_flags_to_iwd2(u32)` | `FixIWD2DoorFlags` |
| `Wed` with `overlays`, `doors`, `wall_polygons`, `wall_groups`, `read_wed`; `Wed.door(name)` | `WEDImporter` |
| `SavedGame` with `version: GameVersion { Bg1, Bg2, Tob, Iwd, Iwd2, Pst }`, `read_saved_game(reader, game: SaveFeatures)`, `write_saved_game(game, features)`; `SaveFeatures { ee, sound_folders, kill_vars, beasts }` | `GAMImporter` |
| `WorldMap`, `read_world_maps -> Vec<WorldMap>`, `write_world_maps([WorldMap])` | `WMPImporter`, one call per file |
| `Store` with `version: StoreVersion { V0, V1, V11, V9 }`, `read_store`, `write_store`, `Store.normalize()` | `STOImporter` |
| `Dialog` with `states` and `transitions`, `read_dialog(reader, pause: bool)`; `split_commands(text: [u8]) -> Vec<Vec<u8>>` | `DLGImporter`, `GetStrings` |
| `WindowPack`, `WindowLayout`, `ControlLayout` with `kind: ControlKind`, `read_windows` | `CHUImporter` |

`Bg1` and `Bg2` creatures have the same signature. As in C++, the byte that says how effects are stored tells them apart.

## Settled by the tests

The tests compile only with these names. `blood/formats/dump_tests.blood` uses every field, so it is the list of all of them.

- **Fields** have the names, order and integer sizes of the layouts in `make.py`: a dot is a struct inside (`rest.texts`), a number an entry of a `Vec`. `res` is `ResRef`,
  `var` and `text24` are `VarName`, other `text` and `bytes` are `Vec<u8>`, `point` is `Point`, `region` and `box` are `Region`. A field that a version does not have is 0 or empty.
- **Shared structs:** `Effect`, `CarriedItem`, `QuickSlots`, `Creature`, `PartyMember` for `party` and `others`, `SavedPlace`, `SavedVariable` (`Variable` is taken by `spawn.blood`).
- **`Option`:** the `creature` of an actor and of a `PartyMember`, and the `area` of a projectile. `maze` is `Option` in `SavedGame`.
- **`normalize`** changes the value in place. `Item` and `Effect` have to know their version for it. `ItemAbility.ammunition() -> u32` gives the `ProjectileQualifier`.
- **Effects:** `EFF V2.0` is version 2 and any other file version 1, as in C++, but one that begins with `EFF ` and another version is refused. In `normalize`, the variable name is
  emptied if the effect has none.
- **`Creature`** has the raw `attack_rate` and `kit_value` behind `attacks()` and `kit()`. `iwd2_pages` are the 75 pages of IWD2: 7 classes with 9 levels, 9 levels of domains, innate, song, shape.
- **`WallPolygon.shape(pst) -> Option<shape>`** gives `flags`, `base: Option<(Point, Point)>` and `vertices`, as C++ makes them: nothing for less than 3 corners or an empty frame.
  The doors have the numbers of their polygons as `open_polygons` and `closed_polygons`.
- **`Dialog`:** `states` with `first_transition`, `transition_count` and `trigger`, `transitions` with `trigger` and `actions`, all of them split commands, and `order`. Without its flag, a text
  or journal entry is 0xffffffff, and a trigger or action empty. The trigger -1 of a state is the first one, as in C++.
- **`ControlKind`:** `Button`, `Progress`, `Slider`, `Edit`, `TextArea`, `Label`, `ScrollBar`, each with its struct, and `Unknown(u8)`.

What the C++ writers put into bytes that are not fields:

- Creatures other than IWD2 have the armor class twice, at 0x46 and 0x48. The second one is the field.
- The header of a PST area has 0xffffffff at 0xc4.
- After the 9 familiars comes the place of the end of this section, then 324 zeros. IWD2 has 4 more zeros at the end of the file.

Where a file saved by C++ is not taken as it is:

- **Tiles of areas:** C++ reads entries of 104 bytes and writes 108, so areas are saved without tiles.
- **Other characters of IWD2:** C++ counts them but does not write them, so they are removed before the game is saved.
- **CHR of PST and IWD2:** C++ writes a wrong place of the creature (104 for 108, 540 for 548). T187 corrects it, and removes 8 bytes of IWD2.
- **Doors of IWD2:** T190 expects zeros where C++ wrote the late fields of D62.
- **Regions of IWD:** C++ also saves the talk position, dialog name and dialog of a region at the wrong place. The bytes still come back identical.
- **Windows:** 7 windows stop C++, as the demo game does not have their font or picture. T201 checks only that they are read. The frame of a text area with a scrollbar is not
  compared, as C++ joins the two.

## Decisions

- **How C++ is compared.** `FormatVectors.h` runs each fixture through the importer of a live demo game.
  - Formats without a writer: it prints every field of the C++ object. The Blood test normalizes its value and prints the same lines.
  - Formats with a writer: it saves the object again with `UseAsLibrary` and commits the result in `formats/expected/`. Blood has to read that file and write it back identically,
    and has to read the same values from it as from the fixture, apart from the fields that the rules of WS-11 change, which the test lists by name.
- **Independent values.** `make.py` gives every field another value and prints a list of field and value to `<fixture>.txt`. The Blood tests compare all fields with that list, so
  two fields that are swapped are noticed even if C++ swaps them too.
- **Each game in a process of its own.** The C++ importers keep game flags in `static` variables, so every version runs in a child process with `InChild`.
- **Limits.** Counts are checked against the size of the file before memory is reserved, so a count of 4 billion fails without an allocation.
- **No derived headers.** `bind.Pack`, which `ws-06-game-formats.md` suggests, is not used if fields are read in order with `Reader`: names, versions and signed values need code anyway.

## Risks

- The C++ writers need live objects. If a version cannot be saved with the data of the demo game, its vector is a dump of the fields, and `design.md` says so.
- The generated files have the layouts that the C++ code reads. A mistake that C++ makes with files of the original games is not noticed without such files.

## How to run

The C++ side is built once and then only the program for the vectors is compiled again, once per round:

```sh
cmake --build build/blood-check/cpp --target blood_vectors
```

These do not depend on each other, so they run at the same time:

```sh
blood check
blood lint
blood test --guard
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
xvfb-run -a ctest --test-dir build/blood-check/cpp --output-on-failure -j4   # once, at the end
```
