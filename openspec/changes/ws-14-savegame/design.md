# Design

Why and what: `proposal.md`. This file has the whole workstream in two stages, and stage 1 in slices.
No signature here was compiled, and no defect was run. What was not read is at the end of "Risks".

## Code changes

| Package | What comes | Stage |
|---|---|---|
| `gemrb.world` | `actor_writer.blood`, `area_writer.blood`, `game_loader.blood`, `game_writer.blood`, `saved_areas.blood` | 1 |
| `gemrb.world` | the fields that the live world dropped and a save needs (see "Data model") | 1 |
| `gemrb.res` | `read_archive` and `SavedMember` in `sav.blood`, in place of `unpack` | 1 |
| `gemrb.formats` | the real time of PST in the GAM writer | 1 |
| `gemrb.save` | the list of saves, slots, writing and deleting folders, pictures, dates. Its first capabilities: files and the clock | 2 |
| `gemrb.world` | NPCs that become stronger, `can_save`, `update_world_map` | 2 |

## Data model

```blood
// gemrb.res
/// A file of a saved game, as it is in its archive.
pub struct SavedMember { pub name: str, pub size: u64, pub packed: Vec<u8> }

// gemrb.world, new fields of World
/// The changed areas and stores, by their lower case file names. They are what C++ has in its cache folder and in the SAV of the loaded game.
pub saved_files: Map<str, gemrb.res.SavedMember> = Map.new()
/// default.toh and default.tot
pub custom_strings: gemrb.formats.CustomStrings = gemrb.formats.CustomStrings.new()
/// The bytes of the texts of notes that a file gives by number, for PST. WS-16 fills it with `texts`. Without an entry the note is written empty.
pub note_labels: Map<u32, Vec<u8>> = Map.new()

// gemrb.world, what goes in and out
pub struct SavedWorld {
    pub game: gemrb.formats.SavedGame
    /// One or two, with the names of their files at the caller.
    pub maps: Vec<gemrb.formats.WorldMap>
    pub files: Vec<gemrb.res.SavedMember>
    pub strings: gemrb.formats.CustomStrings
}
```

What the live world dropped, and where it goes (slice 2 if nothing else is said):

| Value | C++ | Blood now | Change |
|---|---|---|---|
| tiles of an area | `PutTiles`, 2484 | not kept | `Area.tiles: Vec<gemrb.formats.AreaTile>` |
| trigger value of a region (D65) | not written | not kept | `Region.trigger_value`, as Blood writes it |
| first frame of an animation (D68) | written as 0 | set to 0 when it starts | `LiveAnimation.start_range` keeps that of the file |
| sound, place and dialog of a region in IWD and IWD2 (D72) | written to the wrong place | only kept with INFOPOINT_DIALOGS | always kept. Using them keeps its condition |
| sounds of a door from `defsound.2da` | written empty if they are one of the default ones (1920 to 1932) | overwritten by the default | no field: `file_door` compares with the defaults too |
| `locked_text` 0, the flag for doors outdoors, the switches of IWD2 | see `PutDoors` | changed at loading | only keep what C++ turns back. What C++ writes as changed stays changed |
| real time of PST | `PutHeader` of GAM, 765 to 855 | `c.gap(64)` | slice 3, in `formats/saved_game.blood` |

### Files of the game in memory

C++ unpacks the SAV into the cache folder, leaves the areas in the SAV of the loaded game, and finds all of it as resources. In Blood:

- `load_area` and `load_shop` look for `<name>.are` and `<name>.sto` in `saved_files` first, then in `Resources`. Lower case names.
- Dropping an area and saving a store put a member there. Nothing else does.
- An area with AF_NOSAVE takes its member away when it goes (`Interface.cpp:3760`). The member stays while the area is loaded, as the file in the cache does, and is written over when it goes.
- `saved_files` uses `shift_remove`, or the order of the map is broken. The archive sorts anyway.
- `SavedExtension` of C++ lets `.are .sto .wmp .blb .tot .toh` through. Blood keeps the first two and the last two, which become `custom_strings`. Other members are left out with a line in the log: no original game has any.

## Interfaces to later workstreams

| To | Through | What crosses |
|---|---|---|
| WS-13 | `save_all`, event `Autosave` | the actions that save and load only report. The automatic save of a journey is reported before its orders run, as WS-11 decided, so they may have run when it is read |
| WS-15 | `gemrb.save` (stage 2) | the list of saves with pictures, dates and slots, `can_save`, save, delete |
| WS-16 | `read_saved_world`, `load_game`, `enter_game`, `save_all` | the start of any game: `read_saved_world`, `load_game`, `enter_game`. Encoding, screen size, `texts`, `note_labels` and the clock come from there |
| WS-16 | `update_world_map` (stage 2) | the change to the map of an expansion |

## Comparison with C++

**How C++ writes.** `DoSaveGame` (`SaveGameIterator.cpp:385`): `Interface::SwapoutArea` for each loaded area, the last one first (`AREImporter::GetStoredFileSize`, then `PutArea`), `GameData::SaveAllStores` (`PutStore`), `Interface::WriteWorldMap` (`PutWorldMap`), `Interface::CompressSave` (`AddToSaveGame`), `Interface::WriteGame` (`PutGame`, which writes each member with `CREImporter::PutActor`), then the pictures.
`GetStoredFileSize` has to run first each time, as it sets the offsets.

**What the generator does.** It starts a world with `StartWorld(seed)`, which fixes the clock and the random numbers, and calls these functions of the engine, not copies of them. It writes the **unpacked** files to `gemrb/tests/resources/world/saved/<case>/`, where they are committed, and one line for each file in the section: name, size, hash. So `vectors_e2e.py` sees a change of a file through its line.

**How Blood compares.** The test makes the same state, writes the file and calls `assert_same_file(title, got, wanted)`: both lengths and the first offset that differs, with the bytes around it. Never the packed bytes: the two versions of zlib need not agree. A member that was only copied keeps its packed bytes, and there the test compares these.

| Differs by | In | What the test does |
|---|---|---|
| the order of a hash table or folder | members of a SAV; local variables in a CRE (`PutVariables`, 2560) | sorts the members. Creatures of the vectors have one local variable at most |
| the clock | real time in the GAM | the generator has a fixed clock, the test sets `game.real_time` |
| the screen | `view_position` of a member, place minus half the screen (`GAMImporter.cpp:875`) | the test gives `control.viewport` the configured size of the generator |
| `UseAsLibrary` | `view_position`, `first_apply` and `parameter5` of an effect | sections of this workstream run with it off, as `StartWorld` does. The files in `formats/expected` were made with it on, so they are not used for bytes here, but the functions that made them are |
| random numbers | creatures: colors, saving throws, next comment; stores: random things | only the colors are written. The seed is the same on both sides, as in all sections |
| zlib | the SAV | see above |
| D62 to D73 | the fields of each row | see below |

