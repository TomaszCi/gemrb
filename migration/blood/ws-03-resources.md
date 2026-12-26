# WS-03 Resources, archives and the plugin registry

**Depends on:** WS-02 · **Unblocks:** 04, 05, then everything that loads data

## Scope

| Source | Lines |
|---|---|
| `ResourceManager.*`, `ResourceDesc.*`, `Resource.h`, `ResourceSource.h`, `ArchiveImporter.h`, `IndexedArchive.h` | ~0.6k |
| `PluginMgr.*`, `PluginLoader.*`, `Plugin.h`, `Factory*`, `ImporterPlugin.h`, `plugindef.h`, `SClassID.h` | ~0.6k |
| plugins `KEYImporter`, `BIFImporter`, `DirectoryImporter`, `NullSource`, `SAVImporter`, `ZLibManager`, `Compressor.h` | ~1.1k |

## Design notes

- Replace dynamic plugin loading with static Blood packages. The one service is
  `Resources` (lookup by name and `Format`), which the engine root provides from
  a `Manager`. The sources are values, because the search path is only known at
  run time. BIF, SAV and zlib are functions, as each has one implementation.
- The C++ engine does not call this code, also not with `USE_BLOOD`: its archive
  classes own streams and plugins, and a bridge for them would be thrown away.
- `SClass_ID` → `enum ResType` with the IE numeric codes (keep the numbers, they
  are on disk in KEY files).
- Search order (override → saves → cache → BIFs) stays identical; make it data
  (a `Vec` of sources), tested.
- zlib → `std.compress` deflate.

## Tests

New (none exist), with vectors from the C++ code: read `tests/minimal/chitin.key`, list entries; read `demo/`
resources through each source; SAV pack → unpack round trip; search order test
with an override shadowing a BIF entry.

## Split

03a KEY/BIF/Directory sources · 03b SAV + compression · 03c the `Resources`
service and `ResourceManager` (coordinate with every importer WS).
