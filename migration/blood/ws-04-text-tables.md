# WS-04 Text tables

**Depends on:** WS-03 · **Unblocks:** 06, 11

## Scope

| Source | Lines |
|---|---|
| plugins `2DAImporter`, `IDSImporter`, `INIImporter`, `TLKImporter` | ~1.5k |
| `TableMgr.h`, `SymbolMgr.h`, `DataFileMgr.h`, `StringMgr.h` | interfaces |
| `GameData.*` table caching part, `IniSpawn.*` (data part), `DisplayMessage.*` (strref lookup) | ~2k |
| `gemrb/unhardcoded/*` loading | data |

## Design notes

- Tables are immutable after load: `gemrb.formats.Tables` keeps them, keyed by
  `ResRef`, and returns views (`get_view`), never clones. The rules that
  `GameData` reads from tables are its methods.
- TLK: token substitution (`<CHARNAME>`, ...) needs game state. The parser is
  here, and WS-11 implements the service `Tokens` for the values.
- Custom strings (`TlkOverride.cpp`) are kept in memory. WS-14 reads and writes the
  TOH and TOT files.
- `SpawnFile` has the names of variables. WS-11 looks up their values and spawns.
- The C++ engine does not call this code, also not with `USE_BLOOD`.

## Tests

`Test_2DAImporter` (12), `Test_IDSImporter` (8), `Test_INIImporter` (9).
Add: TLK read from `demo/dialog.tlk` and `tests/minimal/dialog.tlk`; load every
`.2da` under `gemrb/unhardcoded/` without error (all games). Vectors from the C++
code for the files, random files, strings, rules, messages and spawn files.

## Split

One person per format; the cache and the rules last.