**D60 to D73 were decided in WS-06:** Blood writes what is right, C++ keeps its defect. D60, D61, D67 and D69 change nothing that is written here. Before comparing, the test gives exactly these fields the value of C++, each with its number, in one function `as_cpp(file)` in `saves_tests.blood`:

| Id | Field |
|---|---|
| D62 | name and dialog of a door of IWD2: 8 bytes too late |
| D63 | the unknown bytes of a store |
| D64 | the saving throw for half and the levels of an effect, and the variable flag of one of version 1 |
| D65 | the trigger value of a region |
| D66 | the unknown numbers in the spell lists of IWD2 |
| D68 | the first frame of an animation is 0 |
| D70 | the place of the creature inside of a CHR: PST gives 0x68 for 0x6c, and IWD2 writes 8 zeros more in front of it than its place says |
| D71 | a tile has 108 bytes instead of 104, so all offsets behind it move |
| D72 | sound, place and dialog of a region of IWD and IWD2 |
| D73 | the capacity of a store of PST |

D71 moves offsets, so those cases have areas without tiles, and one case with tiles compares the tiles alone. Everything else has to be equal. A field that is not in this table is no known difference: stop and report.

**Without an installed game.** `gemrb/tests/resources/saves` has one save, `0 - bg1`. Its GAM, WMP, SAV and stores can be read, and its GAM goes into T848. Its areas cannot live, as their WED and TIS are in the game. The fixtures of `formats` have creatures, characters and areas of all five families and GAM files of seven, and the areas load with the WED of the demo, as the generator of WS-06 does it. So creatures, areas, games and stores of **every** game are covered here. What waits for an installed game: whole saves of that game, with the tag `game` (stage 2), reported as not verified.

## Files of the user

For stage 2. What C++ does is in D1196 to D1200: it deletes first, writes then, and looks at no result. The rule for Blood is that **at each moment one complete save of the slot is on the disk**:

1. `can_save`, then collect all files in memory. Nothing has touched the disk. If memory or a value is the problem, it ends here.
2. Write them to a new folder beside the others, `.<slot>.tmp`. A name that begins with a dot is no slot, for C++ too (`IsSaveGameSlot`, 219). Left from an earlier crash, it is removed first.
3. Each write, `sync` and `close` is checked, then the folder is synced. On a failure (full disk, no right, cut off) the new folder goes, the older save stays, and the player gets "cannot save".
4. The older folder is renamed to `.<slot>.old`, the new one to its name, and the parent is synced. `exchange` of `std.sys.Fs` does it in one step, where the file system has it.
5. The older folder goes last. At the next start, `.<slot>.old` without `<slot>` is renamed back.

Quick saves move on the same way, and only after step 3.

