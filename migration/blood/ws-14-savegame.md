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
