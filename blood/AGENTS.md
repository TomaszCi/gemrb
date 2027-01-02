# Blood workspace of GemRB

Rules for the migration are in [migration/blood/README.md](../migration/blood/README.md).
Blood is pre-alpha: read `blood guide` and `blood guide std` instead of guessing.

## Checks

| Command | Runs | Use it |
|---|---|---|
| `blood/check.sh` | the Blood checks | before a commit that is not part of a stage, see [stage.md](../migration/blood/stage.md) |
| `blood/check.sh full` | and the C++ build with its tests, the vectors and the traces | if the change touches C++, at the end of a round, and before the branch is pushed |

Steps that do not need each other run at the same time. The tests are one run that uses all cores: `blood test` runs at the same time share their workers. Logs are in `build/blood-check/logs/`.
Single sections of the world vectors run in seconds, for work on `WorldVectors*.h`:
`python3 blood/e2e/only.py build/blood-check/cpp/gemrb/blood_vectors <output directory> "things inventory bg1"`.

Most of the time goes into the C++ build, so:

- Keep `build/blood-check/`. Without it, the build starts from nothing.
- In a review loop, one role runs `full` per round. The others read its result and run only
  what they need for their own findings.
- Break code on purpose only where the round changed it. Try mutants of Blood code with
  `python3 blood/e2e/mutants.py <list>`, at most 40 per round.
- To show that a test hangs without the fix, use a limit of a few times its normal duration, and
  a few runs.

## Layout and names

- One folder per package: `blood/<area>/` holds the package `gemrb.<area>`. The packages of
  the GUI scripts are in `blood/guiscripts-<game>/`.
- Names follow `blood guide naming`. The namespace already says what a name is about, so write
  `strings.trim`, not `strings.trim_string`.
- `caps` starts empty. Add only what the code of the package needs, and use `test_caps` for
  what only its tests need.
- Commit `package.lock` when a package gets its first dependency outside the workspace.

## Tests

- Tests are in `<module>_tests.blood`, next to the module.
- A ported test keeps its GoogleTest name: `test "DataStream.ReadLE"`. A test name must
  not equal the name of a function in the package.
- A test that takes minutes with `--guard` has `@tag("slow")`. `check.sh` runs these without the guard, and `check.sh full` also with it.
- `gemrb.testkit` has `fixture_path`, which is relative to the repository root, and the hashes
  for bytes, pixels and PCM samples.
- `blood/e2e/` holds the tests that run the C++ side. CTest runs the trace tests when
  `GEMRB_TRACE` is ON. Run the others from the repository root:

  ```sh
  python3 blood/ie/generate.py --check         # ie.blood is current, without --check it is written
  python3 blood/e2e/test_generate.py
  python3 blood/e2e/test_mutants.py
  # after `cmake --build build/cpp --target blood_vectors`
  # with --update it writes them; after a change of the SAV writer first write blood.sav, see T116 in vectors_tests.blood
  python3 blood/e2e/vectors_e2e.py build/cpp/gemrb/blood_vectors
  ```