**Names.** The player types the name of a save, and it becomes a folder. Stage 2 refuses nothing that C++ can write, but `/`, `\`, control bytes and a name of only dots cannot be parts of a folder name: they become `_`. So the folder of each other name is the same as in C++. The same function serves `WriteCharacter`, whose names of files the player types too. Only folders that are listed by their number are ever deleted, never a path made from a name, and a link is removed and not followed.
Names inside of a SAV may have directories: `read_archive` takes the last part, and nothing is written from them.

**Tests.** `SimFs` of `std.sim` has a full disk, errors of a write and a crash (`SimFsFaults`, `sim_fs_crash`). A test lets each single write fail and crash, and looks for a complete save each time.

## Stages

### Stage 1

Load a saved game into the live world and collect the live world again: actors, areas, the game with stores, maps and custom strings, the archive, and dropping areas. Four slices, below.
C++: about 4.0k lines, of which the layout is done since WS-06. Blood: about 1750 lines without tests.

### Stage 2

- **C++:** `SaveGameIterator.cpp` (719), `SaveGame.h` (76), `SaveGameMgr.h`, `Interface.cpp:3785` to 3830 (`WriteCharacter`), 2644 to 2670 (`UpdateWorldMap`), `Game.cpp:909` to 965 (`CheckForReplacementActor`), `Actor::CopyPortrait`, `BMPWriter.cpp` (56). About 1.1k lines. Blood: about 900.
- **Slices, as a proposal:** *list* (slots, names, dates, pictures; `gemrb.save`), *writing* ("Files of the user", quick and automatic saves, deleting), *rules* (`can_save` 455 to 553, NPCs by level, familiars, characters as files, the encoding left at `actor_loader.blood:80` if slice 3 did not close it), *games* (`Test_SaveGame` with the tag `game`).
- **Files of a save:** `<9 digits>-<name>` in `SavePath/SaveDir`, with `<game>.gam`, `.sav`, `.bmp`, `PORTRT<n>.bmp` and one or two WMP files.
- **Defects:** D1196 to D1202.
- **At its end** `git grep -n 'shortcut:.*WS-14' -- blood` gives nothing.

**Why two and not three.** Three would put "writing" on its own. It is about 300 lines and has no other reader than the list. Why not one: stage 1 alone is four slices with the vectors of all games.

## Inherited obligations

"Dropped" has its reason. A place that several lists name has one row.

| Item | From | Where |
|---|---|---|
| `git grep 'shortcut:.*WS-14'` gives nothing | plan | end of stage 2, its gate |
| collecting the live state | plan, `blood/AGENTS.md:316`, ws-06 proposal 5 and 48, `ws-06-game-formats.md:20`, ws-11 proposal 183, ws-11 design 93 | slices 1 to 3 |
| the SAV archive | same | slice 4 |
| TOH and TOT of custom strings | plan, `ws-04-text-tables.md:21`, ws-04 proposal 51 | slice 3, in the archive in slice 4 |
| `DelMap`, `MAX_MAPS_LOADED`, `World.areas` only grows | plan, `blood/AGENTS.md:490`, `next-stage.md:39`, `handover-stage13.md:88`, `log.md:48`, ws-11 design 89, 1936, 2207, ws-11 proposal 238 | slice 4 |
| who calls `exit_spawns` | ws-11 design 1951 | slice 4, `drop_area` |
| the familiar who comes to the protagonist | plan, ws-11 design 89, 2207 | slice 4 with D1192. Open point 3 is about its area |
| saved areas (`SaveGameAREExtractor`), choice of files | plan, ws-11 design 93, ws-03 proposal 38 | slice 4. The class itself is dropped: the members are in memory |
| the progress bar while loading | ws-03 proposal 38 | stage 2 gives no numbers: loading from memory has one step. Dropped for the world. WS-16 draws the bar |
| the list of extensions of a saved game | ws-02 proposal 47 | slice 4 ("Files of the game in memory") |
| traps in a saved area | plan, ws-11 design 1910 | slice 2, T846 |
| save flags turned back | ws-11 design 1337 | slice 1, `file_effect` |
| which effects a save keeps (`EffectList.saved`) | ws-12 design 50, 210 | slice 1 uses it |
| buttons of a character | ws-11 design 1174 | slice 1, T843: the row of buttons is written as it is |
| `CheckForReplacementActor`, `npclevel.2da` | plan, `world/game.blood:33`, `world/party.blood:571`, `review-stage5-2.md:65`, ws-11 design 93, 1027, 1962 | stage 2. It changes who comes back and no save, and nobody waits for it |
| T628 drops `ar0110` itself and takes the file again | plan, `tick_tests.blood:1055`, ws-11 design 2105 | slice 4: those lines of the test go |
| members in each area in the vectors, or C++ drops it | `WorldVectorsTick.h:763`, ws-11 design 2089, 2161 | no change: the sections stay as they are. Slice 4 adds its own with areas that go |
| `ExitSpawn` in each tick, `DelMap` skips an area (point 6 of "Unsure") | plan, `ws-11-world.md:77`, ws-11 design 2192 | slice 4, D1191 and D1190 |
| `change_map` with `forced`, and `pub` | plan, `blood/AGENTS.md:491`, `next-stage.md:40`, `review-stage13-1.md:44`, `ws-16-interface-core.md:112`, ws-11 design 1938 | slice 3, `enter_game`. WS-16 calls that |
| `game.beasts` of PST with 260 entries | plan | slice 3: `load_game` fills it up, and the writer gives 260 |
| names that are not UTF-8 | plan, `world/actor_loader.blood:80` | slice 3, `load_character` gets the encoding |
| the other fields of a saved game in tests | `testkit-world/demo_game.blood:75` | slice 3: `new_game` uses `load_game` |
| the event `Autosave` comes before the orders | `log.md:44`, ws-11 design 709 | stage 2 writes the save. Here only recorded in "Interfaces" |
| `SetMasterArea` and the like as public fields | "Boundaries" of ws-11 | nothing to do: `load_game` sets the fields |
| services for WS-12 and WS-14 are enough | `review-stage6-1.md:99` | checked while planning: yes |
| `Test_SaveGame` with the tag `game` | plan, `02-test-parity.md:197` | stage 2 |
| the round trip of the demo | plan | slice 4, T858 |
| bytes equal to C++, else ask | plan | "Comparison with C++", and the open points |
| lines that only name the workstream or its place in the order | `03-phases.md:9, 45, 139`, `README.md:79, 140`, `ws-15-gui-scripts.md:3`, `ws-16-interface-core.md:3`, `ws-11` proposal 5, `blood/save/save.blood:5` | nothing to do. The last one goes with the first code in stage 2 |

## Risks

- **Slice 2 is the riskiest.** Loading an area changes many values. Each value that is changed and written needs its way back, and only the vectors show them all. The test coder runs the five areas first and lists what differs, before the code.
- **Dropping areas changes existing tests**, as `update_game` now takes areas away. Any test that ticks with two areas and nobody in the second one changes its result. See "Older tests that change" in slice 4.
- **A creature of IWD2** has other rules in nearly each part (spells, equipped weapon, scripts, feats).
- The bytes of `PST` and `IWD` are compared with what C++ writes, and not with what the original engines write.
- Blood 0.0.23 refuses a view that is kept over a call of a service. Each collector copies what it needs (`let .Some(actor) = ... ; let base = actor.base.clone()`) and then calls.

**Not read:** `Actor::CopyPortrait`, `BMPWriter.cpp`, `savegame.2da` of the games, the scripts for the load and save windows, and how WS-15 will name its functions. For stage 2. Of stage 1, `AREImporter.cpp:1480` to 1625 (tiles and effects at loading) was only skimmed.

## How to run

As in `migration/blood/stage.md`, "Commands". Vectors of one section: `only.py`. The header `WorldVectorsSaves.h` is included at the end of `WorldVectors.h`.

### Stage 1

`{files}` is `std.Log, gemrb.res.Resources`. `{all}` is `{files}, Effects, GuiRules`. `{tick}` is `{all}, Creatures, Scripts`. In `gemrb.world`, `fn` without a word in front is for the package.
The signatures were not compiled. The test coder of a slice writes them as stubs first, and writes here what changes.

| Slice | C++ | C++ lines | Blood, about | Files |
|---|---|---|---|---|
| 1 creatures | `CREImporter.cpp:503` to 617, 1817 to 2787, `EFFImporter.cpp:198` to 322 | 1210 | 480 | `world/actor_writer.blood` |
| 2 areas | `AREImporter.cpp:1677` to 2611, `Map.cpp:3120` to 3133 | 950 | 480 | `world/area_writer.blood`, changes in `area.blood`, `area_loader.blood` |
| 3 game | `GAMImporter.cpp:70` to 345, 365 to 1261, `STOImporter.cpp:257` to 370, `WMPImporter.cpp:184` to 398, `GameData.cpp:380` to 408, `Interface.cpp:862` to 880 | 1500 | 520 | `world/game_loader.blood`, `world/game_writer.blood`, `formats/saved_game.blood` |
| 4 areas that go | `Game.cpp:750` to 829, 1639 to 1646, `Map.cpp:2003` to 2055, 2586 to 2618, `Interface.cpp:3752` to 3783, 3908 to 3965, `SAVImporter.cpp` (128) | 380 | 270 | `res/sav.blood`, `world/saved_areas.blood`, `world/game.blood` |

The order is that of use: an area holds creatures, a game holds creatures, and an area that goes is saved first.

**Where stage 1 ends**

| To | Through | What crosses |
|---|---|---|
| stage 2 | `save_all` gives a `SavedWorld`, and `SavedWorld.archive` its SAV | nothing of stage 1 writes a file |
| stage 2 | `bring_back` in `party.blood` | NPCs still come back as they were |
| WS-16 | `load_game`, `enter_game` | who reads the files, and when |

**Vectors.** Sections at the end of `WorldVectorsSaves.h`, seeds 8701 to 8723. Existing sections are not repeated. These cover already: loading a creature (`creatures of <game>`), characters (`characters that the game keeps in`, `characters that come back to an area`), loading areas and spawns (`spawns of a file`, `areas that do not load`), `counters of the game`, `world maps`, `store ... in`, `moves to another area in`, `opcodes that set traps in`, `the bonus slots ... after loading (D959)`.
An input that reaches a D number is not drawn. What ends C++ goes to `BLOOD_ONLY` in `vector_sections_tests.blood`.

#### Slice 1: creatures

```blood
/// PutActor: what is written for an actor, with the version of the file he came from. None if there is no such actor.
pub fn World.save_actor(mut world: World, id: ActorId) -> Option<gemrb.formats.Creature> needs { std.Log, gemrb.res.Resources }

/// WriteChrHeader, and the creature behind it. None without personal stats.
pub fn World.save_character(mut world: World, id: ActorId, encoding: str) -> Option<gemrb.formats.Character>
    needs { std.Log, gemrb.res.Resources, gemrb.strings.Iconv }

