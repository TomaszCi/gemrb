# WS-04 text tables of the Blood migration

## Why

Nearly all rules of the games are in text tables (2DA, IDS, INI), and all their text is in `dialog.tlk`. The game formats (WS-06)
and the world model (WS-11) need to read them in Blood, with the results of the C++ code.

## What Changes

- Fill `gemrb.formats`: `Table` (2DA), `Symbols` (IDS), `Ini`, `Tlk` and `CustomStrings` (the TOH and TOT files of a saved game).
- `Strings`: text by its number, with the encoding of the game and with tags such as `<CHARNAME>`. The values of the
  tags come from the service `Tokens`, which WS-11 implements.
- `Tables`: each 2DA file is parsed once and lent as a view. The rules that `GameData` reads from tables are its methods.
- `Messages`: the numbers of the engine's own messages, from `strings.2da`.
- `SpawnFile`: the spawn INI files of an area, as data.
- Test vectors of this code, printed by C++, for the tables of all games and for random input.
- Document the known differences D26 to D41 and the replacements of the C++ classes in `blood/AGENTS.md`.

## Known differences from C++

Blood has the correct behaviour. The C++ code keeps the defect. All were found by reading the C++ code. The vectors confirm by a run
those that have a defined result. D41 has no row, because it depends on the C library of the machine.
The wrapped positions of D28 and the large numbers of D38 have none either: they were found in review, by reading and with a small C++ program.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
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

## Out of scope

- Any change of the C++ engine, and exports for it (decision below).
- The values of tags (`BuiltinToken`, `tokentxt.2da`), and playing the sound of a string (WS-11, WS-07).
- The choice between `dialog.tlk` and `dialogf.tlk`, and the options that apply to all strings (WS-16).
- Spawning: conditions, random choices and variables of the game (WS-11). Showing messages (WS-10, WS-16).
- Items, spells, effects, stores, palettes and animations in `GameData` (WS-05, WS-06, WS-11), and `Explore` (WS-11).
- Writing the TOH and TOT files into a saved game (WS-14). `CustomStrings` gives their bytes.

## Decisions

The user asked to accept the requirements without a question and to take the recommended option in doubt, with at most 3 rounds of review.
So these are planner defaults. The first four follow the answers of the user for WS-03.

- **Bridge:** none. Tables would be copied through the C ABI for each lookup, and the shims thrown away in phase B.
- **C++ build:** one, without `USE_BLOOD`, in `build/blood-check/cpp`. All C++ additions go into `blood/e2e/Vectors.cpp`, are written
  together, and are compiled as one file. The C++ tests run once.
- **C++ defects:** fixed only in Blood.
- **A/B tests:** vectors, as in WS-01 to WS-03.
- **Package:** all of it in `gemrb.formats`, which WS-00 made for WS-04 and WS-06.
- **Rules in `GameData`:** ported, because they are the part that caches tables. Values of an actor are parameters, for example the class.
- **Second caches of `GameData`:** not ported, where a lookup in the parsed table is enough.
- **Custom strings:** kept in memory instead of in two open files. The files are only read again when a game is loaded.
- **Oddities:** reproduced if they are not in the table above. This includes: `THAC0_RIGHT` is used for the left hand and `THAC0_LEFT`
  for the right one; `%d` in a text becomes `{}`; in tags, only the first 32 characters count; custom strings are cut to 65535 bytes.
- **Text that the encoding does not have (D40):** the old text stays and the caller learns it from `.None`. Nothing is logged.
- **Binary numbers (D41):** always 0, so that a table means the same on each machine. No table in the repository has one.
- **Ability rows outside the range:** `bonus_spells` logs a warning for each, once when the table is read, as C++ does.
- **Order of keys in an INI section:** the order of the file. C++ has no defined order.