- `python3 blood/e2e/frame_bench.py` measures one frame of an area, see [WS-16](../migration/blood/ws-16-interface-core.md#one-frame-of-an-area). Run it
  alone on the machine. `blood bench` alone cannot run it, as `files.blood` is empty in the repository.

## No bridge to C++

The C++ engine never calls Blood, and Blood never calls the engine. Do not add `@export` functions, a static
library or a build option for that. The two are compared only through files: vectors and traces.
`blood/check.sh` fails if a bridge comes back. The reasons are in
[01-strategy.md](../migration/blood/01-strategy.md#no-bridge-between-c-and-blood).

## Encodings

`gemrb.strings` converts encodings with iconv, through a C file. Its `decode` and `encode` need the
service `Iconv`: call them inside `provide { gemrb.strings.Iconv } { ... }`, and write
`Dep { name: "gemrb.strings", allow_ffi: true }` in the package.

## Differences from C++

The modules reproduce C++. Its defects are fixed, not copied, and listed here:

| | C++ | Blood |
|---|---|---|
| D1 | `UTF8_stricmp` treats all non-ASCII characters of equal width as equal | equal only if their lower case is equal |
| D2 | the main log level drops the more severe messages | a level keeps itself and everything more severe |
| D3 | `StringFromTLK` cuts text in wide encodings to a multiple of `sizeof(wchar_t)` | all bytes are decoded |
| D4 | `LRUCache::Touch` on the only entry loses it for eviction | the least recently used entry is evicted, and the size limit holds |
| D5 | `PlotEllipse` of a region of 1 by 1 gives a huge circle | all points are the one pixel |
| D6 | `FlipOrientation(S)` gives the invalid 16 | S |
| D7 | text in CP1255 and CP1258 can lose its last character, and ISO-2022-JP its closing shift sequence | both are kept |
| D8 | `LRUCache::SetAt` of a key that exists evicts an entry first if the cache is full | nothing is evicted, and the first value stays |
| D9 | `FixPath` loses text if a path has doubled separators and one at its end: `a//b//c/` gives `a/b` | `a/b/c` |
| D10 | `FixPath("/")` gives an empty path | `/` |
| D11 | `ReadLine` never gets past a CR that is the last byte | the CR ends the line |
| D12 | `Seek` in an encrypted `FileStream` is off by 2 bytes | the position is right, as in a mapped file |
| D13 | a clone of an encrypted stream, and a second `CheckEncrypted`, lose the decryption | both keep it |
| D14 | a failed decompression leaves a partial file in the cache, which is used later | nothing is written |
| D15 | a failed seek leaves the position past the end | the position does not change |
| D16 | a slice that does not fit into its parent is created | it is refused |
| D17 | `MakeDirectories` drops white space at the end of the path, and `MakeDirectory` accepts a file of that name | the name is used as given, and a file in the way is an error |
| D18 | a failed decompression of a `BIFCV1.0` archive leaves a partial file in the cache, which is used later | nothing is written |
| D19 | `AddSource` with `RM_REPLACE_SAME_SOURCE` reports success if there is no source to replace | `Manager.replace` gives false |
| D20 | `Exists` does not find a `.bs` script in a KEY file, although `GetResourceStream` loads it, under the name `<name>.bcs` | both find it, and its name is `<name>.bs` |
| D21 | a KEY, BIF or SAV file that is cut off is read on with undefined numbers | it is refused |
| D22 | `AddPathToSource` with a directory without BIF files replaces the first archive in `data/` by the directory, and loading from it crashes | nothing changes |
| D23 | after `AddPathToSource` replaced an archive, a second call cannot replace it again | it can |
| D24 | `IE_LUA_CLASS_ID` has no extension, so directories are searched for a file without one | the extension is `lua` |
| D25 | a member of a SAV archive whose name is not UTF-8 is unpacked | the archive is refused |
| D26 | bytes of a text table that are not UTF-8 are kept | each malformed sequence becomes U+FFFD |
| D27 | a 2DA file that ends before its column names takes the previous line for them, and one that ends after its signature takes `2DA` as default | no columns, and an empty default |
| D28 | a number behind the last string of a TLK file is looked up in the bytes behind the table, a text that ends behind the file is as many zeros, whose sound is played, and one that starts behind it is empty, with a sound that is not played; a position that overflows 32 bits wraps around | there is no such string, and no sound |
| D29 | a custom string that is replaced by a shorter one keeps the end of the old one | the rest is filled with zeros |
| D30 | a custom string whose size is a multiple of 512 bytes loses its last byte | it is complete |
| D31 | a chain of segments in a TOT file that has a loop never ends, and one that leaves the file gives undefined text | the string is empty |
| D32 | `GetStringBlock` gives no text for custom strings | it gives their text |
| D33 | a tag without `>` at the end of a text reads behind the text | the text ends there |
| D34 | `GetItemSound` reads outside its table for the PST animations `1A` to `4A`, and an unknown item type adds a row to it | no sound, and the table does not change |
| D35 | `GetSpecialSpell` without `splspec.2da` gives 0 at first, then -1, which sets all flags | always 0 |
| D36 | `inf`, `nan` and hexadecimal numbers in INI files are floats | they are 0, as other text |
| D37 | `GetWeaponStyleAPRBonus` with a negative row or column and `GetBonusSpells` above the highest ability read outside their tables, or a field of another row | 0, and no bonus |
| D38 | spawn keys with a variable that is shorter than its context, `spec = [`, and spawn points that are cut off read undefined values, and names in lists that are too long (8 bytes in `cre_file`, 32 in `critters` and `events`) are written behind their end; numbers from 2^63 on in `spec` wrap around in 64 bits and count with their lowest byte | the variable is empty, there are no fields, the point is 0.0, the names are cut, and the numbers are 255, or 0 with a minus |
| D39 | the variables of `point_select_var`, `spawn_point_global` and `spawn_facing_global`, and explicit ones of `save_selected_point` and `save_selected_facing`, keep `GLOBAL::` with its colons as context, so that they are never found and count as 0 | the context is `GLOBAL` |
| D40 | a custom string with characters that the encoding of the game does not have is stored as an empty text: a new one is empty, and an old one keeps its start (D29) | `Strings.update` gives `.None`, and nothing changes |
| D41 | binary numbers such as `0b11` in 2DA and IDS files are read if the C library does it, as glibc from version 2.38 on: 3 | they are 0, as with older libraries |

D1 also affects paths: `ResolveCase` in C++ takes `ä.txt` for a file `Ö.txt`. Blood does not.

Where C++ has no defined result, single pixels or values can differ:

- Polygons with more than 16 edges that cross one row: `std::sort` leaves the order of equal edges
  open. Blood keeps them in the order of the corners.
- Polygons with corners so far apart that C++ overflows: Blood calculates in 64 bits, and refuses
  polygons that do not fit in `i32` with `InvalidPolygon`. `Polygon.intersects` cuts off a rectangle
  at `i32.MAX`, where C++ wraps around. The methods of `Region` trap if a result does not fit.

These headers have no counterpart. Use instead:

| C++ | Blood |
|---|---|
| `EnumFlags.h` | integer constants and bit operators |
| `EnumIndex.h` | an enum with `match`, or a `Vec` |
| `Predicates.h` | a closure parameter |
| `Callback.h` | an enum of messages |
| `Holder.h` | one owner, and ids for everyone else |
| `MemoryStream`, `SlicedStream` | `gemrb.streams.Reader`, which borrows bytes; a copy replaces `Clone`, `slice` replaces `SliceStream` |
| `FileStream`, `MappedFileMemoryStream` | `gemrb.streams.open` and `File.reader` to read, `Writer` and `std.sys.Fs` to write |
| `DirectoryIterator`, `FileFilters.h` | `gemrb.streams.list` with `filter`, `has_extension` and `has_suffix` |
| `FileCache.h` | `gemrb.streams.cache_compressed` |
| `swab.h` | `Reader.set_big_endian` |
| `SClassID.h`, `ResourceDesc`, `TypeExt` | `gemrb.res.ResType` and `Format` |
| `ResourceManager`, `gamedata->GetResourceStream`, `GetResourceHolder` | the service `gemrb.res.Resources`; `Manager` to set up the search order, and `Manager.find_map` to decode one of several formats |
| `ResourceSource` and the plugins `KEYImporter`, `DirectoryImporter`, `NullSource` | `gemrb.res.Source`, a value in the search order |
| `IndexedArchive`, `BIFImporter` | `gemrb.res.open_member` |
| `ArchiveImporter`, `SAVImporter` | `gemrb.res.read_archive` and `SaveArchive` |
| `Compressor`, `ZLibManager` | `std.compress.deflate`, and `Reader.inflate` for zlib data with something behind it |
| `PluginMgr`, `PluginLoader`, `plugindef.h` | packages that are linked in; a service with one layer per driver where there is a choice |
| `ImporterPlugin.h` | a function from a `Reader` to a value |
| `Factory`, `FactoryObject` | a `Map` of the package that owns the objects |
| `TableMgr`, `2DAImporter`, `AutoTable` | `gemrb.formats.Table`, lent as a view by `Tables.load` |
| `SymbolMgr`, `IDSImporter` | `gemrb.formats.Symbols` and `load_symbols`; the caller keeps the result |
| `DataFileMgr`, `INIImporter` | `gemrb.formats.Ini` and `load_ini` |
| `StringMgr`, `TLKImporter`, `TlkOverride` | `gemrb.formats.Strings`, with `Tlk` and `CustomStrings`; the game gives the values of tags with a layer of the service `Tokens` |
| the tables and rules of `GameData` | methods of `gemrb.formats.Tables`, which take the values of the actor as parameters |
| `DisplayMessage::GetStringReference` | `gemrb.formats.Messages.strref` |
| the parser of `IniSpawn` | `gemrb.formats.SpawnFile`, with the names of variables where C++ looks up their values |

A `Resource` is linear, because it is a mapped file: read it through `reader()`, and close it. To test code that needs
`Resources`, write a layer for it that gives files with `Resource.open`, as in `res_tests.blood`.

A view from `Tables` ends with the next call that can load a table. Copy what you need from it before that call.

`Strings.update` gives `.None` and changes nothing if the encoding of the game does not have the characters. It does not log
this, so the caller must.

## Trace and replay

An engine built with `cmake -DGEMRB_TRACE=ON` reads three environment variables:

| Variable | Effect |
|---|---|
| `GEMRB_TRACE_FILE` | writes the game state of every AI tick to this file |
| `GEMRB_RECORD_FILE` | writes the seed and the input to this file |
| `GEMRB_REPLAY_FILE` | replays this file as fast as possible and ignores live input |

If one of them is set, time advances by 33 ms per frame instead of following the system clock.
Set `PathfinderThreadsCount=0` in the configuration. The path finder threads finish in no
fixed order, so traces differ without it.

```sh
GEMRB_REPLAY_FILE=input GEMRB_TRACE_FILE=a.trace xvfb-run -a gemrb/gemrb -c demo.cfg
```

The input file starts with the seed. The number before each event is the main loop frame:

```
# comment
seed 7
200 mousemove <x> <y> <dx> <dy> <buttons held> <button> <modifiers>
202 mousedown 400 300 0 0 1 1 0
204 mouseup 400 300 0 0 0 1 0
210 keydown <key code> <character> <modifiers>
220 text <modifiers> <UTF-16 units...>
300 close
900 quit
```

`mousescroll` and `keyup` have the same fields as `mousemove` and `keydown`. `close` closes the
window: the demo quits, other games pause and ask first. The replay ends
after the last event. Touch and controller input is not recorded, and neither is the moment at
which a key skips a movie, because movies run their own loop.

Every trace line starts with the AI tick, so the first line of `cmp` or `diff` names the tick
where two engines diverge:

```
<tick> T time=<game time> rng=<number of draws>:<hash of the draws>
<tick> G <scope> <variable> <new value, or unset>
<tick> A <area> <id> <script name> <x> <y> stats=<hash> fx=<count>:<hash> q=<actions>
```

- `rng` covers the draws of the main thread since the previous tick.
- `G` lines list only variables that changed. The scope is `GLOBAL`, `KAPUTZ` or an area.
- `q` lists `<action id>:<hash of the parameters>`, with `*` before the current action.
- All hashes are 64 bit FNV-1a over little-endian values, as in `gemrb.testkit`.

## Images

Use `gemrb.image` for pixels without a video driver. A sprite owns its pixels and palette.
Keep the resource open while using a `TileSet`. A `Pvrz` keeps its own DXT blocks.
An animation holds sprite numbers, so keep its BAM or tile set for drawing.

| C++ | Blood |
|---|---|
| `Color`, `Palette` | `Color`, `Palette` and its content hash `version()` |
| `Sprite2D`, `PixelFormat`, `PixelFormatIterator` | `Sprite.indexed`, `Sprite.rgba`, `pixel`, `indices` and `to_rgba` |
| `SpriteSheet` | `SpriteSheet.add` and `region` |
| Shaders of `Pixels.h` | `tint`, `greyscale`, `sepia`, `blend` and the other blend functions |
| `ImageMgr`, `ImageFactory`, `GameData::GetPalette` | `load_image` and `load_palette` through `Resources` |
| `BMPImporter`, `BMPWriter`, `ImageWriter` | `decode_bmp`, `bmp_palette`, `encode_bmp` |
| `PNGImporter`, `MOSImporter`, `PVRZImporter` | `decode_png`, `decode_mos`, `Pvrz.open` and `region` |
| `TISImporter`, `TileSetMgr` | `TileSet.open`, `tile` and `animation` |
| `PLTImporter`, `PalettedImageMgr` | `Plt.open` and `sprite` |
| `BAMImporter`, `AnimationMgr`, `AnimationFactory`, `RLE.h` | `decode_bam` expands runs and returns a `Bam` with frames and cycles |
| `Animation`, `Animation::frame_t` | `Animation` and `Frame`. The caller supplies milliseconds, pause state, rate and random generator. |

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D42 | a BMP with a color table shorter than its depth allows takes the bytes behind the table as colors | the missing colors are opaque black |
| D43 | rows of a 4 bit BMP are one byte short if its width is odd, which shifts the rows of some widths | the pixels are right |
| D44 | a 32 bit BMP without masks has red and blue swapped | the colors are right |
| D45 | a BMP with 16 bits gives no sprite, a negative height is used as a size, and masks that are not whole bytes give wrong colors | it is refused |
| D46 | a gray PNG, with or without alpha, gives undefined pixels | it is read as gray |
| D47 | a PNG with a palette and less than 8 bits gives packed bytes as pixels | the pixels are right |
| D48 | a PVRZ whose width is not a multiple of 4 is read with rows of blocks that are too short | the pixels are right |
| D49 | a MOS V2 or BAM V2 whose PVRZ page is missing crashes | it is logged, and the block stays transparent, as in TIS files |
| D50 | truncated files and out-of-bounds tables, blocks or tiles give undefined results | the decoder rejects the file, except that a truncated BAM frame or TIS tile goes missing individually |
| D51 | a BAM cycle with a frame number that does not exist reads outside of the frames | this frame is missing |
| D52 | a PLT pixel with a color area above 7 reads outside of the palettes | the file is refused |
| D53 | a frame rate of 0 or above 1000 divides by zero | 0 stands still, above 1000 is one frame per millisecond |
| D54 | an animation that is not drawn for more than 65535 frames continues at a wrong frame | the frame is right |
| D55 | mirroring an animation of true color sprites, as those of BAM V2, crashes | it is mirrored |
| D56 | image sizes depend on available memory | BMP, PNG, MOS, PLT and PVRZ are limited to 32 million pixels each, BAM to 67,108,864 pixels across all frames, and decompressed game data to 256 MiB per file |
| D57 | libpng can read some defective PNG files with a warning | the decoder rejects a damaged or misplaced `tRNS`, surplus image data and files with more than 4096 chunks |
| D58 | a TIS with PVRZ pages can have tiles of any size | only 64 by 64 is accepted, the size of all tiles in the games |
| D59 | a BMP whose data offset lies inside of its header or color table takes these bytes as pixels | it is refused if the offset lies inside of the header; inside of the color table, the colors from the offset on are opaque black |

## Game formats

`gemrb.formats` reads the binary files of the games into structs with the values of the file, and writes those of saved games.
A reader takes a `gemrb.streams.Reader`, and fails with `BadFormat` if any part of the file is damaged. A writer gives the bytes.
Fields that a version does not have are 0 or empty. Strings of the game are numbers, and commands of dialogs are bytes.

`normalize` makes the changes that C++ makes with only the file or a game flag at hand. Call it before the values are used in the game,
but not before they are written: the writers expect the values of the file.

In `binary.blood`, one function describes the layout of a record for both directions. Add a field there and in the struct.

| C++ | Blood |
|---|---|
| `EFFImporter`, `EffectMgr` | `read_effect`, `read_effect_v1`, `read_effect_v2`, `write_effect_v1`, `write_effect_v2`, `Effect.normalize` |
| `ITMImporter`, `ItemMgr` | `read_item`, `Item.normalize`, `ItemAbility.ammunition` for `ProjectileQualifier` |
| `SPLImporter`, `SpellMgr` | `read_spell`, `Spell.normalize` |
| `PROImporter`, `ProjectileMgr` | `read_projectile`, `ProjectileFile.normalize` |
| `CREImporter`, `ActorMgr` | `read_creature`, `write_creature`, `read_character`, `write_character`, `Creature.attacks` and `kit` |
| `AREImporter`, `MapMgr` | `read_area` and `write_area` with `AreaGame`, `door_flags_from_iwd2` and `door_flags_to_iwd2` |
| `WEDImporter`, `TileMapMgr` | `read_wed`, `Wed.door`, `WallPolygon.shape` |
| `GAMImporter`, `SaveGameMgr` | `read_saved_game` and `write_saved_game` with `SaveFeatures` |
| `WMPImporter`, `WorldMapMgr` | `read_world_maps`, `write_world_maps` |
| `STOImporter`, `StoreMgr` | `read_store`, `write_store`, `Store.normalize` |
| `DLGImporter`, `DialogMgr`, `GetStrings` | `read_dialog`, `split_commands` |
| `CHUImporter`, `GUIFactory` | `read_windows` |

The writers have the order of the sections of the C++ writers, so a file saved by GemRB comes back identical. Entries keep the order of the file.
Like C++, those of GAM and WMP write names of areas and variables in upper case. EFF, CRE, ARE and STO keep the case.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D60 | files that are cut off, or have places, indexes or counts outside of the file or table, give undefined values, stop an assertion or lose the entry | the file is refused |
| D61 | CRE, CHR and GAM files of the internal version V0.0 are written, but the reader misplaces most fields | they are refused |
| D62 | the linked name of an IWD2 door is read with 24 bytes but written with 32, so its name string and dialog are lost in saved games | it is written with 24 bytes and 8 zeros |
| D63 | saving a store writes 36 bytes of another field over the unknown bytes at 0x78 | they are kept |
| D64 | an effect loses `save for half damage` and its affected levels when it is saved, and one of version 1 also its variable flag | they are kept |
| D65 | the trigger value of a region is lost when an area is saved | it is kept |
| D66 | a spell of an IWD2 creature whose number is not in the spell lists is dropped | the number is kept |
| D67 | a command of a dialog behind a line with a comment without brackets is lost | it is found |
| D68 | the start frame range of an animation in an area is saved as 0 | it is kept |
| D69 | a control with an unknown type is missing | it has the kind `Unknown` with its number, and the caller decides |
| D70 | a saved character of PST or IWD2 has a wrong position of the creature, so it cannot be read back | the position is right |
| D71 | the C++ reader expects 104 bytes per area tile but the writer emits 108, so it misreads every saved tile after the first | tiles are read and written with 104 bytes |
| D72 | the sound, talk position, dialog name and dialog of a region of IWD and IWD2 are lost when an area is saved | they are kept |
| D73 | the capacity of a store of PST is saved as 0 | it is kept |

These rules of the importers need tables, other files or live objects, and are not here:

| For | Rules |
|---|---|
| WS-10 | pictures and fonts of windows, a text area and its scrollbar as one, icons and background of a world map, controls of the kind `Unknown` |
| WS-11, items and spells | proficiencies, `ZZ*` weapons, tooltips and exclusions of items, casting sounds, special spells (`splspec.2da`) |
| WS-11, creatures | hit points without the constitution bonus, attacks with two weapons, `randcolr.2da`, random and expired items, names from the TLK, spell names of IWD2, a dialog `NONE` |
| WS-11, areas and stores | tile sets of a WED, difficulty of areas, scripts, default door sounds, `door_flags_from_iwd2` for IWD2, `autonote.ini`, `var.var`, `startare.2da`, items without a name in stores of IWD2 |
| WS-13 | compiling the triggers and actions of dialogs, and the triggers of stores |
| WS-14 | done in `gemrb.world`: `save_all` collects the live state, `SavedWorld.archive` makes its SAV, `read_saved_world` and `load_game` are the way back. Stage 2 has the files and the list of saves |

## Audio

`gemrb.audio` decodes ACM, WAVC, WAV and Ogg Vorbis, and plays sounds, speech, music and ambients. It links `libopenal` and
`libvorbisfile`, so building it needs their development files, and a package that uses it writes
`Dep { name: "gemrb.audio", caps: [.Env, .Fs], allow_ffi: true }`.

- Provide `Vorbis` to decode, and `Al` with `AudioBackend.OpenAl(device)` to play. The layer closes the device at its end.
  `Device.open` fails with `NoDevice` if there is none: use `AudioBackend.Null` then, and for `AudioDriver = none`.
- `Music` and `Ambients` do nothing by themselves. `step` does what is due, and `Ambients.step` gives the time until the next call.
  To run them in a task, put them into a `std.sync.Mutex` and `fork { run_music(music) }` or `run_ambients`. They end when the
  task is cancelled. Close `Music` afterwards.
- `run_ambients` cannot run in a task with `gemrb.res.Live`. The compiler refuses it, because the layer holds a view of the
  `Manager`. A layer of `Resources` that owns its data works. WS-16 has to solve this.
- Call `update_occlusion` of `Sounds` and of `Ambients` for each frame. A hidden sound is muffled only with the next
  call, so its start can be heard.
- OpenAL has one current context for the process, and all threads share its errors. As in C++, a call can see the error of
  another thread.
- Tests need no sound card: `Device.loopback(rate)` with `Device.render` gives the samples that would be heard. Compare levels, not
  samples, as they depend on the version of OpenAL. To test what is played and when, write a layer of `AudioBackend` that
  records its calls, as in `playback_tests.blood`, with `std.sys.Clock.Test`.

| C++ | Blood |
|---|---|
| `SoundMgr`, `ACMReader`, `WavPCMReader`, `OGGReader` | `Sound.open` and `read`; `load_sound` through `Resources` |
| `ReadSamplesIntoChannels` | `split` |
| `AudioSettings`, `AudioPlaybackConfig`, `AudioPreset`, `SFXChannel` | `Settings` with one method per preset, `Playback`, `Channel` |
| `MapReverb`, `MapReverbProperties` | `reverb_of`, `reverb_profile` and `Reverb` |
| `AudioBackend` and its handles | the service `AudioBackend`, with numbers for sources, buffers and streams |
| `OpenALBackend`, `NullSound` | the layers `AudioBackend.OpenAl` and `AudioBackend.Null` |
| `SDLAudio` | not ported, except for `RingBuffer` |
| `AudioPlayback`, `PlaybackHandle` | `Sounds` and `Handle`, a number that does nothing after its sound has ended |
| `SpatialMonitor` | `update_occlusion` of `Sounds` and `Ambients`; the caller gives the view and what is visible |
| `MUSImporter`, `MusicMgr` | `Playlist.parse` and `Sequence` |
| `MusicLoop` | `Music` and `run_music` |
| `Ambient`, `AmbientMgr` | `Ambient`, `Ambients` and `run_ambients`; the caller sets the listener and the hours |

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D100 | a stereo Ogg file that is not positional ends after half of its samples, because frames are counted as samples | it is complete |
| D101 | a positional stereo WAV loses what is behind its last full 4096 bytes, and gets silence at its end | it is complete, without silence |
| D102 | splitting an 8-bit stereo WAV reads the right channel at offset +2 instead of +1, past the end of each full buffer. T331 records this undefined case without running the split | the samples are right |
| D103 | chunks behind the samples of a positional stereo WAV are played as noise | they are ignored |
| D104 | a WAV that is cut off gives an undefined number of samples | the samples that are there |
| D105 | a WAV that has neither 8 nor 16 bits is read as 8 bits, and sounds without channels or with more than 2 are undefined | they are refused |
| D106 | an ACM file with codes outside of its tables, or without rows, reads outside of memory or never ends | the sound ends there, or is refused |
| D107 | a sound can claim any length, memory is reserved for it, and an ACM that is cut off is continued with silence | more than 256 MiB of samples, ACM blocks of more than 1048576 values and rates below 1000 or above 384000 Hz are refused, and the sound ends with its data, or at the claimed length |
| D108 | a playlist with a negative count fills the memory, one with a count that is too high gets empty entries, only the first 4 bytes of the count are read, and names above 9 bytes are written behind their end | the list ends with the file, and names are cut |
| D109 | feeding the music resumes it while it is paused | it stays paused |
| D110 | an ambient whose first sound is missing never tries its other sounds, and one without pauses whose sound is empty makes the thread fail an assertion or spin | it tries the next one, after a second if it has no pauses |
| D111 | an ambient that plays its second sound plays the first one again before it, and so on | only the new sound is played |
| D112 | after a change of the ambient volume, the volume of the channel counts twice for sounds that play | it counts once |
| D113 | the random part of an interval is cut to 16 bits | it is complete |
| D114 | a pitch variance above 100 can give a pitch below 0, which OpenAL refuses | the lowest pitch is 1 % |
| D115 | the cache does not know for which use a stereo sound was split: one that was first played positional has only its left channel later, and the other way round it is not positional. The source of speech has the same defect | both uses work, except that a positional stereo speech line queued behind an unsplit line still plays only its left channel |
| D116 | a piece of music with another format than the one before it loses its first samples, because OpenAL refuses to queue both | it is complete |
| D117 | an ambient without pauses whose sound still plays when the next one is due waits another second, which is heard as a gap | it tries again after at most 50 ms, with the same next sound |

## Movies

`gemrb.movie` reads BIKi and Interplay movies. Both use the MVE resource type. `Movie.find` takes a
`gemrb.res.Manager` and a name. `Movie.open` takes ownership of the bytes. Both choose the decoder by signature.

- `size` gives the picture dimensions and `period` gives the frame duration as a fraction of a second.
  `read` gives signed interleaved PCM and the next picture. A final packet can have just sound. None means end.
  Picture numbers start at one and timestamps at zero microseconds. Open again to replay.
- Give `Movie.play` a clock, `Host` and `AudioBackend`. It presents a centered picture on a black game surface,
  feeds sound with `Settings.for_movie` and returns Completed, Skipped or Quit. A failed audio device leaves the video playing.
  The key s toggles the subtitles. Any other key, a mouse press, a controller button except Guide, Start and
  the right stick, and a touch with one finger skip the movie. Touch always works here, whatever `Events.touch_enabled` the game uses.
- The caller resolves the movie name, seen flag, music and ambients, and passes ordered subtitle cues. The overlay gets
  the surface, an optional string reference and a color. Give it an empty closure to omit text.
- Run `blood test blood/movie` and `blood test --guard blood/movie`. The tests use a controlled clock and recording devices.
  `blood bench -k movie` measures 60 pictures at 640×480 with sound and conversion. Divide 60 by the median in seconds for fps.

| C++ | Blood |
|---|---|
| `MoviePlayer`, `MoviePlayerControls` | `Movie.play` with `Events.dispatch`, `Cue` and the overlay |
| `BIKPlayer`, `GetBitContext` and the FFmpeg tables and transforms | `Bink`, `Bits`, `Bundles`, inverse DCT, RDFT and split-radix FFT |
| `MVEPlayer`, `ipvideo_decode_frame8`, `ipvideo_decode_frame16`, `ipaudio_uncompress` | `Interplay` with a common block decoder for both depths and signed predictors |
| Movie copies to `VideoBuffer` | `Picture.native` and `Picture.surface` for YUV 4:2:0, indexed color and RGB555 |
| `VLCPlayer` | MOV and WBM return Unsupported |

T548 ran the C++ cases marked confirmed. Source only means the C++ path was read and was not run.

| Id | C++ evidence | Blood behaviour |
|---|---|---|
| D810 | Source only. Bink reads an audio length even without tracks. | Start video at the indexed offset for zero tracks. |
| D811 | Source only. Bink assigns a channel count only for stereo. | Use one channel for mono. |
| D812 | Source only. Bink clamps large packets and ignores audio errors. | Reject packets that are larger than their frame or end inside a sound block. As in C++, decode the whole blocks that fit in the stated size and ignore the rest. |
| D813 | Source only. Interplay ignores video decoder errors, including opcode 6. | Fail before presenting the damaged packet or feeding its sound. |
| D814 | Confirmed. The second bars packet has three unsigned zero bytes. | Silence gives three signed zero samples. |
| D815 | Source only. Subtitle lookup selects the first cue early and can dereference the end iterator. | Clear before the first cue and keep the last cue through the end. |
| D816 | Confirmed. All nine Interplay clips copied the last frame again on the false return. | Return one picture per display marker. |
| D817 | Confirmed. Bink skipped a copy while feeding all four packets. Interplay fed twice before the first wait. Relative Bink wake timing is source only. | Use absolute deadlines, feed every due packet and present the latest due picture. |
| D818 | Source only. A skipped or moved block in the first Bink picture copies from a buffer that was never cleared. | The picture before the first one is black (luma 16, chroma 128). |
| D819 | Confirmed. C++ runs two chunks before playback and loses the picture that the second chunk of the solo clip shows. | It is the first picture, at 0 microseconds. |

## Host

`gemrb.host` has the window, drawing and input. It links `libSDL2` (2.0.18 or later), so building it needs the development files,
and a package that uses it writes `Dep { name: "gemrb.host", caps: [.Env, .Fs], allow_ffi: true }`.

- Provide `Sdl`, open a `Window`, and provide `Host.Sdl(window)`. The layer closes the window at its end. `Window.open` fails with
  `NoWindow` if there is no display. Give it `vsync` if the settings have no limit of frames (`CapFPS` 0), `ScaleQuality` as `quality`
  (`best` by default), and `gamepads` as false for `GamepadSupport` 0. It hides the pointer of the system, so the game has to draw its own.
- Draw on a `Surface` and give it to `Host.present`. A surface is memory in RGBA and needs no window, so drawing can be tested without
  one. Where C++ has several buffers, use several surfaces and `draw_surface`.
  It always blends: where C++ copies a buffer (`BlitFlags::NONE`), clear the target first.
- Give each `Message` of `Host.poll` to `Events.dispatch`, and `run` the `Delivery` with a block that calls the listener with that number.
  `Delivery` also tells if the mouse is to be captured or the text input is to end: the caller asks `Host` for it.
  `Host.poll` reads all events at once, so it already ends the text input at a press, a finger or a redraw, for the keys behind them.
- `fog_shapes` says what the fog covers, and `Surface.draw_fog` draws it.
- All blend modes are done for 8 pixels at once. A sprite of 1920 by 1080 takes 2 to 3 ms with `BLENDED`, about 5 with `ADD`,
  `MUL` and `MOD`, and about 6 with `SRC`, `DST` and `ONE_MINUS_DST`, measured with `blood test --release`. It depends on the machine.
- Tests need no display: set `SDL_VIDEODRIVER` to `dummy` with `Sdl.set_env` before `Window.open`, and send input with
  `Sdl.push_event`. `Window.shown` gives what the window shows.

| C++ | Blood |
|---|---|
| `Video`, `SDLVideoDriver`, `SDL20VideoDriver` | the service `Host` with the layer `Host.Sdl`, and `Window` |
| `VideoBuffer`, `BlitSprite`, `BlitGameSprite`, `BlitVideoBuffer`, `GetScreenshot` | `Surface` with `draw`, `draw_masked`, `draw_surface` and `sprite` |
| `DrawRect`, `DrawPoint`, `DrawLine`, `DrawPolygon`, `DrawCircle`, `DrawEllipse` and the like, `DrawRawGeometry` | `rect`, `point`, `points`, `line`, `lines`, `polygon`, `circle`, `ellipse` and `triangles` of `Surface` |
| `FogRenderer`, `FogMapData` | `Fog`, `fog_shapes`, `Surface.draw_fog` |
| `CreateLight`, `SpriteScaleDown`, `SetGamma` | `light`, `scale_down`, `Surface.adjust` |
| the wait in `SwapBuffers` | `frame_wait` with `Window.refresh_rate`; the caller waits |
| `Event`, `EventMgr` | `Input`, `Event`, `Events` and `Delivery`, with numbers for the listeners |
| `KeyMap` | `KeyMap.load`, `lookup` and `resolve`; the caller runs the function |
| `GamepadControl`, `DPadSoftKeyboard` | `Gamepad` and `SoftKeyboard`, which `Host.Sdl` drives; `Host.configure_gamepad` |
| `TouchInputEnabled` | `Host.has_touch` |
| SDL 1.2, the OpenGL shaders and the blitters for RLE sprites | not ported |

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D130 | the numbers of controller buttons are used as bit masks, so button A is never held, and Y counts as B and X together | each button has its own bit |
| D131 | the count of repeats of a key or button wraps to 0 after 255 | it stays at 255 |
| D132 | with a connected gamepad whose stick is at rest, the pointer is moved to its own place in each frame | no event |
| D133 | a light of 1 by 1 is drawn with a radius of 65535, which writes outside of its memory and crashes | it has one pixel |
| D134 | the distances in lights with a radius above 255 are cut to 8 bits, which gives rings | the light fades to its edge |
| D135 | keys without a character are cut to 16 bits and count as another key: Caps Lock as 9, 0 of the keypad as b | they keep their own number and have no character |
| D136 | the origin of a sprite that is scaled down is divided as an unsigned number, so a negative one becomes huge | it is divided as it is |
| D137 | the shader dithers wherever the stencil is above 0, so a sprite is never hidden completely | a stencil of 255 hides it, as `Sprite2D.h` describes and SDL 1.2 did. The stencil also works with the blend modes that ignore the alpha (`MOD`, `SRC`, `DST`, `ONE_MINUS_DST`), by mixing the result with the background |
| D138 | if the dead zone grows above the value of a stick that is held, the pointer moves in the opposite direction | the direction is that of the stick |
| D139 | lights with equal sides take the distance of the wrong octant, so they have a dark band and a dark middle | the light fades from its middle to its edge |
| D140 | a byte above 127 in a `keymap.ini` that is not UTF-8 is bound as a key | it is ignored |
| D141 | a screenshot is opaque, and a size of 0 means the whole screen | `Surface.sprite` keeps the alpha, and a size of 0 gives an empty sprite |

## World

`gemrb.world` has the areas, actors, items, spells, projectiles and the time of a game, and runs their ticks. It draws and plays nothing, and does not
depend on `gemrb.host` or `gemrb.audio`. A package that uses it writes `Dep { name: "gemrb.world", caps: [.Env, .Fs] }`.

- **Start:** `Rules.load`, `World.new(rules, seed)`, `load_game_tables`, then `load_area(name)`. The caller sets `game.current` and `game.current_area`:
  without a current area no time passes. `with_demo_game` of `gemrb.testkit.world` starts the demo for tests, without a party.
- **Ids:** `World` owns everything. Others keep an `ActorId`, `AreaId`, `DoorId`, `ContainerId`, `RegionId` or `ScriptableRef`, or the bare number, which `World.find`
  looks up. The lookups (`actor`, `area`, `door`, `core` and so on) give an `Option`, as the object can be gone. Change an actor in `modify_actor`.
- **Tick:** set `World.control` (view, flags, options), call `World.tick(now)` once for each pass of the main loop, with the time in ms, then `take_events`. It gives
  true if the game had a tick. The bit `DF_FREEZE_SCRIPTS` in `control.dialog_flags` is the pause: the view and the fade still go on.
- **Picture:** for the current area `update_drawing` of all its actors, then `begin_picture` once, then `draw_list`. It gives the objects in their order, with the walls that
  cover them. `draw_actor`, `draw_projectile`, `draw_compound` and `draw_particles` give the parts of one object, `draw_head_texts` the texts over it.
  Then `advance_weather` once. `draw_projectile` also moves the frames, so call it once for each picture.
- **Paths:** `Paths.mode` is `.Immediate` (the answer comes in the call) or `.Queued` (at the end of the tick). There are no threads.
- **Tests:** provide the `Off` layers for what a test does not need, or a layer that records its calls, as in `services_tests.blood`. The vectors are explained in
  "Comparison with C++" of [design.md](../openspec/changes/archive/2026-12-31-ws-11-world/design.md).

What the world asks others for, and who fills it in:

| Interface | For | Who |
|---|---|---|
| service `Effects`, with the layer `Effects.Off`. The functions behind it are plain ones in `gemrb.fx` | `apply_all` is the middle of `refresh_effects`, which the tick calls for each actor of the current area. `clean_up` comes before the scripts of an actor, and for bodies. `apply`, `apply_spell` and `apply_spell_at` apply effects, `undo_spell`, `add_equipping` and `remove_equipping` take them back or belong to worn items. `apply` asks for no protections, `World.apply_list` does | WS-16 ties the live layer over `gemrb.fx` |
| service `Scripts`, now only `Scripts.Off` | `run` a script, `execute` an action, `compile` a text into an `Action`, `check` a trigger. `execute` ends an action with `release_action` | WS-13. WS-16 ties the layer |
| service `GuiRules`, now only `GuiRules.Off` | `can_level_up` and `apply_feats`, whose results the world needs at once. `can_level_up` will get `mut World`, as a script needs it (decided on 2026-12-31, not in the code yet) | WS-15 |
| service `Creatures`, layers `Creatures.Files` and `Creatures.Off` | makes an actor from a CRE file | done |
| `World.saved_files` | changed areas and stores, packed in memory. `update_game` drops an area that nobody needs into it (`drop_areas`), and `load_area` takes it from there | done |
| `change_map` with `forced` | the first area of a game that starts or is loaded, as `enter_game` does it | WS-16 |
| `World.events` of `WorldEvent` | messages, sounds, songs, windows, pauses, fades, movies | WS-10, WS-15, WS-16 |
| `World.control`, `World.texts`, `World.tick` and the picture | the main loop, the input, the options and all pixels | WS-16 |

| C++ | Blood |
|---|---|
| `Scriptable`, `Selectable`, `Movable`, `Highlightable` | `ScriptCore` and `Motion` as fields, `ScriptableRef` for all kinds |
| `Interface::GameLoop`, `Game::UpdateScripts`, `Map::UpdateScripts` | `World.tick`, `World.update_scripts` and `tick.blood` |
| `Game`, `GlobalTimer`, `Calendar` | `Game`, `GlobalTimer`, `Calendar`, with methods of `World` in `party.blood`, `rest.blood`, `journal.blood` and `timer.blood` |
| `Map`, `TileMap`, `AreaAnimation` | `Area`, `Terrain`, `LiveAnimation`, and `load_area` |
| `Map::DrawMap` | `begin_picture` and `draw_list` |
| `PathFinder`, `PathFinderScheduler`, `TileProps`, `TraversabilityCache` | `PathFinder`, `Paths`, `Terrain`, `Traversability` |
| `Door`, `Container`, `InfoPoint`, `OverHeadText` | `Door`, `Container`, `Region`, `OverheadText` |
| `Actor`, `CombatInfo`, `PCStatStruct` | `Actor` with `ArmorClass`, `ToHit` and `PersonalStats` |
| `Inventory`, `Item`, `Store` | `Inventory`, `InventoryItem`, `Shop` |
| `Spell`, `Spellbook` | `LoadedSpell`, `Spellbook` |
| the questions to `EffectQueue` | `EffectList` of `LiveEffect` |
| `WorldMap`, `IniSpawn` | `LiveWorldMap`, `enter_spawns`, `check_spawns` and `exit_spawns` |
| `CharAnimations`, `ScriptedAnimation`, `VEFObject` | `CharacterAnimation`, `ScriptedAnimation`, `CompoundAnimation` |
| `Projectile`, `ProjectileServer`, `Particles` | `Projectile`, `make_projectile`, `Particles` |
| `DisplayMessage`, `SetEventFlag`, `Autopause` and calls of the sound | a `WorldEvent` in `World.events` |

These differences are checked by T625: each one has a section in `known_differences_world.txt` or a test of its own.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D830 | taking the mark of an actor off the search map paints its neighbours again within 9 feet (144 by 108 pixels) in immediate searches, but within a circle of 144 pixels, also those outside of their schedule, in queued ones. For a waypoint, the middle of that circle is the end of the path and not the actor | 9 feet around the actor, and only scheduled neighbours, in both modes |
| D831 | `ClearActions` with 1 or 2 stops at the first action that it has to keep, and keeps all actions behind it too (the run shows 1, the loop is the same for 2) | removes every action that it does not have to keep |
| D832 | mirroring an animation in true color crashes | mirrors it like the others |
| D833 | `GetEncounterLink` never ends on some world maps | the way back ends at the area where it began, on every map |
| D834 | the sneak attack of IWD2 works only on targets that are immune to it, or to the weapon, or that dodge it (`Actor.cpp:9768`) | works on targets that are none of these |
| D835 | an animation id below the first row of the avatars counts as a found row | there is no avatar for it |
| D836 | a worn item that cannot be used is lost if the backpack is full | the item goes to the backpack, or to the ground |
| D837 | an opcode outside of the table crashes `OverrideTarget` | it has no target of its own |
| D838 | a cone of cold that fills its area crashes | it fills the area |
| D839 | smoke without an animation clears all travel flags except the one for smoke | clears only the flag for smoke |
| D840 | a wild surge that rolls again fires nothing if the target is a place | fires the new spell at the place |
| D841 | with `SaveAsOriginal` 0, the flags of the doors of IWD2 are not converted on loading | always converts them |
| D842 | an actor that a door pushes away keeps its old tile until it moves again: its mark comes back there when a neighbour leaves | its mark comes back where it stands |
| D843 | an item on a pile whose file is missing shows the picture that its place had before | it has no picture |
| D844 | the time of the game in milliseconds wraps around after 4294967 ticks, about 40 days of the game, and a text over a head that shows then vanishes and stays pending | it goes on |
| D845 | a member whose area name changes while its area is loaded is afterwards in the lists of both areas | it leaves the old area |
| D846 | resting until all are healed never ends if a rest heals nobody, for example with a lasting penalty on hit points, and closing the gaps in the party never ends if two members share a slot | both end |
| D847 | a recovery rate of 0 in `intoxcon.2da` divides by zero | it removes no intoxication |
| D848 | the experience limit of a class in IWD2 is stored by the internal index of the class and read by its number, so each class has the limit of another one (`Actor.cpp:1936` and `8228`) | each class has its own limit |
| D849 | the bonus of a negative ability is computed from the unsigned number: -4 gives 2147483641 (`Actor.cpp:10425`) | -7, as the formula says |
| D851 | a creature file with a page of spells whose level or book the game does not have crashes | the page is left out, with a line in the log |
| D852 | a group of `spawngrp.2da` without anything in it, not even a level, counts below 0 and writes outside of its list (`Map.cpp:69`) | there is no such group |
| D853 | a `skillsta.2da` whose first row lacks a value makes C++ read outside of a list for every skill (`Actor.cpp:10453`, the run gave 0 instead of 2) | the row has the default value of the table |
| D854 | until something loads the list of special spells, resting until all are healed rests only once (`Game.cpp:2079`) | the list is always there, so the party rests until all are healed |
| D855 | with the option `SaveAsOriginal` set to 0 loading an actor of IWD2 crashes (`Actor.cpp:10622`, `CREImporter.cpp:867`) | it is loaded as usual |
| D860 | a stance that the kind of animation lacks, or an unknown kind, ends the program | there is no picture, and the animation goes on with other stances |
| D861 | equipment in true color crashes | it is drawn without a palette |
| D862 | the program ends without `avatars.2da` | an error in the log, and no avatars |
| D863 | a body or equipment whose first picture is missing crashes | the part has no picture |
| D864 | more than 8 mirror images are read outside of a table | there are at most 8 |
| D865 | a paper doll without two different pictures, or in true color, crashes | there is no doll without two pictures, and none in true color with colors |
| D866 | an actor without an animation crashes the questions about its circle, warmth and visibility | it is above the ground and warm |
| D867 | "ready" that `stances.2da` maps to turning the head never ends or crashes for a creature of PST without these files | it takes the file for "ready" |
| D868 | an armor above 3 and a weapon type above 2 are read outside of their tables (the run shows the armor) | the armor counts as 3, and such a weapon type changes nothing |
| D869 | the digit of a part is written behind the end of a name of 8 letters | the digit is dropped |
| D870 | a palette from a file is shared, so a change of one animation changes the others, and a pair twice | each animation has its own |
| D871 | the box and the drawing of a scripted animation that has ended or not begun are read outside of a table | there is no picture |
| D872 | changing the palette of a scripted animation in true color crashes | nothing changes |
| D873 | drawing a scripted animation whose picture is missing crashes | it has no part |
| D874 | a VVC file that is cut off gives undefined values, and offsets or sizes of the light near the ends of `i32` overflow (the second half is to confirm) | it is refused, and these numbers are limited |
| D877 | the random treasure of a bag is drawn once, when the bag is read first | a bag that is not open is read again at each look, so the treasure can be another one until the bag opens |
| D878 | charging an item adds with 16 bits, so a counter of 65535 (old saves, see D899) becomes 0 after a rest of one hour | it is filled up |
| D879 | a store that fills up charges takes the size of a pile for charges, so 12 gems sold to it become one | the size of a pile stays |
| D880 | an item whose type is above the table of types is looked up outside of it, with a random answer | it fits into no slot |
| D881 | the average damage of a weapon overflows 32 bits | it is limited |
| D882 | a ZZ weapon that is read before any item without a proficiency of its own has its bonus against race or alignment 0 | it always has the one of zzweaps.2da |
| D883 | the glow of a weapon reads an empty list if the picture of the palettes is missing | there is no glow |
| D884 | IWD2 crashes without `itemabil.2da` | no item is in it, so level and abilities do not count |
| D885 | gold above 65535 is lost when a creature drops all it has, as a stack counts with 16 bits | it is dropped in up to 16 stacks. What is above that stays with the creature, and all of it if gold has no item |
| D886 | an item without a row in `itemdial.2da` has a dialog with the name `*` | it has none |
| D887 | taking an item without a file out of a worn slot stops the program | it is taken off like any other |
| D888 | ammunition or a thrown weapon without a launcher that fits crashes, if the fist that takes its place is missing, has no file or no ability | the weapon has no ability |
| D889 | asking for the item of a slot behind the inventory stops the program | there is no item |
| D890 | a pile bought from a store that fits only in part is given in part, and the store keeps the whole piece | it counts as bought, and what did not fit comes back |
| D891 | taking more from a bag than it has would make up pieces, but C++ itself only ever takes one | what is there is given |
| D892 | taking several of an item that is no pile out of a bag would give one and lose the others, but C++ itself only ever takes one | one is taken, and the others stay |
| D893 | taking a part of a pile out of a bag loses the rest | the rest stays as single pieces |
| D894 | a store whose entry has a trigger crashes if nobody is selected | the trigger is asked for the game |
| D895 | a random treasure crashes if its table lacks a row, if it turns into a list that does not exist, or if it is a stack of 0 | there is no item |
| D896 | a number of the equipped weapon outside of the inventory stops the program when the creature enters its first area | it fights with its fists |
| D897 | in BG1 and Icewind Dale a leaving member keeps the critical items and gives all others to the first one | the critical items go to the first one, also worn ones and those that cannot be dropped, but not the fist, and the others stay. What finds no room falls to the ground where the first one is (C++ takes the area of the one who leaves), and stays where it was if there is no ground |
| D898 | an item without a file in the other hand stops the program | the hand counts as empty |
| D899 | an item for the day that has no charges has 65535 after it is used | it stays at 0 |
| D900 | a copied spell book shares its spells with its source: when the copy casts, the spell of the source is used up (`Spellbook::CopyFrom`) | the copy has spells of its own |
| D901 | the list for the action bar keeps its old entries after `CreateSorcererMemory`, `ChargeAllSpells` and `RemoveEquippingEffects` | the list follows the book |
| D902 | when an effect that gives bonus slots to one level (parameter 2 of 0x200) ends, the memorized spells go from the next level: the opcode counts the level from 1 (`fx_bonus_wizard_spells`, `fx_bonus_priest_spells`), and `RemoveBonusMemorizations` from 0. So the level of the bonus keeps spells without slots, and for the highest level a page is added, which crashes at 17 | the spells go from the level that had the bonus |
| D903 | in IWD2, learning a known spell again crashes if its level has no page: whether it is known is asked with another level than the one where it is memorized (`Spellbook::LearnSpell`) | no crash: a spell that is known in the level of its list is not learned again, and without a slot it is not memorized |
| D904 | in BG2, learning a spell crashes if the file of a known spell of the same level is missing | a spell without a file has no name and comes last |
| D905 | bonus slots for level 17 or above crash | they are ignored |
| D906 | in IWD2, each spell that a paladin learns brings him a slot: `AddKnownSpell` compares with the number of the book of songs of the older games (3), which is the book of the paladins in IWD2 | only innate abilities (8) and songs (9) bring their own slot in IWD2 |
| D907 | when bonus slots end, spells go that still have a slot: `RemoveMemo` takes as many spells as there were bonus slots and not as many as have no slot any more, and for a negative bonus it takes all. In a book that needs no memorizing it takes copies of the last spell only, so the others keep copies without a slot | a level whose slots with bonus are not above its own slots loses nothing. In the others the effects that end are undone from the last to the first: a number is taken away, and doubled slots are halved, rounded down. The bonus for the ability is left out of this, as it is added after all effects. A level keeps as many spells as are left then, and never fewer than fit into its own slots. In a book that needs no memorizing the number counts for the copies of each spell |
| D908 | in IWD2, a spell whose level in the list of its class is not the one of its file, or not the one that was asked for, is learned again each time and then stands several times in the book. The cause is that of D903: `FindSpellType` corrects the level after it was taken for the question | the question uses the level of the list, so the spell stays once in the book and is only memorized |
| D909 | a number of a spell of -1000 or below reads in front of the table of books, except in IWD2 (`GetType` in `Spellbook.cpp`; read in the source, no run, as the answer is random) | there is no such spell |
| D910 | damage never lowers the morale at half and a quarter of the hit points, as the damage is added to what is left instead of taken away (`Actor.cpp:4532`) | the morale falls by 2 or 4 when a blow goes below them |
| D911 | damage to an actor whose highest hit points are 0 divides by zero (`Actor.cpp:4531`) | the morale stays |
| D912 | a tortoise shell with exactly as many points as the damage breaks, and the whole damage goes through as well (`Actor.cpp:4401` and `4420`) | it breaks and takes the damage, so the blow does nothing, like others that are absorbed |
| D913 | in PST the armor spell ends with the first blow, which also skips all resistances: its points are looked up with -1 for parameter 2, which no effect has (`Actor.cpp:7773`) | the points of the spell go down, and it ends when they are used up. The damage that is left goes on to the resistances |
| D914 | in IWD2 a bonus against a kind of damage is lost if the kind can be reduced, as the reduction replaces it (`Actor.cpp:7861` and `7873`) | both count |
| D915 | in the second edition a target with improved invisibility is easier to hit by 4, as a higher number is worse there (`Actor.cpp:7325`) | it is harder to hit by 4 |
| D916 | in IWD2 a bonus of the armor class against a kind of creature makes the target easier to hit (`Actor.cpp:7343`) | it makes the target harder to hit |
| D917 | with two weapons the damage bonus for the left hand counts for both hands, and twice for the left one (`Actor.cpp:6974` and `6999`). The tables of the games have 0 there | each hand has its own bonus once |
| D918 | without `ProperBackstab` (BG1, both Icewind Dales of the second edition and PST), a backstab never works unless an effect allows it (`Actor.cpp:9828`) | the position does not matter in these games, so an invisible attacker is enough |
| D919 | with the option for sneak attacks, a thief of the second edition never weakens the victim, and each hit applies a spell with the name `*` instead (`Actor.cpp:9691`) | `*` is no spell |
| D920 | in IWD2 hamstring and arterial strike work once: then the name of their spell is empty instead of `*`, so no new one is set, and later sneak attacks keep the smaller dice (`Actor.cpp:9797`) | the name is `*` again |
| D921 | the sound of dying from the tables is played only if the creature has a line for it, and not if it has none (`Actor.cpp:5652`) | it is played if there is no line |
| D922 | an attacker with a line for the attack plays the sound of the table as well (`Actor.cpp:4992`, `found` never changes) | the sound of the table comes only without a line |
| D923 | a loss of reputation that is larger than what is left gives the highest reputation, as the number has no sign (`Actor.cpp:5740` and `4512`, `Game.cpp:1396`) | it stays at the lowest |
| D924 | in IWD2 the bonus of a cleric of Bane looks at the kit of the victim (`Actor.cpp:3364`) | it looks at the kit of the cleric |
| D925 | the program ends when somebody attacks a target that is dead or cannot be seen (`Actor.cpp:7443`), has the state of a tortoise shell without its effect (`4399`), dies in no area without a killer (`5706`), or dies as no member in a game without a party (`5834`, only in the mode without a protagonist) | there is no attack, no shell, no killer, and the things are dropped |
| D926 | a product below 0 is divided by 100 without a sign, so -10 percent of the hit points are a damage of 42949666 (`Actor.cpp:4357`), and a saving throw below 0 with a percentage against its school always succeeds (`Actor.cpp:3252`) | the sign stays in both |
| D927 | in PST Dead Truce and the token make a target easier to hit by 4 and 3, as a higher number is worse there (`Actor.cpp:7331` and `7335`) | they make it harder to hit by 4 and 3, as with D915 |
| D928 | the number in the message of a healing has no sign, so -5 is 4294967291 (`Actor.cpp:4610`) | the number has its sign |
| D930 | the row of buttons of the last class that was asked for becomes the default row, so a class without a row of its own gets those of somebody else (`Actor.cpp:10030`) | the default row stays as it is |
| D931 | a magic device whose ability is missing or has no effects reads outside of a list, and a skill of 0 ends the program (`Actor.cpp:9494` and `9499`) | the level is 0, and somebody without the skill tries with 0 |
| D932 | the sounds of creatures that stand around divide by the time of the next comment, which ends the program if it is 0 (`Actor.cpp:3893`) | 0 counts as the first run |
| D933 | hiding looks at the light of the area on the screen, also for somebody in another one, and ends the program without such an area, or in IWD2 without `crelight.2da` (`Actor.cpp:11186` and `11194`) | the light is that of the own area, and without the table the race changes nothing |
| D934 | a dream that gives a power ends the program if nobody is in the party (`Game.cpp:1748`) | nobody learns it |
| D935 | with a low reputation, members who are no paladins or rangers, or whose kit is an exception, keep their happiness, as the function ends before it (`Actor.cpp:916` and `922`). So nobody but the fallen gets unhappy at the lowest steps | everybody has the happiness of the table |
| D950 | the block of effects changes the spell itself, so the durations and the bonuses for saving throws grow with each question for the same copy (`Spell::GetEffectBlock`) | each question starts from the file |
| D951 | casting a spell without an ability for the level crashes, also at a place through `ApplySpellPoint` (`Interface.cpp:3683`; read, not run): a spell without abilities, or a level below 0 after the modifier of a wild mage or a bonus for the level (a wild mage of level 3 with the modifier -4, or anybody with a low bonus) | a level below 0 counts as 0, so the cast has the time of the first ability, as `GetCastingDistance` has its range. Without abilities the cast takes no time. The effects of the spell itself stay in both cases |
| D952 | a wild mage without columns in `lvlmodwm.2da` crashes | he has no modifier and draws nothing |
| D953 | damaged lists of the spells of IWD2: a spell in `listdomn.2da` or `listmage.2da` that `listspll.2da` does not have ends the game with an assertion; if `listdomn.2da` is missing or has only the names, `IsDomain` reads behind the end of an empty list for each row of `listspll.2da` (the run has only the names, the missing file is read from the source); if `listspll.2da` has only the names, each spell gets the book of the wizard | the row is left out; there is no domain; a spell has the book of the first class with level 0 |
| D954 | the levels of a class whose number `classes.2da` does not have, between those of others (19 and 20 in bg1), are read outside of a list | such a class casts nothing |
| D955 | the kit of a spell of IWD2 below 0x8000 gives the logarithm of 0 as a whole number, which is undefined (`CREImporter::FindSpellType`) | there is no domain |
| D956 | the modifier for the duration of songs counts for psionic spells and not for songs, as the kind of the spell is compared with the number of a book (`Spell::GetEffectBlock`) | it counts for songs only |
| D957 | a stat of `splfocus.2da` from 256 on is read behind the list of the stats (`AddSpellFocusBonus`) | such a school has no bonus |
| D958 | a BMP with a palette whose file ends before its 16 or 256 colors keeps what the memory held for the missing ones, as `BMPImporter::Import` does not look whether a read succeeded | they are opaque black, like the colors that a file does not declare (D42) |
| D959 | in IWD2 a creature whose file has the number -1 for the equipped weapon has the bonus slots for an ability twice after loading, until its next refresh: `CREImporter` reads the books before the things there, and the choice of the best weapon refreshes the actor, before `InitStatsOnLoad` adds the slots | they are there once, as in the other games |
| D960 | all projectiles of a kind share the data of their area, so a web that filled its area once makes all later webs scatter at once, and two walls share the place of the last one (`ProjectileServer.cpp:122`, `Projectile.cpp:1152` and `1711`) | each projectile has its own |
| D961 | a projectile with the number 0 that makes the one below it makes itself again without an end (`Projectile.cpp:178`) | it makes none |
| D962 | a line without a way, for example at the place of its caster, reads outside of a list (`Projectile.cpp:1051`) | it hits nobody |
| D963 | a wall whose file has no area ends the program (`Projectile.cpp:253`) | it flies like any other projectile |
| D964 | an area with dead magic lets everybody cast, as `CanCast` asks the wrong flags (`Scriptable.cpp:1110`) | nobody casts there, except for high level abilities |
| D965 | these wild surges end the program or read behind the end of a list: a code without the number behind the point (it only reads), a table without the row, a roll again whose cast fails, and a random target when nobody counts as one (`Scriptable.cpp:1472`, `1512`, `1546` and `740`) | a missing number is 0, without a row or a target the cast goes on unchanged, and after a failed cast there is none |
| D966 | casting a spell or using an item without an area ends the program (`Scriptable.cpp:1110`, `Actor.cpp:9574`) | nothing is cast or used |
| D967 | an animation made of others ends the program if an entry is neither VEF nor 2DA but says so, or if it contains itself, a file that is cut off gives undefined entries (`VEFObject.cpp:97`, `147` and `204`), and one that is not single ends it in every picture, as its walls are asked of a null pointer (`Map.cpp:1088`, `1394`) | the entry shows what was found, one inside of itself ends, the file is logged and shows nothing, like one with a wrong signature, and one that is not single has no walls |
| D968 | sparks with a color above 12 read outside of the colors, and a box without a size divides by zero (`Particles.cpp:158` and `283`) | they have the first color, and the box has no sparks |
| D969 | the sparks of a projectile appear at the wrong place when the view is not at the corner of the area, as its position is taken away twice (`Projectile.cpp:1820` and `2019`) | they appear at the projectile |
| D970 | a projectile that pops in and out, or a line, ends the program if its animation is missing (`Projectile.cpp:1850` and `1902`) | nothing is drawn |
| D971 | a spell is thrown back by name a limited number of times only if its first effect has the name of the spell as its own resource (`EffectQueue.cpp:928`) | the name of the spell counts |
| D972 | the animation in the center of an explosion is thrown away, and a new one without tint and direction shows at the corner of the area (`Projectile.cpp:1503`) | it shows at the explosion |
| D973 | the trail of a projectile is drawn before everything else and has the light of the corner of the area, as only its picture knows the place (`Projectile.cpp:677`, `Map.cpp:1085`) | it has the order and the light of its place |
| D974 | a pillar whose animation has more than 16 cycles writes behind the list of its pictures (`Projectile.cpp:91`) | it has the first 16 |
| D975 | a wall without a size ends the program, also the wall of fire that GemRB brings for BG2, `spfirewl.pro` with the number 98 (`Projectile.cpp:1184`) | it hits nobody, and ends after its time |
| D976 | a rest casts nothing and says that nobody is hurt until some spell was loaded, as only `GetSpecialSpell` reads `splspec.2da` (`Game.cpp:2079`, `GameData.cpp:724`) | the table is read when it is needed |
| D977 | the tint of a projectile, a trail or the center of an explosion is the color 16 of a gradient of `Palette32`. That is MPALETTE in all games but PST, usually with 12 columns, so C++ reads the color 4 of the next row, and behind the end of the picture for the last ones (`Interface.h:653`, `Projectile.cpp:280`, `663` and `1518`) | it is the color 6 of the gradient, which C++ means for short rows |
| D978 | an explosion with a count of targets hits one more, as the count is asked before it is lowered (`Projectile.cpp:1279` to `1291`) | it hits as many as the count says, and by levels the one who uses it up is still hit |
| D979 | a wild surge that sets the kind of target or takes a random one applies the effects on the caster before the change and once more after it (`Scriptable.cpp:821` to `835`, `705` and `744`) | they are applied once, after the change |
| D980 | after a wild surge to a random target the projectile still flies to the old one, and the message names that (`Scriptable.cpp:718` to `732` and `853`) | it flies to the new target, which the message names |
| D981 | a wild surge that changes the saving throw does nothing, as the projectile has its effects already (`Scriptable.cpp:751` to `757`) | the effects of the projectile get the change |
| D982 | each further projectile of a cast gets the bonus of a focus and the factor for the duration once more, as the effects of the spell are changed in place (`Spell.cpp:228` to `262`) | each one has them once |
| D983 | a touch hits a target of the right kind without a roll, and one of the wrong kind with a good roll (`Projectile.cpp:462`) | the wrong kind is never hit, and the right kind needs the roll, except if the caster is no actor |
| D984 | a fragment with a random place moves the explosion itself, as its place is given by reference (`Projectile.cpp:1463` and `1773`) | only the fragment has the random place |
| D985 | a line or lightning without an area hits only neutrals if its caster is gone (`Projectile.cpp:965`) | it hits all, as with its caster |
| D986 | the clock of a projectile goes on while the game is paused or the time stands still, so it jumps ahead afterwards (`Projectile.cpp:744` to `753` and `1315` to `1323`) | after a time stop it goes on from where it was, and so it does if it is updated while the game is frozen. After a pause, a dialog or a fade in which nothing updates it, it still jumps, as in C++ (open, `review-stage12-2.md`, finding 1) |
| D987 | the seven colors of a smoke are 32 places apart in its palette, although each has 12 (`Projectile.cpp:667`) | they are 12 places apart |
| D988 | the overlay of entangle is shown and taken away again if its bit stays on (`Actor.cpp`, `pcf_entangle`) | it is shown as long as the bit is on |
| D989 | an overlay that starts again while the old one fades out is missing as long as the effect lasts (`Actor.cpp:9315`) | it comes back at once |
| D990 | the parts of an animation made of others are drawn at the corner of the area (`VEFObject.cpp:160`) | they are drawn at the place of the whole, with the offsets of the table |
| D991 | a part of such an animation gets its start and its end in the wrong order, and its length is multiplied by 15 although it is in ticks already (`VEFObject.cpp:71`, `75` and `116`), and one whose parts are all over, or that has none, stays in the area for ever | the length is the end less the start, in ticks, and the whole ends when no part is or will be shown. This also holds for one inside of another, which then ends the outer one too early (open, `review-stage12-2.md`, finding 2) |
| D992 | a cone that crosses the direction 0 misses or wrongly hits those at exactly its height, as its offset does not count for them (`Projectile.cpp:1132` to `1141`) | the offset counts for all |
| D993 | the flames of a slow projectile that fill its area can get a speed of about 65530, as up to 7 are taken away without a sign (`Projectile.cpp:1621`) | the speed is at least 1, also for a projectile of speed 0, whose flames should be there at once (open, `review-stage12-2.md`, finding 3) |
| D994 | a wild mage has several levels in one cast: a second question gets no modifier, a roll of 0 is rolled again, and the end of the cast rolls and tells another one, which is left for the next cast (`Actor.cpp:5276` to `5301`, `Scriptable.cpp:956`, `1036` and `1402`) | one roll and at most one message for each cast, also if it is 0, which end with the cast |
| D995 | one of the two bits for blending a projectile also sets the flag for both, which wins (`Projectile.cpp:1994` to `2002`) | each combination has only its own mode |
| D996 | the projectile of a spell for the dead follows its target, as the distance is compared with another number than the one that means none (`GSUtils.cpp:2050`, `Scriptable.cpp:1069`). One that does not follow gets no goal, so it stays at its start, and explodes there (`Projectile.cpp:845` to `849`) | it flies to the place where the target is at the launch, does not follow it afterwards, and still hits it on arrival |
| D997 | a negative size of a tile in a PRO file makes the loops for fragments run until their numbers wrap around (`Projectile.cpp:1480`) | 0 or less is 64 |
| D998 | sparks are removed if their area is updated twice within 33 ms (`Particles.cpp:247`, `Map.cpp:1101`) | they stay as they are until the time is over |
| D999 | rain and snow end within moments after each new hour: if the roll says that it goes on raining, the mark for "asked in this hour" stays off, so C++ rolls again in each picture until the answer is no (`Game.cpp:1445`, `2387` to `2400`; seen in the run of 2.13.3) | one roll in each hour, and what falls goes on if it says so |
| D1000 | an actor that leaves an area through an exit still sets off the traps behind the exit in the list of the old area in the same tick, if its new place lies in one of them (`Map.cpp:584` to `592`; seen in the run) | whoever has left the area is skipped, as in the loop for the scripts (`Map.cpp:488`) |
| D1001 | when the last member leaves the party, `LeaveParty` selects `PCs[0]` of the empty list and reads behind its end (`Game.cpp:354`; read, not run) | nobody is selected |
| D1002 | the view does not center on an actor who stands exactly at its upper left corner, as `MoveViewportTo` compares his place with the corner before it takes half of the view away (`GameControl.cpp:1782`; read, not run) | it centers |
| D1003 | `DrawMap` lets all actors of the last queues rest, also one who has gone to another area since the tick: his place is looked up in the area that he left, so he can become idle in view, or lose the mark that he has caused a pause (`Map.cpp:1026` to `1049`; read, not run) | whoever has left the area is skipped |
| D1004 | undoing a spell takes a permanent change back with `0xffffffff - p`, which is one less than `-p`: undoing +3 takes 4 away, and undoing 0 takes 1 (`EffectQueue.cpp:1467`; seen in the run) | it takes back `p`. Committed vectors have the result of C++, and their tests undo it |
| D1005 | half of a negative first parameter is a huge positive number, as `CheckSaves` divides it without its sign: half of -10 is 2147483643 (`EffectQueue.cpp:1064`, `1071`, `1075`; seen in the run) | half of -10 is -5 |
| D1006 | of two effects in a list that must not stack, each sees the other one, so neither works, and one that works stops as soon as another one comes (`EffectQueue.cpp:1251`; seen in the run) | the first one in the list works. A new one waits as long as there is any. As in C++ its time goes on meanwhile, so it can end without having worked or told its text, and two effects without a source count as the same source |
| D1007 | the text of an effect that waits because of D1006's rule comes again in each refresh, with its sound, as only a handler that runs ends the first application (`EffectQueue.cpp:1244`, `1256`; seen in the run) | the text comes once, when the effect starts to work |
| D1008 | a protection from a text is compared with the first parameter of the effect and not with its text, and a parameter of 0 fits any protection (`EffectQueue.cpp:1245`; seen in the run) | the text that would be shown is compared |
| D1009 | the effects that start again after loading start again in each refresh: they are resisted again, a delayed one never comes, and one that ends gets a length far too long (`EffectQueue.cpp:437`, `1145`; seen in the run) | they only get `first_apply`. Resistances, hostility, the place and the times are done once |
| D1010 | a creature summoned by an effect with a delay or an absolute end practically never vanishes: `CreateUnsummonEffect` only makes a length of the end if the timing is 0x1000, else the end itself is taken for a length (`EffectQueue.cpp:397`; seen in the run) | it vanishes when the effect ends |
| D1011 | in PST a summoned creature vanishes 15 times too early, unless the effect has the flag for simple durations: its time is given in seconds and counted as ticks (`EffectQueue.cpp:397`, `1187`; seen in the run) | it vanishes when the effect ends |
| D1012 | removing "only the first spell" a second time before the next clean up finds the spell that has ended already, tells its text again and removes nothing (`EffectQueue.cpp:1661`; seen in the run) | effects that have ended are passed over |
| D1013 | a dispel works if the roll is below the chance, so in 49 of 100 cases at the same level, where the comment says 50, and one case too few at all other levels (`EffectQueue.cpp:1730`; seen in the run) | the roll can be the chance itself. A 1 always fails and a 100 always works, as before |
| D1014 | the evasion of `splprot.2da` in IWD2 asks for the saving throw of the will, where the comment says reflex (`EffectQueue.cpp:2464`; seen in the run) | it asks for the reflexes |
| D1015 | the weights of a list of texts are shifted by one text: the first one comes for only one number, and behind the last one the program ends. Weights whose sum is the length of the list are ignored (`SrcMgr.cpp:47`; seen in the run) | each text has its own weight. An empty list, or one with only weights of 0, gives no text |
| D1016 | an effect with an opcode of 512 or more reads outside of the list of opcodes (`EffectQueue.cpp:437`, `696`, `715`, `1451`, `2340`, `2360`), and an unsummon effect in a game without that opcode uses a null pointer (396). In `splprot.2da` a count of summoned creatures needs an area (2450), a stat of 256 or more reads outside of the stats (2504), and a row that names itself never ends (2429). A timing that does not exist ends the program (1226), as do an effect without a target that must not stack (1251), a kind of target that needs an owner, a target or an area without one (494 to 640), and somebody who leaves during the loop over an area or the party (read, not run) | such an opcode or timing ends the effect, there is no unsummon effect, such a row fits nobody, and a kind of target without its owner or area reaches nobody. The loops take their ids first and pass over who is gone, or has left the area or the party since. "Fits nobody" is about the row itself: a row that negates it (0x104) fits everybody |
| D1017 | the end of a very long effect wraps in 32 bits, so it ends at once or far too early (`Effect.cpp:183`, `EffectQueue.cpp:1194`; seen in the run) | it stays at the highest number |
| D1018 | the malus of a sneak attack without a spell of its own, which the victim shall have according to the comment, hits the attacker: the target of both effects is the one who causes them (`Actor.cpp:9701` to `9709`; read, not run) | the victim has it |
| D1019 | a row of `splprot.2da` for the moral alignment compares the whole true neutral alignment of nobody (0x22) with the part for good and evil of the target (`EffectQueue.cpp:2425`; seen in the run). Without a person as owner no target has the same | nobody counts as neutral, so a neutral target has the same |
| D1020 | a poison, a disease or a regeneration of a percentage divides by 0 with less than a second left, which ends the program (`FXOpcodes.cpp:958` to `968`; read, and the run has only longer ones) | it counts at least one second. Without an end the part of a second is 0, as in the run |
| D1021 | the limit of 18 for the spell strength of Heart of Winter never works, and neither does the exceptional strength, as the kind is overwritten before both tests (`FXOpcodes.cpp:2346` to `2371`; seen in the run) | both work. The die is rolled once, and a strength that is above 18 already is not lowered. Only a warrior gets the exceptional strength of the class table, and nobody loses his own |
| D1022 | in the third edition bonuses of different size for one ability add up, as only effects with the same number are counted, and one that was set aside does not come back when the better one ends (`FXOpcodes.cpp:895` to `932`; seen in the run) | only the highest bonus and the lowest malus count, in each refresh anew, and no effect is changed. Permanent ones are not touched |
| D1023 | the dispel of a magic weapon has its two levels swapped, so a stronger dispeller has less chance (`FXOpcodes.cpp:2661`; seen in the run) | the level of the dispeller counts for him |
| D1024 | in the enhanced editions the die for the length of a blindness is 65536 times too large, and it is rolled again in each refresh (`FXOpcodes.cpp:3083` to `3086`; seen in the run) | the sides are the high word, and it is rolled once |
| D1025 | of two equal diseases neither works (`FXOpcodes.cpp:3157`; seen in the run) | the last one works |
| D1026 | with another poison in the list, two equal ones can both work or both rest, as one number counts effects of the same size and the other one all of them (`FXOpcodes.cpp:1936`; seen in the run with a third one in front, where both work) | the last one works |
| D1027 | the penalties of a disease to the armor class and to hit are lost in the same refresh, as the sums are written over (`FXOpcodes.cpp:3213`, `3214`; seen in the run) | they are part of the sums |
| D1028 | the icon of a disease and of regeneration, and the state "diseased", show only in the ticks that do something (`FXOpcodes.cpp:3151` to `3259` and `3491` to `3535`; seen in the run for the icons. The state needs a `splstate.ids` that goes up to 250) | they show in each refresh in which the effect works |
| D1029 | a permanent bonus of exceptional strength, blindness, the poison of an envenomed blade or, in the enhanced editions, improved invisibility stays in the list and changes the base again in each refresh (`FXOpcodes.cpp:3470`, `3097` to `3101`, `2003` and `1773` to `1779`; seen in the run) | the strength changes the base once and is done. The others change only the values of now, so that a cure takes them away |
| D1030 | removing the curse of a named thing uses a null pointer for the first empty slot (`FXOpcodes.cpp:2042`; seen in the run, which it ended) | empty slots are passed over |
| D1031 | a percentage of a base below 0 gives about 42949672 for the chance to hit, as D926 (`FXOpcodes.cpp:2570`; seen in the run) | the percentage has a sign |
| D1032 | bonus slots of a wizard with 0x200 double one level and then also add to the tenth level (`FXOpcodes.cpp:2303` to `2316`; seen in the run) | they double this level and nothing else |
| D1033 | the same of a priest adds its own number of the level instead of doubling, and the number 0 changes a level far outside (`FXOpcodes.cpp:2769` to `2773`; seen in the run without the 0) | as D1032 |
| D1034 | in PST the charm of a mage takes away all other effects of its spell in each refresh, and so does a blur next to another one (`FXOpcodes.cpp:1269` to `1276` and `2816` to `2823`; seen in the run) | only when it starts |
| D1035 | a permanent slowness lasts one refresh (`FXOpcodes.cpp:2247` to `2271`; seen in the run) | it stays until it is cured |
| D1036 | in the refresh in which an older charm ends, or while a newer one waits for its time, nobody is charmed by the other one, as one count has the ended and waiting ones and the other one not (`FXOpcodes.cpp:1167`; seen in the run) | only charms that work now count |
| D1037 | a permanent invisibility puts its bonus of 4 to hit into the base, where it stays after the cure (`FXOpcodes.cpp:1745`; seen in the run) | the bonus is there as long as the invisibility |
| D1038 | of a permanent haste only the state stays after one refresh: speed, kind and icon are gone (`FXOpcodes.cpp:1548` to `1589`; seen in the run) | all of it stays until it is cured |
| D1039 | whether a weapon for two hands forbids a bonus is asked of the first weapon slot and not of the weapon in use (`FXOpcodes.cpp:989` to `994`; seen in the run) | the weapon in use |
| D1040 | after a sleep in PST the sleeper stands up 15 times too early, as seconds are taken for ticks, and after a sleep without an end the time wraps (`FXOpcodes.cpp:2219` to `2221`; seen in the run) | he stands up when the sleep ends, and not after one without an end |
| D1041 | turning around an alignment without its part for law reads outside of a table (`FXOpcodes.cpp:2620`; read, not run) | such an alignment does not change |
| D1042 | a protection from a spell level below 0 shifts by a negative number, which is undefined (`FXOpcodes.cpp:3576`; read, not run) | it does nothing |
| D1043 | a loss of more reputation than there is gives the highest reputation in the enhanced editions, as D923 (`FXOpcodes.cpp:3666`; seen in the run) | the lowest one |
| D1044 | a script for a slot of 8 or more ends the program (`FXOpcodes.cpp:3312`, `Scriptable.cpp:122`; read, not run) | nothing changes |
| D1045 | a permanent confusion lasts one refresh, as the test asks for a timing that the queue has changed before (`FXOpcodes.cpp:4196` to `4210`; seen in the run) | it stays until it is cured |
| D1046 | the glow of a cast that asks for the picture of the hit writes this picture into the shared table, so all later glows of this number have it (`FXOpcodes.cpp:4565` to `4568`; seen in the run) | only this one effect has the other picture |
| D1047 | the protection from weapons of the kind 13, without the chosen flags, never looks at the flags, as its mask is 0 (`FXOpcodes.cpp:3968` to `3974`; seen in the run) | the kind 12 protects from weapons with all of these flags, the kind 13 from those with none of them |
| D1048 | a stone skin with dice in the enhanced editions rolls its skins in each refresh from its last result, and the test for 0 comes before the roll (`FXOpcodes.cpp:6278` to `6296`; seen in the run) | one roll, before the test |
| D1049 | a bit that is set with `STAT_BIT_OR_PCF` starts from the base, so each bounce and the minor globe delete the bits of the ones before (`FXOpcodes.cpp:5041`, `5809` to `6426`, `EffectQueue.h:93`; seen in the run) | the bits add up |
| D1050 | in IWD2 disabled casting of mages stops clerics, and that of clerics stops mages (`FXOpcodes.cpp:4710`; seen in the run) | each stops its own |
| D1051 | detecting an alignment reads outside of its table from the kind 6 on (`FXOpcodes.cpp:3795`; read, not run) | nothing happens |
| D1052 | an item in the backpack with up to three names counts the names that are there, and then chooses among the first ones, so with the second name missing and the third one there it makes a thing without a name, and at the end of the effect everything that the target carries goes (`FXOpcodes.cpp:3996` to `4011`; seen in the run) | it chooses among the names that are there |
| D1053 | finding traps, secret doors or illusions by an effect on somebody without an area uses a null pointer (`FXOpcodes.cpp:4883`, `4884`; read, not run) | nothing happens |
| D1054 | a polymorph that changes only the animation takes the 24th row of `polystat.2da`, but the table of IWD2 has 23, so it reads behind the list (`FXOpcodes.cpp:4449`; read, not run) | the last row, which is the animation in all tables |
| D1055 | a permanent aid, bless and level drain change the base again in each refresh (`FXOpcodes.cpp:4227` to `4234`, `4258`, `6222` to `6226`; seen in the run) | only the modified stats change, and the end of the effect takes it away, as D1029 |
| D1056 | the change of a level drain to the number to hit is written over before each attack, and in the second edition it would help (`FXOpcodes.cpp:6229`; seen in the run) | hitting becomes harder in all games |
| D1057 | the protection from weapons starts again in each refresh, and the kinds 12 and 13 then read a parameter that the first one has written over (`FXOpcodes.cpp:3922` to `3980`; seen in the run) | it is translated once. The parameters 3 and 4, and for the kinds 12 and 13 the first parameter -1, are the mark for it, so an effect whose file has them already is not translated |
| D1058 | putting on a thing with effects after a delay refreshes the wearer, where the same effect puts it on again, until the stack is full (`FXOpcodes.cpp:3763` to `3776`; read, not run) | it is put on once |
| D1059 | a removal from the inventory after a delay works again in the refresh that the first worn thing causes, and tells of the loss twice (`FXOpcodes.cpp:4015`; seen in the run) | it works once |
| D1060 | a polymorph with a delay ends all polymorphs when it starts, also itself, so it lasts one refresh (`FXOpcodes.cpp:4412`; seen in the run) | it ends the others |
| D1061 | an effect with a delay that casts a spell, also on somebody with a type of thing, is still alive while it casts, so a spell that refreshes its target makes it cast again without an end (`FXOpcodes.cpp:4771` to `4779`, `4816` to `4824`, `5478` to `5485`; read, not run) | it has ended before it casts, as D1150 |
| D1062 | an effect with a delay that applies another one is still alive meanwhile, so a magic weapon from the file refreshes the target and is made again without an end (`FXOpcodes.cpp:5378` to `5457`; read, not run) | the inner effect works once in each refresh |
| D1063 | a prison tells in each refresh that somebody has died, so the morale of all who are near falls or rises without an end (`FXOpcodes.cpp:6050`; seen in the run) | once, when it begins |
| D1064 | a sanctuary writes over the overlays of other effects, as they share the stat, and its cure takes them all away (`FXOpcodes.cpp:5008`, `5114`; seen in the run) | it sets and takes only its own. A bit that another overlay has too is back at the next refresh |
| D1065 | whoever finds an illusion asks for the levels 0 to 8 one after the other, which does not pass over what has ended already, so an effect tells its school up to nine times, and effects of the power 9 stay (`FXOpcodes.cpp:4913` to `4916`, `EffectQueue.cpp:1658`; seen in the run) | one question for all levels: each effect ends and tells once |
| D1066 | a level drain lowers skills below 0, and with no hit points left its limit gives one (`FXOpcodes.cpp:6214` to `6217`, `6232` to `6235`; seen in the run) | it lowers a skill to 0 at most, and no hit points are added |
| D1067 | the owner of a familiar is never noted, as its marker is cast by the familiar itself, which is never in the party (`FXOpcodes.cpp:5795` to `5798`; seen in the run) | the owner is the caster if they are in the party, otherwise the summoner. After the upgrade to Throne of Bhaal there is none, and the number of before stays |
| D1068 | a familiar who gets a thing without a first member in the party, one in a prison without an area, a dimension door to or from an owner that is missing, one without an area, the opening of a lock without an owner, and a cast without an owner or a target use a null pointer, and a familiar for a door takes the door for a creature (`FXOpcodes.cpp:4002` to `4005`, `4036`, `4047`, `4064`, `4750`, `4773` to `4779`, `4807`, `5647` to `5649`, `6031`, `6044`, `Actor.cpp:5174`; read, not run) | nobody gets the thing, the familiar stays without an area, nobody moves, nothing opens and nobody casts, and the familiar of a door gives no hit points |
| D1069 | an unknown kind of a dimension door moves the target to the free place that is nearest to the corner of the area (`FXOpcodes.cpp:4029` to `4056`; seen in the run) | nobody moves |
| D1070 | RemoveProjectile looks only at the first projectile of the area (`FXOpcodes.cpp:7486`; seen in the run) | each one that fits is removed |
| D1145 | damage that is halved after a failed saving throw, and improved evasion, are also halved if the effect asks for no saving throw at all (`EffectQueue.cpp:1070` to `1077`; seen in the run) | only after a saving throw that was made and failed. With one, both still halve the same damage |
| D1146 | removing only the first spell does not stop at an effect without a source: the next spell ends too (`EffectQueue.cpp:1666`, `1681`; seen in the run) | such an effect is a spell of its own, and only it ends |
| D1147 | a sequencer of BG2 whose effect is resisted tells that the magic was resisted, but works (`EffectQueue.cpp:989`, `1109`; seen in the run) | it works without the text. The draws are the same |
| D1148 | an effect whose opcode has no name in `effects.ids` ends the program when it is resisted, saved against or stopped by an immunity, as the log prints the name (`EffectQueue.cpp:755`, `759`, `990`, `1067`; 990 seen in the run) | it is resisted like any other |
| D1149 | the effects of a thing on its wearer count twice from the moment he puts it on to his next refresh: `AddEffects` applies them, and `RefreshEffects` does it again without a reset (`Actor.cpp:2702` to `2718`; seen in the run) | they count once |
| D1150 | an effect that casts a spell when somebody has a thing (ApplyEffectItem) is still alive while it casts, so a spell that refreshes him makes it cast again without an end (`FXOpcodes.cpp:5469` to `5471`, `EffectQueue.cpp:1255`; read, not run) | it has ended before it casts |
| D1151 | a school above 26 shifts the bit of the kit by 32 or more, which is undefined and gives the bonus of another school (`Actor.cpp:617`, and in the saving throws of IWD2 `3378` and for the chance to learn a spell `6458`; read, not run) | such a school has no specialists |
| D1152 | a specialist learns the spells of his own school worse and all others better: the 15 is added to a roll that fails if it is too high (`Actor.cpp:6458` to `6467`; seen in the run) | his own school is 15 easier, all others are 15 harder. Committed vectors have the result of C++, and their tests undo it |
| D1153 | raising somebody by an effect without a caster and without an owner uses a null pointer (`FXOpcodes.cpp:944` to `948`; read, not run) | he is raised where he is |
| D1154 | in PST a permanent charm of a spell ends its own spell, which undoes the charm by applying it again, without an end (`FXOpcodes.cpp:1269` to `1276`, `EffectQueue.cpp:1424` to `1473`; read, not run) | a permanent one does not end its spell |
| D1155 | the change of the most hit points also works on somebody with hit points below 0, as the test has no sign (`FXOpcodes.cpp:1655`; seen in the run) | it does nothing, as with 0 |
| D1156 | thawing somebody with hit points below 0 leaves them below 0, as the test has no sign (`FXOpcodes.cpp:1518`; seen in the run) | he gets 1, as with 0 |
| D1157 | an effect that turns undead with a level of its own, but without an owner, ends the program (`FXOpcodes.cpp:3689`; read, not run) | it does nothing, as without a level |
| D1158 | a dispelling with a delay that takes a magic weapon works twice, as the end of the weapon refreshes its wearer while the effect is still live in the list (`FXOpcodes.cpp:2645` to `2683`, `Inventory.cpp:352`; seen in the run) | it works once. Committed vectors have the result of C++, and their test undoes it |
| D1159 | the color of a weapon's glow is packed in another order than the handler reads, so its red shows as green, its green as red and its blue not at all (`Item.cpp:238`, `FXOpcodes.cpp:1329`; seen in the run) | the color is that of the palette |
| D1160 | a magic weapon with effects on its wearer that is made after a delay refreshes him, where the same effect makes it again, until the stack is full (`FXOpcodes.cpp:3713` to `3738`, `Inventory.cpp:1360`; read, not run) | it is made once |
| D1161 | a removal after a delay, which is also the end of each magic weapon for a time, refreshes the wearer if it takes the weapon in use or a worn thing with effects, where the same effect takes more things of the same name (`FXOpcodes.cpp:3743`, `Inventory.cpp:344` to `352`; seen in the run) | it takes one thing. Committed vectors have the result of C++, and their test undoes it |
| D1162 | a word that stuns by another stat keeps the number of this stat as the kind of its stun: 1 is a stun that ends with the first wound, and 2 rolls its time again by the hit points (`FXOpcodes.cpp:6022`; seen in the run) | an ordinary stun, as the word of sleep does outside of the enhanced editions |
| D1163 | a button from 16 on turns off all buttons, as the stat is cut to 65535, and from 32 on the shift is undefined (`FXOpcodes.cpp:4683` to `4685`, `Actor.cpp:1504`; seen in the run up to 31) | such a button does nothing |
| D1164 | the stat of the immunities is cut to 255, so a protection that counts sets all plain bits and loses its own (`FXOpcodes.cpp:5853`, `5932`, `6355`, `6398`, `Actor.cpp:1504`; seen in the run) | no limit. The protections themselves work in both, as the queue looks for the effects |
| D1165 | a damage picture from the number 19 on is read behind its tables, which have 19 rows (`FXOpcodes.cpp:5245`, `Actor.cpp:2442`, `2448`; read, not run) | there is no picture |
| D1166 | the maze takes the number of its dice from `intmod.2da` for their sides, and the sides for the number (`FXOpcodes.cpp:6079`, `6080`; seen in the run) | the columns as their names say: 5d4 and not 4d5 |
| D1167 | a movement that falls below 0 shows the icon of haste, as the comparison has no sign (`FXOpcodes.cpp:4115` and `4123`; seen in the run) | no icon |
| D1168 | in the enhanced editions an overlay with a picture of its own stays on the person after its effect has ended, as the name of this picture is asked of the effect, which is already over (`Actor.cpp:1289` to `1322`, `9300`; seen in the run) | the picture goes |
| D1169 | a cure of a sanctuary that works at once takes its bit without the reaction, so the next refresh sees no change and the picture stays for good (`FXOpcodes.cpp:5114`, `Actor.cpp:2871`; seen in the run) | the picture goes with the cure, as in `CureSanctuary` (`Actor.cpp:10997`) |
| D1170 | a type of thing that was worn once counts as worn for good, as its bit is never cleared (`Inventory.cpp:184`, `251`; seen in the run) | it counts while a thing of this type is in use. Ammunition of IWD2 counts from its first use until it is taken off, also beside another weapon, as its mark stays |
| D1171 | a member who leaves the party by a petrification or a replacement after a delay, and loses a worn critical thing with it, is refreshed inside of the handler, and the effect works a second time: two creatures come, or the death is told twice (`FXOpcodes.cpp:4341`, `4984`, `Game.cpp:382`; read, not run) | once |
| D1077 | a concealment is masked with `0x64`, in its opcode and in the attack, so 20 percent give 4, and as a malus of the attacker it is cut to 255, which is none (`FXOpcodes.cpp:8081`, `Actor.cpp:7540`, `1504`; seen in the run) | the percentage itself, 0 to 100 in each half, without the limit of the stat |
| D1078 | a bonus to hit for good (0x116) is gone after one refresh, as it changes only the modified stat (`FXOpcodes.cpp:7583`; seen in the run) | it stays in the list |
| D1079 | an uncanny dodge never has its special bits, as the stat is cut to 255, and a new number would lose them too (`FXOpcodes.cpp:8103`, `8111`, `Actor.cpp:1504`; seen in the run) | no limit, and the bits stay when the number changes |
| D1080 | an uncanny dodge reads the value of the refresh before (`FXOpcodes.cpp:8102`; read, and hidden by D1079 in the run) | it starts from the value of this refresh |
| D1082 | the mark of a thing that may not be used is never taken back (`FXOpcodes.cpp:8197`; seen in the run) | it is written in each application |
| D1071 | the conditions 16 to 18 of a contingency (a death, a turning) never hold, as what they found is written over (`FXOpcodes.cpp:6662`; seen in the run) | they hold, with the same limit of half a second, whose marker a refusal does not take away |
| D1072 | "somebody within 4 or 10 feet" measures to the target of the spell and not to the nearest one (`FXOpcodes.cpp:6573`, `6578`; seen in the run) | to the nearest one |
| D1073 | the names of variables are cut after 9 bytes (`FXOpcodes.cpp:7320`, `7954`; seen in the run) | the whole name, up to 24 letters in three parts. As in C++ it ends behind the first part that has fewer than 8 letters |
| D1074 | the variable for an empty name is `RETURN_TO`, by the same cut (`FXOpcodes.cpp:7317`; seen in the run) | `RETURN_TO_LONELYWOOD` |
| D1075 | a shaking without an end compares its timing with a result of an effect, so its length is wrong and mostly nothing shakes (`FXOpcodes.cpp:7365`; seen in the run) | it lasts a round |
| D1076 | the end of a thing that lasts for days is a number of ticks, cut to 16 bits, where an hour is meant (`FXOpcodes.cpp:7156`, `Inventory.cpp:2229`; seen in the run) | the hour in which the effect ends. Without an end the thing stays |
| D1081 | a wish casts the row at which its search stops without a test, and can ask for the row -1 (`FXOpcodes.cpp:7994` to `8005`; seen in the run) | each row is asked once, from a random one down and then from the last one on. If none fits, nothing is cast |
| D1083 | monsters of a table without `smtables.2da` and without a name use a null pointer (`FXOpcodes.cpp:8445`; read, not run) | no monster comes |
| D1084 | a random enemy among no neighbours is read outside of a list (`Map.cpp:3480`; read, not run) | there is none |
| D1085 | in the second edition more skill makes tracking worse, as the comparison is the wrong way round (`Map.cpp:3398`; seen in the run) | 1d100 and the difficulty must not be more than the skill |
| D1086 | slow poison makes poison stronger: a wound and points per second hurt seven times as much for a longer time, and one point every n rounds becomes n points each round. In the enhanced editions the amount of a poison per round is lost (`FXOpcodes.cpp:8370` to `8391`; seen in the run) | less damage in the same time: all kinds that hurt by the frequency in the parameter 4 (each second, a percentage, points per second, one point every n rounds, per turn, every n seconds) come 8 times less often, and per round becomes per turn. The other two kinds do not hurt by it and stay (open point 122). A wound that has one point every n seconds gets 8 times as many seconds |
| D1087 | a thing for a familiar without a member 1 uses a null pointer (`FXOpcodes.cpp:7153`; read, not run) | nobody gets it |
| D1088 | giving back spells of all books finds none, as the mask leaves all books out (`Actor.cpp:9346`; seen in the run). So a short rest gives back nothing | all books count, wizard before priest. A short rest gives back spells of 10 levels for each hour, the lowest level first |
| D1089 | giving back spells asks for the highest level each time, so lower ones are never found (`Actor.cpp:9349`; seen in the run) | it goes down level by level |
| D1090 | in IWD2 the masks for wizard and priest leave only one book each, and the wrong one: wizard gives back the spells of a cleric, and priest those of a bard (`Actor.cpp:9339`, `9342`, `Spellbook.cpp:819`; seen in the run) | the books of all wizards, and those of all priests |
| D1091 | "the origin sees the enemy" asks whether the enemy sees the origin (`GSUtils.cpp:1973`, `2009`; seen in the run). So a trap is refused if only the enemy sees the thief | the sight of the origin counts. For a trap both must see each other |
| D1092 | a static charge hands its kind of saving throw on as the critical bonus of the damage, where it is lost (`FXOpcodes.cpp:8521`, `Actor.cpp:4337`; seen in the run) | it goes into the flags of the blow, so the bits that pass images and the difficulty by work |
| D1093 | a contingency or a fire shield whose spell refreshes its caster casts without end, as its marker comes after the cast (`FXOpcodes.cpp:6698` to `6710`; read, not run) | each spell of the effect itself once. The contingency ends before it casts, and any other effect holds its place in the list. What stands behind it in the list works twice in that refresh, as in C++ (open point 137) |
| D1094 | an image gets each effect of its master for the first time again: hit points are added twice, dice are rolled anew, delays count from a time and not from a length, and effects for the party reach it again (`Actor.cpp:2702`, `10760`; seen in the run). An image with a delay copies itself without end (`FXOpcodes.cpp:6840`; read, not run), and so does one by the inner effect of a delayed ApplyEffect, a curse or a repetition | the copy has the same effects with the same numbers and times, but none that makes images and none that is working while the copy is made. One image each time |
| D1172 | Sequencer:Activate ends the stored sequencer only after its casts, so a spell that refreshes the caster starts it again (`FXOpcodes.cpp:7213` to `7228`; read, not run) | both end before the casts |
| D1173 | the range of an answer to a hit is turned from feet into pixels twice, so it is never too far (`FXOpcodes.cpp:6686` to `6691`, `GSUtils.cpp:2058`, `Core.cpp:216`; seen in the run) | in feet |
| D1174 | conditions for low hit points compare without a sign, so hit points below 0 are never low (`FXOpcodes.cpp:6547` to `6555`, `6627`, `6631`; seen in the run) | they are |
| D1175 | DropWeapon that has waited works again inside of the refresh that it causes, so more than one weapon falls (`FXOpcodes.cpp:7284`; seen in the run). So do a curse, a repetition and a static charge whose inner effect refreshes the target, and a wish and a list whose spell does (`7441`, `7644`, `8488`, `7975`, `8282`; read, not run), and a trap whose spell refreshes the thief (`7070`; read, not run) | once |
| D1176 | a critical bonus that asks for a weapon, for somebody without the file of one, uses a null pointer (`FXOpcodes.cpp:7852`; read, not run). So does a cast on a condition without an owner (`6511`, `6648`, `6677`; read, not run), and so does raising the whole party without one (`7885`; read, not run), a wish of a table without rows (`7991`; read, not run) and a list for a place without an area (`8291`; read, not run), and so do a note, the removal of one and the removal of projectiles without an owner and a target (`7130`, `7141`, `7478`; read, not run) and a change of animations without an owner (`8579`; read, not run) | it does nothing, and the effect ends. The cast on a condition and the critical bonus stay (D1180). The members are raised where they are |
| D1177 | the malus of the blind in IWD2, 50 above the low byte, is cut to 255, so 99 percent of the blows against them miss and they have no malus (`FXOpcodes.cpp:3109`, `Actor.cpp:1504`; seen in the run) | half of their own blows miss, and nobody misses them for it. Committed vectors have the result of C++, and their tests undo it |
| D1178 | a swap of hit points compares them without a sign, so whoever is below 0 has more than anybody above (`FXOpcodes.cpp:8632` to `8634`; seen in the run) | with their sign |
| D1179 | a jump to an enemy without a living one asks for a random number from 1 to 0, as an empty list of targets is not null (`FXOpcodes.cpp:7540`, `Matching.cpp:251`, `RNG.h:55`; read, not run). With asserts the program ends | nothing happens, and nothing is drawn |
| D1180 | a bonus to critical hits for a kind of weapon ends for good as soon as its owner holds another weapon, or strikes with the other hand (`FXOpcodes.cpp:7853`; seen in the run) | it stays in the list and adds nothing while the weapon does not fit, and works again from the next refresh on when it does (open point 139) |
| D1190 | the loop over the areas passes over the one behind an area that has just gone, until the next tick (`Game.cpp:1641` to `1645`, `820`; seen in the run) | each area is looked at once in a tick |
| D1191 | the spawns for leaving an area come as soon as it is not the current one, and again after each 15 ticks as long as it stays (`Game.cpp:766`, `IniSpawn.cpp:538`; seen in the run) | they come once, when nobody keeps the area any more. If one of them keeps it, it goes later without more of them |
| D1192 | a familiar takes the place of the first member when an area goes, which ends the program without a party (`Game.cpp:796`; seen in the run) | without a party it stays where it is |
| D1193 | a saved game that cannot be read ends the program, after parts of the running game have gone (`Interface.cpp:2527` to `2641`; read, not run) | all its files are read and checked first. If one is damaged, the running game goes on. Of the areas only the one that the game enters, that of the first selected member, has to be good. For the others see D1195 |
| D1194 | a member or another one of a saved game whose creature is missing is a null pointer that joins the party, which ends C++ (`GAMImporter.cpp:459` to `485`, `177`, `195`; seen in the run). Inside of the file, a creature with a wrong signature is loaded all the same | he is left out, with a line in the log, also if the creature inside of the file is damaged. A creature whose place is outside of the file is a file that was cut, which is refused as a whole (D1193) |
| D1195 | the areas that were not visited since loading are read from the folder of the loaded game while it is played, so they are lost if the player deletes or replaces it (`SaveGameAREExtractor.cpp`; read, not run). One that cannot be unpacked is only found by its visit (`SAVImporter.cpp:46`), and is not in the next saved game as it was (`SaveGameAREExtractor.cpp:128`) | they are in memory. A changed area or store that cannot be read is an error with a line in the log, and never the file of the game in its place. An area that cannot be unpacked does not stop loading: it has a line in the log, its visit is the error, and it is saved again with its bytes unchanged |
| D1203 | a creature with a local variable beside an effect with the opcode 187 that waits and stores another one is saved with fewer effects in its header than it has, and nothing behind it in an area or a game can be read (`CREImporter.cpp:1919` to `1932`, `2560`, `2722`; seen in the run) | the header has the right number |
| D1204 | an exported character of BG1 or PST with a local variable, or with an effect of the opcode 187, has short effects and a size in its header that counts long ones. The variable is lost, and a strict reader refuses the file (`CREImporter.cpp:508`, `519`, `529`; seen in the run) | effects of version 2, as the same creature has in a saved game, and the right size |
| D1205 | in IWD2 the recovery of morale is cut to a byte before it is divided by 60, so 7 is saved as 2 (`CREImporter.cpp:2226`; seen in the run) | it is divided first. The tests give the saved creatures the number of C++ |
| D1206 | the traps of a loaded area are only saved after some updates, when they wait again, so an area that is saved before, or that is never the current one, loses them (`AREImporter.cpp:2436` to `2476`, `Map.cpp:851` to `884`; seen in the run) | they are saved |
| D1207 | somebody whom an area of IWD2 enables in spite of his difficulty is saved with his margin but without the flag, so he goes away when the saved area is loaded (`AREImporter.cpp:1136` to `1146`, `2226`; seen in the run) | the margin has no meaning any more and is saved as 0, and he stays |
| D1208 | the mode Heart of Fury of IWD2 is lost by saving: the header has 0 in its place, where the loader looks for 1 (`GAMImporter.cpp:139`, `656`, `816` to `820`; seen in the run) | 1 is written. The tests give the saved games the 0 of C++ |
| D1209 | a saved game with more places for the way back, or on the other plane, than its party has members plus one ends C++, as it gets no entry for them (`GAMImporter.cpp:292`, `301`, `Game.cpp:1142` to `1180`; seen in the run). It happens when members leave while the party is in the pocket plane | all places are loaded |
| D1210 | PST gets the variable `DICTIONARY_GITHZERAI_HJACKNIR` with a space in its name, and the loader keeps the space, so no script finds the variable again (`GAMImporter.cpp:213` to `219`, `751`; seen in the run) | the space is written and taken out again when the game is loaded |
| D1211 | a thing that was sold to a store of PST is saved with 56 bytes that were never set, so the file is another one each time (`Store.h:87`, `STOImporter.cpp:330`; seen in the run) | they are 0. The generator sets them too |
| D1212 | the real time of a saved game of PST is written but passed over when it is loaded, so it begins at 0 and a timer of a script that measures with it ends much too late, or never (`GAMImporter.cpp:119`, `833`, `Triggers.cpp:785` to `805`; seen in the run) | it is read back |
| D1213 | somebody who left the party in IWD2 is counted among the others of the saved game but not written, and all places behind him are too large, so C++ ends when it loads that file (`GAMImporter.cpp:613` to `618`, `1054`; seen in the run). He is not in the file of his area either, as `LeaveParty` keeps him in the game (`Game.cpp:368`, `Map.cpp:178`; seen in the run) | he is written behind the party like the others of all other games, where C++ has counted his place, and loading keeps him, without the upgrade of the Heart of Fury mode. The original IWD2 cannot read a file with others in it (the comment at `GAMImporter.cpp:1056`), but the file of C++ is broken in the same case |
| D1214 | somebody outside of the party who is selected when his area goes is taken off the list of the selected ones, but keeps his flag `Selected` (`Game.cpp:812`). So `SelectActor` takes him for selected and does nothing (`612`, and `606` if one other is selected), and a companion under the control of the player who comes back with the area cannot be added to the selected ones, until something deselects him. The saved game has 1 for him (`GAMImporter.cpp:858`; read, not run) | the flag goes too, so he can be selected, and the saved game has 0 |