/// PutEffects and PutEffectV2: an effect as it is in a file, in the version that all effects of the creature have.
fn file_effect(one: LiveEffect, version: gemrb.formats.EffectVersion) -> gemrb.formats.Effect

/// The things of a creature with their places in the file, which the column SAVEORDER of slottype.2da gives.
priv fn World.file_items(mut world: World, actor: ActorId) -> (Vec<gemrb.formats.CarriedItem>, Vec<u16>) needs { std.Log, gemrb.res.Resources }

/// Known spells and pages. IWD2 has numbers of its lists instead of names.
priv fn file_books(actor: Actor, version: gemrb.formats.CreatureVersion) -> (Vec<gemrb.formats.KnownSpell>, Vec<gemrb.formats.SpellPage>)
priv fn World.file_iwd2_books(mut world: World, id: ActorId) -> Vec<gemrb.formats.Iwd2Page> needs { std.Log, gemrb.res.Resources }

/// A quick slot block, for CHR and GAM.
fn file_quick(personal: PersonalStats, version: gemrb.formats.CreatureVersion) -> gemrb.formats.QuickSlots
```

What the collector turns back or has to know, each with its line in `CREImporter.cpp`:

- Hit points without the bonus: `world.hit_point_bonus(id, xp_level(false))` (2033 to 2037). Open point 2.
- Attacks: minus 2 for two weapons and minus `style_attacks` (`stats.blood:642`, now `priv`), only for members with a player class and not in IWD2. Odd numbers are `n / 2 + 6` (2080 to 2100).
- All books come in the order of the live book, so known spells are in the reverse order of the file that was read (2434). That is as in C++.
- The second number of a page (2454 to 2485) is the first one. Only for priests with a level of cleric or druid the bonus by wisdom is added, if the first number is not 0, and not in V1_1, in V1_2, and in V9_0 with the game type `how`.
- Spells of IWD2 (2586 to 2625): for each known spell its row in the list, how often it is memorized and how often it is ready. Of the two numbers behind them a domain has 0 and 0, and only sorcerers, bards and shapes have a second one, at most as high as the first.
- Things (1941 to 2010): the slots by SAVEORDER, the bit for magic things of IWD (`MAGICBIT`), and two masks: `UNDROPPABLE - 1` for BG and PST, `ACQUIRED - 1` for IWD and IWD2. "Cespenar" gets the second one. Open point 6, port as it is.
- The equipped weapon of IWD2 is doubled for 1 to 3 (1966). The loader halves it.
- Effects: `EffectList.saved`, then `file_effect`. In version 2 the save type with SF_IGNORE_DIFFICULTY or SF_LIMIT_EFFECT_STACKING loses the second and gets the first, `first_apply` is 0, and an effect with the mark of a variable or the opcode 187 has its name in upper case and no resources. In version 1 (BG1 and PST without variables) the save type is written as it is in the live effect, and the resource always. The upper half of the timing is 0 in both (open point 12). IWD2 writes the signature `EFF V2.0` in front of each effect, all others 8 zeros.
- Variables are effects with the opcode 187 at the end (2542). They have 8 zeros in front also in IWD2: the field `Creature.variables` of `gemrb.formats` says how many of the last effects they are. If there is one, or any effect with the opcode 187, the effects are of version 2, also in BG1 and PST. `write_creature` takes the version of the effects of BG1 from the version of the creature, so such a creature is given as `.Bg2`. A variable whose effect with the same value still waits in the list is not written again (2544 to 2563).
- **D1203:** the number of entries is that of the entries. C++ takes all waiting effects with the opcode 187 from the number of variables (1919 to 1932, 2722) and writes both.
- **Open point 9, as in C++** (508 to 537): a CHR of BG1 or PST with a local variable has its effects in version 1, the variable behind them in version 2, the flag 0 for the version, and in the header the size that it would have with 264 bytes for each effect. `write_creature` needs the version of each effect for it, and `Character` a field for what the size is too large by. An effect with the opcode 187 without a variable makes the size too large in the same way. That was only read.
- Scripts, dialog `NONE` for V1_0 without one, `ignoredFields` from `SavedFields`.
- Recovery of morale in IWD2: the low byte of the stat, divided by 60 (2226, open point 10).
- Names of a CHR: `VarName.from_field` after `encode`. `VarName.new` and `from_bytes` take the spaces out. The folder of the sounds is in lower case.
- SPECIFICS and AREA of IWD2 are "None" without a script, and the other five are empty.
- Nothing tells the game `how` from `iwd` in `Rules` but a feature that only one of them has, as SELECTIVE_MAGIC_RES.
- Morale recovery and colors of `fill_stats` have their way back: compare it line by line with 2012 to 2431.

Steps: add the collector with the plain header of BG first, then PST, IWD, IWD2. `write_creature` changes only for `variables` and open point 9.

**Defects:** D1203. D1204 and D1205, whose code comes with slice 2. Open points 2, 6, 11 and 12 stay as in C++.

**Files for the coders**

- Test: `blood/e2e/FormatVectors.h:556` to 640 (`LoadActor`, `SaveActor`, `Save`), `WorldVectors.h:585` to 660 (`StartWorld`, `CreatureOf`), `CREImporter.cpp:1817` to 1940, `blood/world/actor_loader_tests.blood:1` to 140, `blood/formats/area_tests.blood:60` to 120 (the form of a comparison).
- Implementation: `CREImporter.cpp:503` to 617 and 1817 to 2787, `EFFImporter.cpp:198` to 322, `blood/world/actor_loader.blood` completely, `blood/formats/creature.blood:20` to 200 and 600 to 660, `blood/world/stats.blood:60` to 90 and 640 to 660, `blood/world/effects.blood:255` to 275.

**Older tests that change:** none.

| Section | Seed | Inputs, and what a line has | Scenario |
|---|---|---|---|
| `saved creatures of <game>` | 8701 to 8705 | the creatures of the fixtures, loaded and saved at once | T840 |
| `saved creatures that changed in <game>` | 8706 to 8710 | the creature of the fixture with other stats and things in each slot, and bare ones with books, one effect of each timing, one local variable, other attacks, and members. The comments of `WorldVectorsSaves.h` have the order of the inputs | T841, T842 |
| `books of a saved creature in how` | 8708 | slots without the bonus by wisdom | T841 |
| `a variable beside an effect that stores another one in <game> (D1203)`, in `known_differences_world.txt` | none | what C++ counts and writes | T841 |
| `exported characters of <game>` | 8711 | each CHR with other buttons, and a line for it with a local variable (open point 9) | T843 |

#### Slice 2: areas

```blood
/// PutArea after ConsolidateContainers: what is written for an area.
pub fn World.save_area(mut world: World, id: AreaId) -> Option<gemrb.formats.Area> needs { std.Log, gemrb.res.Resources }

