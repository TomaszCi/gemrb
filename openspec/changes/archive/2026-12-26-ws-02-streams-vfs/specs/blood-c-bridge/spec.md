## ADDED Requirements

### Requirement: R29 The engine uses the ported streams and paths
With `USE_BLOOD=ON`, the C++ engine SHALL decrypt streams, clean up paths and resolve the case of
paths in Blood. Without `USE_BLOOD` it MUST use the C++ code.

#### Scenario: T92 The C interface of streams and paths
- **GIVEN** a build with `USE_BLOOD=ON` and `USE_TESTS=ON`
- **WHEN** `Test_blood_bridge` decrypts the 64 encrypted bytes of `file_encrypted.bin` at position 0, and its bytes 10 to 19 at position 10, cleans up `a//b/` with a buffer of 5 bytes and of 1 byte, and resolves the case of a path with the byte `E4`
- **THEN** the bytes are 0 to 63 and 10 to 19, the paths give `a/b` with length 3 and -3, the last call gives -2, and `blood_last_trap_code()` is 0 after each call

#### Scenario: T94 C++ functions use Blood
- **GIVEN** the same build, and a directory with `Dir/Ö.txt`, `Dir/ẞ.txt` and `Dir/` with a file whose name is not UTF-8
- **WHEN** C++ calls `FixPath` for `a//b//c/`, and `ResolveCase` for `dir/ö.TXT`, `dir/ä.txt`, `dir/ß.txt`, the exact name that is not UTF-8, and `FixPath` for that name with a doubled separator
- **THEN** the results are `a/b/c`, `Dir/Ö.txt`, `Dir/ä.txt`, `Dir/ẞ.txt`, the unchanged name, and the name with one separator, each below that directory
- **AND** `ResolveCase` for `dir/ö.TXT` with a zero byte at its end, as `KEYImporter` passes the names of BIF files, gives a path to `Dir/Ö.txt` as seen by C functions

#### Scenario: T95 The engine runs with Blood paths
- **GIVEN** the builds with and without `USE_BLOOD=ON`
- **WHEN** `blood/check.sh full` runs
- **THEN** the C++ tests, among them `Test_DataStream.cpp` and `Test_VFS.cpp`, pass in both, the demo replays give identical traces, and `gemrb_core` without `USE_BLOOD` contains no `gemrb_blood_` symbol

#### Scenario: T93 Vectors of streams come from the C++ code
- **GIVEN** a build without `USE_BLOOD`
- **WHEN** `python3 blood/e2e/vectors_e2e.py` runs its program `blood_vectors`
- **THEN** `streams.txt` and `known_differences_streams.txt` are identical to the committed files
