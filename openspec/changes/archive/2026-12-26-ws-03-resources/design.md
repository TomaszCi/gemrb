## Context

See `proposal.md` for the decisions and D18 to D25. `gemrb.streams` has the reader, the paths and the cache of
decompressed members (WS-02). `std.compress.deflate` has zlib.

## Code changes

- `blood/res/`, namespace `gemrb.res`, dependencies `gemrb.log`, `gemrb.streams` and `gemrb.strings`, `caps` for files:
  - `types.blood`: `ResType` and `Format`.
  - `bif.blood`: `Resource` and the BIF archives.
  - `key.blood`: the KEY file and the search for its archives.
  - `sav.blood`: reading and writing SAV archives.
  - `res.blood`: sources, the manager and the service.
- `blood/streams/cache.blood`: the parts that decompress and store become usable for the blocks of `BIFCV1.0`.
- `gemrb/tests/resources/archives/`: a small game with `chitin.key` and one archive of each form, and `make.py`, which wrote it.
- `blood/AGENTS.md`: D18 to D25 and the replacements of the plugin classes. `migration/blood/ws-03-resources.md`: the deviations.

- `blood/e2e/Vectors.cpp`: the files `resources.txt` and `known_differences_resources.txt`, made with the plugins of the
  engine that the program already starts. `blood/e2e/vectors_e2e.py` compares them.
- `gemrb/tests/resources/archives/blood.sav`: an archive written by Blood, which the C++ code unpacks.

No file of the C++ engine changes.

## Interface

The tests use these names. All are in `gemrb.res`.

| Blood | C++ |
|---|---|
| `ResType` with `code() -> u32` and `format(biography_res: bool = false) -> Format` | `SClass_ID`, `TypeExt` |
| `Format { extension: str, key_type: u16 }` | `ResourceDesc` |
| `Resource`, linear; `Resource.open(path, name)`, `name() -> str`, `reader()`, `Resource.close(move r)` | `DataStream*` |
| `Key.open(path, archive_dirs: [str], cache_dir) -> Key`, `has`, `get`, `merge(dir)`, `count()` | `KEYImporter` |
| `open_member(path, cache_dir, locator: u32, key_type: u16) -> Option<Resource>` | `BIFImporter` |
| `Source.directory(path)`, `Source.cached(path)`, `Source.key(move key)`, `Source.null()` | the plugins of these names |
| `Manager.new()`, `add(description, move source)`, `replace(description, move source) -> bool`, `merge(description, dir)` | `AddSource`, `AddPathToSource` |
| `Manager.has(name, format)`, `has_any(name, formats)` | `Exists` |
| `Manager.find(name, format) -> Option<Resource>` | `GetResourceStream` |
| `Manager.find_map(name, formats, preferred, decode) -> Option<T>` | `GetResource`, `GetResourceHolder` |
| `service Resources` with `has` and `find`; `layer Live(manager)` | `gamedata` |
| `unpack(mut reader, cache_dir) -> Vec<Area>`, `Area { name, position }` | `DecompressSaveGame` |
| `SaveArchive.new()`, `add(name, bytes)`, `add_compressed(bytes)`, `into_vec` | `CreateArchive`, `AddToSaveGame`, `AddToSaveGameCompressed` |

`Source.directory` and `Source.cached` fail if there is no such directory. Failures of archives are `BadArchive`
or `std.sys.IoError`. The lookups never fail: like C++ they log the error and go on with the next source.

## Decisions

- An archive is mapped and searched for each lookup, without copying its tables. C++ also opens it each time.
- `archive_dirs` replaces the paths of the game, its data directory and the CDs, in this order.
- `silent` stays a parameter of the lookups, because callers probe for optional files.

## Risks

- Decompression has no size limit, as in C++. An archive made for it can fill the memory. Accepted, because the files are the user's own game.
- Real commercial archives are not on this machine. The C++ code reads the same fixtures, which confirms their format.
- If Blood cannot return a linear value from a service or keep a closure as planned, the names stay and the change is reported.

## How to run

The Blood checks, which take about 25 seconds:

```sh
blood/check.sh
```

The vectors, which compile one file and do not build the engine again:

```sh
cmake --build build/blood-check/cpp --target blood_vectors
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
```

The C++ tests, once, on the build that is made once:

```sh
xvfb-run -a ctest --test-dir build/blood-check/cpp --output-on-failure -j4
```
