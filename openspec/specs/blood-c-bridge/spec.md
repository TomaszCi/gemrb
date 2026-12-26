# blood-c-bridge Specification

## Purpose

Defines how the C++ engine links and calls code written in Blood while the migration is in progress.

## Requirements

### Requirement: R2 C ABI bridge
With `USE_BLOOD=ON`, the build SHALL generate `gemrb_blood.h` and a static library
from `gemrb.cabi`, and link the library into `gemrb_core`.

#### Scenario: T3 C++ calls an exported Blood function
- **GIVEN** a build with `USE_BLOOD=ON` and `USE_TESTS=ON`
- **WHEN** a C++ program linked only to `gemrb_core` includes `gemrb_blood.h` and calls `gemrb_blood_abi_version()`
- **THEN** the call returns 1 and `blood_last_trap_code()` returns 0

#### Scenario: T4 Existing tests pass with the bridge
- **GIVEN** a build with `USE_BLOOD=ON` and `USE_TESTS=ON`
- **WHEN** `xvfb-run ctest` runs
- **THEN** all tests pass

### Requirement: R3 Bridge is off by default
With `USE_BLOOD` not set, the build MUST NOT run or need the Blood toolchain.

#### Scenario: T5 Default build is unchanged
- **GIVEN** a build with `USE_TESTS=ON` and no other option
- **WHEN** `xvfb-run ctest` runs
- **THEN** the same 7 tests as before the change run and pass, and `gemrb_core` contains no `gemrb_blood_` or trace symbol

### Requirement: R20 The engine uses the ported foundations
With `USE_BLOOD=ON`, the C++ engine SHALL take random numbers, Murmur hashes and text conversions
from Blood, with the results of the C++ code except for D3. Without `USE_BLOOD` it MUST use
the C++ code.

#### Scenario: T54 The demo plays the same with Blood
- **GIVEN** two builds with `GEMRB_TRACE=ON`, one with and one without `USE_BLOOD=ON`, and the input files with the seeds 7 and 8 and clicks on the ground
- **WHEN** `python3 blood/e2e/bridge_e2e.py` replays each input in both engines under `xvfb-run`
- **THEN** all runs exit with 0, the traces hold random draws, and for each input the traces of both engines are identical byte for byte
- **AND** the traces of the two seeds differ

#### Scenario: T66 Bridged random numbers equal libstdc++
- **GIVEN** `Test_blood_bridge` with a Blood generator and a `std::mt19937_64` of the same seed
- **WHEN** both make 1000 draws each of 1 to 6, of a range above 32 bits, and of the chances 0.5 and 0.05
- **THEN** all results are equal

#### Scenario: T55 The C interface converts text
- **GIVEN** a build with `USE_BLOOD=ON` and `USE_TESTS=ON`
- **WHEN** `Test_blood_bridge` converts through `gemrb_blood.h` the GBK bytes `C4 E3 61`, the GBK byte `C4`, the byte `61` from the encoding `NOPE`, no bytes, and `C4 E3 61` into a buffer of 1 unit
- **THEN** the results are 2 units `4F60 0061`, malformed text (-2), unknown encoding (-1), 0 units, and buffer too small (-3), and `blood_last_trap_code()` is 0 after each call

#### Scenario: T56 Wide text is complete in a Blood build (D3)
- **GIVEN** the demo game loaded in `Test_blood_bridge`, with the talk table encoding GBK marked as wide
- **WHEN** the C++ function `StringFromTLK` converts `C4 E3`, `C4 E3 BA C3 61` and `61 C4 E3 BA C3`
- **THEN** the results are the units `4F60`, `4F60 597D 0061` and `0061 4F60 597D`
- **AND** the vectors of the build without `USE_BLOOD` record "", `4F60 597D` and ""

#### Scenario: T68 Text in an encoding with shift sequences fits
- **GIVEN** a build with `USE_BLOOD=ON`
- **WHEN** the C++ function that converts text to an encoding converts "ああ" and "Aあ" to ISO-2022-JP
- **THEN** the results are the 10 bytes `1B 24 42 24 22 24 22 1B 28 42` and the 9 bytes `41 1B 24 42 24 22 1B 28 42`, and no error is logged

#### Scenario: T69 Decoded text may be longer than its bytes
- **GIVEN** a build with `USE_BLOOD=ON` and a TSCII byte that `iconv` decodes to 4 UTF-16 units
- **WHEN** the C++ function that decodes text converts this byte
- **THEN** the result is the 4 units that `iconv` gives, and no error is logged

#### Scenario: T57 Conversion errors stay empty strings in C++
- **GIVEN** the same test and a log writer that records messages
- **WHEN** C++ converts the GBK byte `C4`, the byte `61` from the encoding `NOPE`, "ж" to ISO-8859-1, and the lone surrogate `D800` to UTF-8
- **THEN** each result is an empty string, as in a build without `USE_BLOOD`, and each call logs one message of the level `ERROR` and the owner `String` that names the encoding

#### Scenario: T58 The C++ tests pass in both builds
- **GIVEN** a build with `USE_BLOOD=ON` and a build without, both with `USE_TESTS=ON`
- **WHEN** `xvfb-run -a ctest` runs in both
- **THEN** all tests pass in both, and the build without `USE_BLOOD` and `GEMRB_TRACE` runs the same 7 tests as before and `gemrb_core` contains no `gemrb_blood_` symbol

#### Scenario: T59 Vectors come from the C++ code
- **GIVEN** a build without `USE_BLOOD`
- **WHEN** its program `blood_vectors` runs and the output is compared with `gemrb/tests/resources/foundations/`
- **THEN** all files are identical, and the program refuses to build with `USE_BLOOD=ON`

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
