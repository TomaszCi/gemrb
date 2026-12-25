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

- Tables are immutable after load: store in a `GameData` cache keyed by
  `ResRef`, return views (`get_view`), never clones.
- TLK: token substitution (`<CHARNAME>`, ...) needs game state; keep the parser
  here and the substitution hook as a service implemented in WS-11.

## Tests

`Test_2DAImporter` (12), `Test_IDSImporter` (8), `Test_INIImporter` (9).
Add: TLK read from `demo/dialog.tlk` and `tests/minimal/dialog.tlk`; load every
`.2da` under `gemrb/unhardcoded/` without error (all games).

## Split

One person per format; GameData cache last.