/// LoadArea from bytes, for a saved member and for tests.
fn World.load_area_from(mut world: World, name: gemrb.strings.ResRef, move data: gemrb.formats.Area) -> AreaId needs { Creatures, GuiRules, Effects, std.Log, gemrb.res.Resources } fails { AreaError }
```

`load_area` becomes: the loaded one, or the file, then `load_area_from`. Slice 4 puts the saved member before the file.

The other functions are up to the coder. `World.note_labels` has the texts of the notes of PST by their number, as bytes, and the tests fill it. `Region.trigger_value`, `LiveAnimation.start_range` and `Area.tiles` are there with a default, and nothing fills them yet.

**What loading changes and saving writes**, with lines of `AREImporter.cpp`. The areas of the five games and of the demo were loaded and saved by C++ and each field was compared. A field that is not here comes back as it was.

| Part | The saved file has | Lines |
|---|---|---|
| before all | no empty piles (`clean_piles`, `Map::ConsolidateContainers`) | 1677 |
| header | the time of the game as the time of the last save. The script is slot 7 of the area, and its own name if it was empty in IWD, HoW and IWD2. Reverb 255 is 0. 0xffffffff as the extra word of PST | 1496, 1792 to 1875 |
| rest | at most 10 creatures as their number | 518 |
| actors | the order of the area. Their own name, flags 0, home as destination, "spawned" only 0 or 1, no dialog and no scripts (both are in the creature) but SPECIFICS, all six for creatures of IWD2. `*` in place of the first letter of the script name, upper case, only if the effects of a creature of BG are long (V1_1, here `CreatureVersion.Bg2`, also in the world of BG1). Everybody is inside of the file | 2199 to 2272 |
| who is left out | members and, except in IWD2, those that the game keeps. Who waits for his removal, summoned and dead ones are written | `Map.cpp:178` |
| doors | DOOR_TRANSPARENT in an area outdoors. IWD2 has its flags turned back. The default sounds are written empty. The text for a locked door is -1 if it was 0 | 991, 1876 to 1966 |
| regions | the destination in upper case, no sound without its WAV, no fields for talking without INFOPOINT_DIALOGS (BG1). The one corner of a region without an outline. D65 and D72 | 536 to 660, 2102 to 2157 |
| containers | names of things in upper case, flags below ACQUIRED. A new pile has the place to launch -1,-1, which `pile_at` of Blood leaves at 0,0: to correct there | 2026 to 2100, `Highlightable.h:32` |
| variables | names in upper case | 2319 to 2330 |
| animations | the order by height, as in the live area. The flags and the height as before loading. The first frame is the random one. The last unknown number is 0. D68 | 1168 to 1212, 2273 to 2306 |
| ambients | those with IE_AMBI_NOSAVE are left out | 2331 |
| notes | BG and IWD: location 1, a running number from 11. PST: 500 bytes of text, the place on the small map plus a half, and also the notes of `autonote.ini` with their text | 2359 to 2403 |
| traps | the reverse order of the list, kind plus 1, `TRAPBOOM` has the frequency 1, duration 1, target 200, the slot of the owner minus 1 and else 255. Effects through `EffectList.saved` and `file_effect`. D1206 | 2436 to 2476 |
| tiles | name, WED name and flags, and 0 for the rest. Open point 13 | 2484 to 2500 |
| spawns | open point 1 | 2158 |

**Corrections in slice 2**

- **D1204:** `file_creature` writes long effects for an exported character as for a saved game, so the parameter `exported` and `counts_long_effects` of `Character` go. The signature stays `CHR V1.0` for BG1, although the creature is then a `.Bg2` for the writer: `write_character` has to know that, or it writes `CHR V2.0`.
- **D1205:** divide `IE_MORALERECOVERYTIME` by 60 before it is cut to a byte.
- **D1206:** a trap that came from a file is saved in the states `New` and `Travelling` too. Another projectile that flies is not (T846 has one), so the projectile needs a mark from `load_trap`.
- **D1207:** `load_area_actor` keeps the margin 0 for somebody of IWD2 with the flag 8. The flag itself must not be written back, as C++ makes its owner hostile at each loading with it (1136).

Collect with `area` copied in parts, never with a view over `save_actor`.

**Defects:** D1206 and D1207, and from slice 1 D1204 and D1205 (see "Corrections in slice 2"). Open points 1 and 13 to 15.

**Files for the coders**

- Test: `FormatVectors.h:590` to 625 and 800 to 930 (areas of all games as `AR0100`), `WorldVectors.h:615` to 630 (`DemoArea`), the section `opcodes that set traps in` of `WorldVectorsOpcodes.h:4970`, `blood/formats/area_tests.blood:50` to 130.
- Implementation: `AREImporter.cpp:1677` to 2611 and the loaders beside it where a value differs, `blood/world/area_loader.blood` completely, `blood/world/area.blood:1` to 330, `blood/formats/area.blood:60` to 320, `blood/world/container.blood:100` to 120 and 210 to 225.

**Older tests that change:** those that build a `Door`, `Region` or `LiveAnimation` by hand, if a new field has no default. Give each one a default.

| Section | Seed | Inputs, and what a line has | Scenario |
|---|---|---|---|
| `saved areas of <game>`, `<game>.are` | 8712 | the areas of the fixtures without tiles, loaded and saved | T844, T847 |
| `saved areas of demo`, `ar0100.are`, `ar0110.are` | 8712 | the areas of the demo with their scripts | T844, T847 |
| `saved areas that changed in <game>`, `changed_<game>.are`, for bg2, iwd, iwd2 and pst | 8713 | the area of the game without actors and with other values in each part, piles, notes, fog and a variable | T845 |
| `traps in saved areas of <game>`, `traps_<game>.are`, for bg2 and iwd2 | 8714 | 7 traps of members, a neutral one and nobody, with 0 to 4 effects, and one that flies. Then loaded, updated 3 times and saved again | T846 |
| `who is in a saved area of <game>`, `people_<game>.are`, for bg2, iwd2 and pst | 8715 | a member, a kept NPC, a familiar, a summoned one, dead ones, each in turn, then all | T847 |
| `an exported character with a local variable in <game> (D1204)`, for bg1 and pst, in `known_differences_world.txt` as all with a number | none | the header of C++, and the creature as a saved game has it | T843 |
| `the recovery of morale in IWD2 (D1205)` | none | numbers before and after saving | T841 |
| `an actor with a variable beside an effect that stores another one in a saved area (D1203)` | none | C++ ends by its assertion (2211) | T847 |
| `traps of an area that has just been loaded (D1206)` | none | how many are saved after 0 to 3 updates | T846 |
| `the tiles of a saved area`, in `world.txt` | none | each tile before and after | T844 |
| `somebody whom an area of IWD2 has enabled (D1207)` | none | who goes at the first and the second loading | T847 |

The traps of the fixtures are not in the files of C++ (D1206), so T844 takes them out after it has looked at them. The fixture of IWD2 runs with the engine of the demo and the features of IWD2, as C++ divides by 0 with the files of IWD2 while it loads that creature. So its area gets no script of its own, and the creatures have the bits of no class. The tests undo both.

#### Slice 3: game

```blood
/// LoadGame: replaces game, areas, actors, stores, maps and changed files. All is parsed already, so nothing fails from here on.
/// Members whose creature is missing are left out.
pub fn World.load_game(mut world: World, move saved: SavedWorld, encoding: str) needs { Creatures, GuiRules, Effects, std.Log, gemrb.res.Resources, gemrb.strings.Iconv }

