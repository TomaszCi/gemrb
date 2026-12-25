# WS-03 Resources, archives and the plugin registry

**Depends on:** WS-02 · **Unblocks:** 04, 05, then everything that loads data

## Scope

| Source | Lines |
|---|---|
| `ResourceManager.*`, `ResourceDesc.*`, `Resource.h`, `ResourceSource.h`, `ArchiveImporter.h`, `IndexedArchive.h` | ~0.6k |
| `PluginMgr.*`, `PluginLoader.*`, `Plugin.h`, `Factory*`, `ImporterPlugin.h`, `plugindef.h`, `SClassID.h` | ~0.6k |
| plugins `KEYImporter`, `BIFImporter`, `DirectoryImporter`, `NullSource`, `SAVImporter`, `ZLibManager`, `Compressor.h` | ~1.1k |

## Design notes

- Replace dynamic plugin loading with static Blood packages. Define services:
  `ResourceSource` (lookup by `ResRef` + `ResType`), `Archive`, `Compressor`.
  Each former plugin is a `layer`. The engine root wires them in one `provide`.
- `SClass_ID` → `enum ResType` with the IE numeric codes (keep the numbers, they
  are on disk in KEY files).
- Search order (override → saves → cache → BIFs) stays identical; make it data
  (`Vec<SourceEntry>`), tested.
- zlib → `std.compress` deflate.

## Tests

New (none exist): read `tests/minimal/chitin.key`, list entries; read `demo/`
resources through each source; SAV pack → unpack round trip; search order test
with an override shadowing a BIF entry.

## Split

03a KEY/BIF/Directory sources · 03b SAV + compression · 03c service registry
and `ResourceManager` (coordinate with every importer WS).
