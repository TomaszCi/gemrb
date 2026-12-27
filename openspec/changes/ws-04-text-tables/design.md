## Context

See `proposal.md` for the decisions and D26 to D39. `gemrb.streams.Reader` reads lines and encrypted data (WS-02), `gemrb.strings` has
`split`, the names and the encodings (WS-01), and `gemrb.res.Resources` gives the files (WS-03).

## Code changes

- `blood/formats/`, capabilities `.Env` and `.Fs` because `gemrb.res` has them, namespace `gemrb.formats`, dependencies `gemrb.geom`, `gemrb.ie`, `gemrb.log`, `gemrb.res`, `gemrb.streams` and `gemrb.strings` (with `allow_ffi`):
  - `numbers.blood`: the numbers of `strtol`, `strtoul`, `atoi` and `atof` as the tables use them, private to the package.
  - `table.blood`, `symbols.blood`, `ini.blood`: the three text formats.
  - `tlk.blood`: the TLK file. `custom_strings.blood`: the TOH and TOT files. `text.blood`: `Strings`, tags and the service `Tokens`.
  - `tables.blood`: the cache and the loaders. `rules.blood`: the rules of `GameData`. `messages.blood`: `Messages`.
  - `spawn.blood`: `SpawnFile`.
- `blood/e2e/Vectors.cpp`: the files `tables.txt` and `known_differences_tables.txt`. Rules keep static state in C++, so each game runs in its own
  child process. `blood/e2e/vectors_e2e.py` compares all files already.
- `gemrb/tests/resources/tables/`: tables that are in no game directory, and a spawn file.
- `blood/AGENTS.md`: D26 to D39 and the replacements. `migration/blood/ws-04-text-tables.md`: the deviations.

No file of the C++ engine changes.

## Interface

The tests use these names. All are in `gemrb.formats`. Positions are `u64`, and a missing one is `.None` instead of -1.

| Blood | C++ |
|---|---|
| `Table.parse(mut reader, name) -> Table` needs `std.Log` | `p2DAImporter::Open` |
| `row_count()`, `column_count()`, `field_count(row)` | `GetRowCount`, `GetColNamesCount`, `GetColumnCount` |
| `field(row, column)`, `field_named(row, column)`, `default_field()`, `row_name(i)`, `column_name(i)` `-> view str` | `QueryField`, `QueryDefault`, `GetRowName`, `GetColumnName` |
| `row_index(name)`, `column_index(name) -> Option<u64>` | `GetRowIndex`, `GetColumnIndex` |
| `int(row, column) -> i32`, `uint(..) -> u32`, `int_named`, `uint_named` | `QueryFieldSigned<int>`, `QueryFieldUnsigned<ieDword>`, `QueryFieldAsStrRef` |
| `find_text(column, value, start)`, `find_int(column, value: i64, start) -> Option<u64>` | `FindTableValue` |
| `Symbols.parse(mut reader)`, `len()`, `value(text) -> Option<i32>`, `text(value) -> view str`, `text_at(i)`, `value_at(i)`, `find_prefix(text)`, `find_value(value) -> Option<u64>`, `highest() -> Option<i32>`, `add(text, value)` | `IDSImporter` |
| `Ini.parse(mut reader, name)` needs `std.Log`, `sections() -> [Section]`, `section(name) -> Option<view Section>`, `text(section, key) -> Option<view str>`, `int(section, key, default)`, `float(..) -> f32`, `bool(..)` | `INIImporter` |
| `Section.name()`, `len()`, `keys() -> [CaselessKey]`, `text(key)`, `int(key, default)`, `float`, `bool` | `KeyValueGroup` |
| `Tlk.parse(move bytes) -> Tlk` fails `BadTlk`, `language() -> u16`, `count() -> u32`, `entry(strref: u32) -> Option<Entry>`, `Entry { kind: u16, sound: ResRef, text: [u8] }` | `TLKImporter::Open` and its seeks |
| `CustomStrings.new()`, `CustomStrings.parse(toh, tot)` needs `std.Log` fails `BadTlk`, `get(strref) -> Option<Vec<u8>>`, `update(strref, bytes) -> u32`, `next_strref() -> u32`, `toh()`, `tot() -> [u8]` | `CTlkOverride` |
| `Strings.new(move tlk, encoding)`, `custom: Option<CustomStrings>`, `line(strref, options) -> Line`, `update(strref, text) -> Option<u32>` | `TLKImporter` |
| `Line { text: str, sound: ResRef, plays: bool }`, `LineOptions { resolve_tags, allow_zero, show_strref: bool = false }` | `StringBlock`, `STRING_FLAGS` |
| `service Tokens { fn resolve(name: str) -> Option<str> }`, `resolve_tags(text) -> str` | `BuiltinToken`, `ExternalToken`, the token dictionary, `ResolveTags` |
| `Tables.new()`, `load(name, silent = false) -> Option<view Table>` | `GameData::LoadTable` |
| `load_symbols(name, silent = false) -> Option<Symbols>`, `load_ini(name, silent = false) -> Option<Ini>` | `LoadSymbol`, `GetIniFile` |
| `Messages.new(table)`, `strref(index, specific: Option<u32>) -> Option<u32>` | `DisplayMessage::GetStringReference` |
| `SpawnFile.parse(ini, area, detail_level)`, `SpawnFile.empty(area)` | the constructor of `IniSpawn` |

Rules, as methods of `Tables` (`needs { std.Log, gemrb.res.Resources }`):