/// What HandleFlags does for a game that starts: slots without holes, then the area of the first selected member.
pub fn World.enter_game(mut world: World) needs { Creatures, GuiRules, Effects, std.Log, gemrb.res.Resources } fails { AreaError }

pub fn World.change_map(mut world: World, id: ActorId, forced: bool) needs { ... }   // as now, but pub

/// PutGame. The world keeps running.
pub fn World.save_game(mut world: World, encoding: str) -> gemrb.formats.SavedGame
    needs { std.Log, gemrb.res.Resources, gemrb.strings.Iconv }

/// PutStore: the store as it is in a file.
fn Shop.saved(shop: Shop) -> gemrb.formats.Store

/// PutWorldMap
pub fn World.save_maps(world: World) -> Vec<gemrb.formats.WorldMap>

pub fn World.load_character(mut world: World, data: gemrb.formats.Character, encoding: str) -> ActorId
    needs { std.Log, gemrb.res.Resources, Effects, GuiRules, gemrb.strings.Iconv }

/// The same without Iconv, which only a test itself can provide. A helper of the older tests makes characters with it.
fn World.make_character(mut world: World, data: gemrb.formats.Character, name: str, sound_folder: str) -> ActorId
    needs { std.Log, gemrb.res.Resources, Effects, GuiRules }
```

Loading (`GAMImporter.cpp:70` to 345, 365 to 560):

- `load_game` takes what `read_saved_game` gave. `read_saved_world` of slice 4 parses the GAM, the WMP, the archive and the custom strings before, with its error. That is D1193.
- **Random numbers:** each member, and then each other one, draws when his creature is made, as `load_actor` does: the next comment (100 plus 0 to 350), the five saving throws, then what his colors and things need. Joining the party draws nothing. So the demo draws nothing, and the line `draws` of each game has the number.
- Order: clear (`areas`, `actors`, `shops`, `paths`, `sounds`, `events`, `next_projectile`, `saved_files`), the fields of the game, members with `load_character`, their places and statistics, the others, variables, `var.var` for GLOBAL (only if the game begins) and KAPUTZ, `CHAPTER` if it is missing, the journal, maps, files, custom strings. Keep the order of the random numbers: look at the trace of the generator.
- `ResolveItemExpiry` (`Game.cpp:295` to 305) after the members, with the hour of the game.
- A member who has only the name of a creature file is loaded with `Creatures`. One whose creature cannot be read is left out (D1194).
- `beasts` is filled up to 260 for games with the bestiary. The real time is taken for all games, also PST (D1212).
- The current area comes from `STARTARE`, and then, except in PST, from the member whose slot is the one of `viewed_by` (179). In IWD2 the others of the file are kept too (D1213).
- All places for the way back are loaded (D1209), and the variable of PST loses the space in its name (D1210).
- While the members are loaded, `GetGame()` is still the old game: its hour counts for the things, and its mode Heart of Fury. So the new time and `hard_mode` come after the members, or the creatures of a game in this mode are changed again (`Actor.cpp:10641`). `ResolveItemExpiry` comes then.
- The reader keeps the space in the name of the variable of PST, so `load_game` takes it out with `VarName.from_bytes`.
- A quick slot without a thing gets the ability 0xffff, and a thing with the ability 0xffff gets 0 (SanityCheck, 309). Innate abilities and songs of IWD2 fill the empty places of the quick spells (388 to 407).
- A name that is not in the encoding is kept as far as it can be read, with a line in the log. This closes the shortcut at `actor_loader.blood:80`.

Saving (568 to 1261):

- `PartyMember` from the actor: selected, slot minus 1, `SavedFields.creature_name`, orientation, area name in upper case, place, `view_position` (place minus half of `control.viewport`), modal state, happiness, interactions, quick slots by `file_quick`, name, statistics, favourites and sound set in upper case.
- The own name only if the actor has no number of a text, else zeros. IWD and IWD2 write the text of the number (`World.texts`). Look at 950 to 1000.
- NPCs of IWD2 (D1213, changed after the review): `add_npc` refuses them, but `leave_party` puts somebody into the list as C++ does (`Game.cpp:338`). `save_game` writes them as in all other games, at the place behind the party that C++ counts for them (613 to 618, 1054). So the file is that of C++ with their bytes put in. `load_game` keeps them, without `add_npc`: `load_member` does all but the place in `game.npcs`. They are made without the mode Heart of Fury, also if the running game has it, or `strengthen` (`stats.blood`) changes them like monsters.
- Who left is kept by the game (IF_FROMGAME), so `save_area` leaves him out in IWD2 too, as C++ does: `unkept_actors` for all games, and `file_area_actor` without `core.name` for a kept one.
- A name or a folder of sounds with a letter that the encoding does not have is an empty text, with an error in the log, as in C++ (`StringConversion.cpp:117` to 120, `GAMImporter.cpp:977`, 1011). So nothing fails here: `encoded_text` in `game_writer.blood`, also for an exported character.
- A creature inside of the file that cannot be read costs only its character: he is left out with an error in the log (D1194), and the file of his creature's name is not taken in its place, as C++ does not do that either (`GAMImporter.cpp:459`) and he would begin again. `read_inside` in `formats/saved_game.blood` must tell this apart from a member without a creature inside. C++ reads on behind a wrong signature and gives him what comes, or ends. A creature whose place or size is outside of the file is still a refused file (T198), as then the file was cut.
- IWD2: a quick spell that is an innate ability or a song has an empty name among the spells (908), unlike in an exported character. `file_quick` keeps it there.
- The mode Heart of Fury is written as 1 (D1208).
- `plane_locations` only for BG2 and ToB, but their number for all games, also PST, open point 5: as in C++ (669, 834). Their place is 0 then, and no bytes follow. `game_parts` of `formats/saved_game.blood` writes the places of all games now: to correct there. C++ also gives IWD a number of saved places (660): compare what it writes there with `has_places` in `formats/saved_game.blood:385`. The familiars of BG1 have no place.
- PST: maze, 260 beasts, KAPUTZ. Both fields for the other area are the current one, as in C++. In the header, in `saved_game.blood`: the real time, place and number of the places on the other plane, and `c.gap(52)` in place of `c.gap(64)`. The reader takes only the real time (D1212) and passes over the 60 bytes behind it as C++ does. So T194 and T195 leave out `real_time` of PST: the list of the fixture does not name this field, and the file that C++ saved has 0 in it.

`Shop.saved`: the items with the condition of an item as its text number, and `purchased` in the place of `expired` (`STOImporter.cpp:321`). The loader does not read it back. The bytes that C++ never sets for a thing of PST are 0 (D1211).

**What loading changes and saving writes**, with lines of `GAMImporter.cpp`. The games of all families and `0 - bg1` were loaded and saved by C++ and each byte of the header, the members and the variables was compared. What is not here comes back as it was. For the creatures see slice 1.

| Part | The saved file has | Lines |
|---|---|---|
| header | the time without its rest below a second of 32 bits times 15, so a large time of a fixture is another one. The two fields of the party inventory are 0. New places for all parts. Names of areas in upper case. 52 bytes behind the places are 0 without EE | 84, 103, 765 to 854 |
| header of PST | only the first formation, and 10 times 0. Both other areas are the current one, which comes from `STARTARE`. The real time is 0 after loading (D1212) | 91, 125, 779, 823 to 835 |
| header of IWD2 | 0 for the mode Heart of Fury (D1208) | 656, 816 |
| member | selected only 0 or 1, the slot minus 1 and 0xffff for the others, a new place and size of the creature, which is always inside. Area, favourites, sound set and folder in upper case. The view is his place minus half of the screen | 858 to 878, 997 to 1014 |
| name | zeros for everybody whose creature has a number for the name. IWD and IWD2 write the text of that number | 977 to 986 |
| end of a member of IWD2 | 130 times 0, and 0 as the kind of a quick spell that is an innate ability or a song | 918, 1021 |
| variables | `CHAPTER` with 0xffffffff if it was missing, except in PST. PST has the names in upper case, and 0 in the unused bytes | 239, 728 to 763 |
| order | variables in the order of the file, new ones behind them. Members in the order of the file and not of their slots | 746, 1026 |
| maze, journal, beasts, familiars, places | as they were | 677 to 725 |

**Defects:** D1194 and D1208 to D1213. Open point 5.

**Files for the coders**

- Test: `FormatVectors.h:625` to 660 (`LoadGame`, `SaveGameFile`), the sections `counters of the game` and `store ... in`, `GAMImporter.cpp:568` to 680, `blood/formats/vectors_tests.blood` where it reads `expected/*.gam`.
- Implementation: the lines above, `blood/formats/saved_game.blood:1` to 420, `blood/world/game_state.blood:30` to 115, `blood/world/party.blood:1` to 105 and 560 to 600, `blood/world/spawns.blood:505` to 555, `blood/world/stores.blood:28` to 90, `blood/world/actor_loader.blood:75` to 115, `blood/testkit-world/demo_game.blood`.

**Older tests that change:** the calls of `load_character` in `actor_loader_tests`, `saves_tests` and `spellbook_tests` get an encoding and `provide` Iconv, and that in `fog_tests` becomes `make_character`. `new_game` of the testkit uses `load_game`, so T621 shows that the demo is the same.

| Section | Seed | Inputs, and what a line has | Scenario |
|---|---|---|---|
| `loaded games of <game>` | 8716 | the GAM of each family, and that of `0 - bg1`: the values of the game, members and others, and how many numbers were drawn | T848 |
| `saved games of <game>`, `<game>.gam` | 8716 | the same, saved at once, with the size of the screen. `0 - bg1` has no file but a hash for each 4096 bytes | T851 |
| `saved games that changed in <game>`, `changed_<game>.gam`, for bg1, bg2, iwd, iwd2 and pst | 8718 | other values in each field of the game and of everybody in it | T851 |
| `a saved game of the demo that changed`, `party.gam`, `demo.wmp`, `two.wmp` | 8719 | members, journal, variables, gold, reputation, time, the maps in one and in two files | T851 |
| `a saved game that somebody left in <game>`, for bg2, iwd2 and pst | 8717 | the others before and after, those of the file, and whether C++ can load it (D1213 for iwd2) | T851 |
| `saved stores <version> in <game>`, `<version>.sto`, `used_<version>.sto` | 8719 | each version, before and after buying, selling and stealing | T852 |
| `a saved bag`, `bag.sto` | 8719 | a bag with two more things and without one | T852 |
| `a saved game with a member without a creature (D1194)`, and those of D1208 to D1210 | none | how C++ ends, or what it reads and writes | T848, T851 |

The members of `iwd2.gam` have flags of an old class, which ends C++ in the engine of IWD2 (`Actor.cpp:10843`). The generator and the tests take them out.


T849 needs no vectors. T850 comes with slice 4, as it needs the archive. Here only the member without a creature (D1194).

#### Slice 4: areas that go

```blood
// gemrb.res
pub fn read_archive(mut r: gemrb.streams.Reader) -> Vec<SavedMember> fails { BadArchive }
/// Packs a file with the level of C++.
pub fn SavedMember.pack(name: str, bytes: [u8]) -> SavedMember
pub fn SavedMember.bytes(member: SavedMember) -> Vec<u8> fails { BadArchive }
pub fn SaveArchive.add_member(mut archive: SaveArchive, member: SavedMember)   // in place of add_compressed

// gemrb.world
/// SwapoutArea: packs the area into the changed files, or takes its file away if the area is not saved.
fn World.keep_area(mut world: World, id: AreaId) needs { std.Log, gemrb.res.Resources }

/// CanFree
priv fn World.can_drop_area(mut world: World, id: AreaId) -> bool

/// DelMap for an area that is not the current one. True if it has gone.
fn World.drop_area(mut world: World, id: AreaId) -> bool needs { Creatures, GuiRules, Effects, std.Log, gemrb.res.Resources, Scripts }

/// The loop in Game::UpdateScripts.
fn World.drop_areas(mut world: World) needs { Creatures, GuiRules, Effects, std.Log, gemrb.res.Resources, Scripts }

/// Reads the files of a saved game and checks all of them, before anything of the running game changes. A new game has no SAV.
pub fn read_saved_world(rules: Rules, gam: [u8], wmps: [Vec<u8>], sav: Option<Vec<u8>>) -> SavedWorld needs { std.Log } fails { BadSave }

/// The SAV: the members by name, the custom strings last.
pub fn SavedWorld.archive(saved: SavedWorld) -> Vec<u8>

/// A saved game, all files at once: collected, and nothing written.
pub fn World.save_all(mut world: World, encoding: str) -> SavedWorld needs { std.Log, gemrb.res.Resources, gemrb.strings.Iconv }
```

- `drop_areas` runs in `update_game` after the banter timer and before `search_paths` (`Game.cpp:1636` to 1649), only with more than one area. It takes the ids first and goes through them in the order of `areas` (D1190). So the current area behind one that goes is not passed over, and sets `other_area` one tick earlier than in C++, or where C++ never does it. The test of `areas that go` takes that out.
- `drop_area` (750 to 829), in this order: the current area sets `other_area` and stays; the master area is kept once while `other_area` is empty; `can_drop_area`; `exit_spawns` (D1191). Spawns may bring somebody whom the area has to keep, so ask `can_drop_area` once more behind it; the area goes then in a later tick. Do not run them twice: `use_spawn_entry` only stops that for the 15 ticks of their interval, so look whether `LiveSpawnFile.used[1]` is set; the familiars: **all** of `game.npcs` who are in any area, with the **base** IE_EA of EA_FAMILIAR, without one that runs EscapeArea (action 108), jump to the first member (D1192); **deferred: PST**, where the area runs its actions once more (`Game.cpp:800` to 807); purge (`Map.cpp:2003`): bodies whose time has come go, unless MC_KEEP_CORPSE or kept, and no things, as `items` is false. Then those who walk at random (`motion.random_walks` is not 0) go back to `motion.home`, if it is neither 0,0 nor -1,-1, without MC_IGNORE_RETURN, and only those who are valid for GA_NO_DEAD, GA_NO_UNSCHEDULED, GA_NO_ALLY and GA_NO_ENEMY (2049 to 2058); who is selected and not in the party is not selected any more; `keep_area`; the waiting paths of the area; `remove_area`.
- `can_drop_area` (2586 to 2618): a member or somebody whose modified IE_EA is at most EA_FAMILIAR (`Actor.cpp:11396`; not each kept NPC: who left the party is neutral, so his area can go), IF_USEEXIT, the actor of the cutscene, MC_LIMBO_CREATURE. **Not** an action with AF_CHASE: C++ has that rule (2600 to 2606), but looks for the target only in the same area, where a member keeps it anyway, so the rule never does anything (open point 16).
- A body leaves the area with `remove_actor`. A kept one only loses its area.
- In IWD2 whoever left the party stays in `game.npcs` when his area goes, and `place_persistents` brings him back, as in all other games. There is no rule for IWD2 here (D1213 as changed after the review, see slice 3).
- `keep_area`: AF_NOSAVE takes the member away. Else `save_area`, `write_area`, `SavedMember.pack`.
- `save_all`: all loaded areas by `keep_area` from the last one on, which stay loaded, then all stores, maps and the game. C++ throws the stores away when it saves (`GameData.cpp:402`), so the next visit reads them again with its draws of random numbers: do the same.
- `SavedWorld.archive`: `default.tot` and then `default.toh` are always there, also without a custom string, as C++ makes both when it loads a game (`TlkOverride.cpp:23`, 287 to 330). `read_saved_world` takes them out of the files into `strings`, and both can be missing.
- `World.load_empty_game` in `game_loader.blood` came with slice 3: `load_game` without the characters and so without Iconv, which the testkit cannot provide for its `new_game`.
- `load_area` and `load_shop` ask `saved_files` first. A member that cannot be read: an error in the log and `AreaError`, **not** the file of the game, or the player would lose his changes without a word.
- `read_saved_world`, changed after the review (findings 18 and 20): an area that cannot be unpacked, or has another size than the archive says, goes into `files` as it is, with an error in the log, as C++ unpacks an area only for the visit (`SAVImporter.cpp:46` to 49, `SaveGameAREExtractor.cpp:95` to 130). So the visit is the error of D1195, and `save_all` writes the same bytes again. A store, the custom strings and an archive that is cut still refuse the saved game.
- The area that `enter_game` will enter has to be unpacked and parsed there, if it is in the SAV, or the saved game is refused (D1193). It is the area of the member with the lowest `party_order` of those with `selected`, or of all if nobody is selected. Members with a `creature_problem` do not count, as `load_game` leaves them out (D1194).
- Who is not in the party and selected when his area goes loses the flag `motion.selected` too, not only his place on the list (D1214).

**Defects:** D1190 to D1193, D1195 and D1214. Open point 3.

**Files for the coders**

- Test: `gemrb/core/Game.cpp:745` to 832, `blood/e2e/WorldVectorsTick.h:680` to 800 (`ticks` and their words), `blood/res/sav_tests.blood`, `blood/world/tick_tests.blood:1010` to 1090 (T628).
- Implementation: the C++ of the table, `blood/res/sav.blood`, `blood/world/game.blood:40` to 70, `blood/world/spawns.blood:255` to 320, `blood/world/world.blood:120` to 205, `blood/world/stores.blood:42` to 75, `blood/world/area_loader.blood:60` to 110 and 185 to 205.

**Older tests that change**

- `res/sav_tests.blood` T102 to T104, and the calls of `unpack` in `res/vectors_tests.blood` (T115, T116), `formats/area_tests.blood` and `formats/store_tests.blood`. Nobody calls `unpack` and `Area` any more: the implementation takes them out.
- T628: the lines that drop `ar0110` go (1055 to 1059). Its committed trace must come out without them. Not from the saved copy: each section of the generator writes its changed files to a folder of its own, and one without `StartEngine` does not read them. So the test takes the changed file away.
- Tests that tick with a second area and nobody in it. Run `world/` after the stub of `drop_areas` has its loop, and look at each that changes. Before changing one, ask what C++ gives: its committed lines do not change.
- `game_tests.blood:281` to 460 calls `update_game`, which needs no new services.

| Section | Seed | Inputs, and what a line has | Scenario |
|---|---|---|---|
| `areas that go` | 8720 | ticks with two areas: a member, allegiances, a user of an exit, a chaser, the actor of the cutscene, limbo, one area alone, a master area. Names of the loaded areas after each tick | T853, T854 |
| `what an area leaves behind`, `areas/left.are` | 8721 | bodies by their time, those who walk at random, piles, familiars, selected ones, and the bytes of the area that went | T853, T855 |
| `areas that are not saved` | 8722 | AF_NOSAVE, before and after | T856 |
| `the saved area of somebody who left in iwd2` | 8717 | how many are in the area and how many in its file | T847 |
| `names with a letter that is not in the encoding` | none | name and folder in the GAM of IWD, and the header of the CHR, for a right and a wrong name and folder | T851 |
| known: `three areas of which two can go (D1190)`, `spawns for leaving in an area that stays (D1191)`, `a familiar without a party when an area goes (D1192)` | 8723 | what C++ does | T855 |

T850 needs no vectors, and D1214 has none. T857 uses the files of the sections above and the SAV of `0 - bg1`. T858 has no vectors: it compares Blood with itself.

#### What waited

The rows of "Inherited obligations" with a slice. After the stage, `git grep -n 'shortcut:.*WS-14' -- blood` still gives `world/game.blood:33` and `world/party.blood:571`, both for `npclevel.2da`.