| Blood | C++ |
|---|---|
| `item_sound(item_type, animation: str, column) -> Option<ResRef>`, `swing_count(item_type) -> i32` | `GetItemSound`, `GetSwingCount` |
| `racial_thac0_bonus(proficiency, race)`, `has_infravision(race) -> bool`, `spell_ability_die(class, which)` | of the same name |
| `trap_save_bonus(level, class, rules_3ed)`, `trap_limit(row: Option<str>)`, `summoning_limit(sex)` | `GetTrapSaveBonus`, `GetTrapLimit` with the name of the kit or class, `GetSummoningLimit` |
| `colors() -> Colors`, `Colors.get(name) -> u32`, `Colors.set(name, color)` | `PreloadColors`, `GetColor`, `ModifyColor`; the key is case-sensitive, and the value is the number of the table |
| `weapon_style_apr_bonus(row, column)`, `weapon_style_bonus(style: WeaponStyle, stars, bonus: StyleBonus)`, `weapon_special_bonus(bonus_type, stars)` | `GetWeaponStyleAPRBonus`, `GetWeaponStyleBonus`, `GetWSpecialBonus` |
| `res_refs(name) -> Option<Vec<ResRef>>` | `ReadResRefTable` |
| `spell_protections(symbols) -> Vec<SpellProtection>`, `item_uses(symbols) -> Vec<ItemUse>`, `translate_stat(symbols, name) -> u32` | `ReadSpellProtTable`, `GetItemUse`, `TranslateStat`; the caller keeps the result |
| `reputation_mod(reputation, column)`, `area_alias(name) -> Option<u32>`, `special_spell(name) -> i32`, `special_spells() -> Vec<SpecialSpell>`, `surge_spell(index) -> Option<SurgeSpell>` | of similar names |
| `fist(class, level, ee_effects) -> ResRef`, `monk_bonus(bonus_type, level, class_name, kit_name)` | `GetFist`, `GetMonkBonus` |
| `bonus_spells(ability, highest_ability, rules_3ed) -> Vec<i32>`, `item_animation(name) -> u8` | `GetBonusSpells`, `GetItemAnimation` |
| `misc_rule(name)`, `vb_data(name)`, `difficulty_mod(modifier, difficulty)`, `xp_bonus(bonus_type, level)` | of similar names; without their table the first two are 0, where C++ stops |

`SpawnFile` has the fields `nameless_area`, `nameless_point`, `nameless_state`, `party_area`, `party_point`, `nameless_vars`, `locals`, `enter`, `exit`
and `events`. An entry (`SpawnEntry`) has `name`, `interval` and `critters`. Without `enter` or `exit` the entry
has an empty name and the interval 0. `nameless_vars` and `locals` hold `VariableValue { name: str, value: u32 }`. A `Critter` has the fields of `CritterEntry` in snake case, and in place of
values that C++ looks up in the running game the names of the variables: a `Variable { context, name }` for `spec_var`, `point_select_var`, `spawn_point_global`,
`spawn_facing_global`, `save_selected_point` and `save_selected_facing`, where the context has at most 6 characters. Both are `str`, because
`VarName` drops white space. A missing variable has an empty name. The two `spawn_*_global` are read only if `spawn_mode` is `e`. `points` holds `SpawnPoint { point: gemrb.geom.Point, orientation: Option<i32> }`,
where a malformed one is 0.0 and -1 is no orientation. `facing` is `Orientation2`, `spec_var_operator` a constant of `gemrb.ie.DiffMode`, and `spawn_mode` the character or 0.

More types of the tests:

- `WeaponStyle { None, TwoHanded, SingleWeapon, SwordAndShield, TwoWeapons }` and `StyleBonus { DamageRight, DamageLeft, THAC0Left, THAC0Right, ACBase, ACMissile, Speed, CriticalRoll }`, as in C++.
- `SpellProtection { stat: u16, value: u32, relation: i32 }`, `ItemUse { table: ResRef, stat, mcol, vcol, which: u32 }`,
  `SpecialSpell { name: ResRef, flags, amount, bonus_limit: i32 }`, `SurgeSpell { spell: ResRef, message: u32 }`.
- `reputation_mod` takes the reputation as the game stores it, ten times the shown one. `colors` gives `0xFF0000FF` for a missing name.
- `load_symbols`, `load_ini` and `translate_stat` are functions of the package. `Messages.new` borrows the table.
- `parse` of `Table`, `Symbols` and `Ini` does the check for encrypted data itself, for the first two.
- `Strings.line` does not fail: text that is malformed in its encoding is empty, as in C++.
- `Strings.update` gives `.None` and changes nothing if the game has no custom strings, or if its encoding does not have the characters of the text.
  It needs only `Iconv`, so the caller logs this.
- A layer of `Tokens` gets the name of a tag without spaces and with at most 32 characters.

If the implementation shows that Blood cannot express a signature as written, the smallest change is made and reported.

## Risks

- Views into `Tables` end with the next `load`, because loading changes the map. Rules that need two tables copy what they need from the first.
- Real games have tables that are not in the repository. The random files cover the grammar, and WS-11 compares traces.
- Rules with `static` variables give other results in C++ after another game was loaded in the same process. The vectors use one process per game.

## How to run

The Blood tests of the package, and the vectors, which compile one file:

```sh
blood test gemrb.formats --guard
cmake --build build/blood-check/cpp --target blood_vectors
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
```

At the end once, `blood/check.sh` and the C++ tests:

```sh
xvfb-run -a ctest --test-dir build/blood-check/cpp --output-on-failure -j4
```
