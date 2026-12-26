# blood-streams Specification

## Purpose

Defines how ported GemRB code reads game data from memory and files, including encrypted data, lines and slices, and how it writes it.

## Requirements

### Requirement: R22 Reading game data
The `gemrb.streams` package SHALL read numbers, points, sizes, regions, names and lines from bytes and
from files, with the results of `DataStream`. A read MUST be complete or fail without moving the position.

#### Scenario: T70 Ported stream tests pass
- **GIVEN** the 11 tests of `Test_DataStream.cpp`, ported under their GoogleTest names, each reading test run on a mapped file and on the bytes of the same file
- **WHEN** `blood test` runs
- **THEN** all pass with the expected values of the C++ file, and the written bytes equal `write_check_le.bin`

#### Scenario: T71 Reads at the end
- **GIVEN** the 3 bytes `01 02 03` and an empty file
- **WHEN** a Blood test reads a `u16`, then a `u16`, then a `u8`, then no bytes, and reads a `u8` from the empty file
- **THEN** the results are `0201`, a failure with the position still 2, `03`, no bytes, and a failure
- **AND** sizes and regions that are cut off fail and leave the position unchanged

#### Scenario: T72 Seeking
- **GIVEN** a reader of 6 bytes
- **WHEN** a Blood test seeks to 6, seeks to 7, skips -2, skips -5, and skips the largest and the smallest `i64`
- **THEN** seeking to 6 leaves nothing remaining, skipping -2 gives position 4, and all others fail and leave the position unchanged (D15)
- **AND** skipping back exactly to the start succeeds

#### Scenario: T73 Signed and big-endian numbers
- **GIVEN** the bytes `FF FE 80 00 00 01`
- **WHEN** a Blood test reads them as `i8`, `i16`, and from the start as `u16` and `u32` with big-endian set
- **THEN** the results are -1, -32514, `FFFE` and `80000001`
- **AND** a slice of a big-endian reader is little-endian, as in C++

#### Scenario: T74 Lines
- **GIVEN** the bytes `ab CR`, `CR LF x`, `a TAB b LF`, `abcdef` with a limit of 3, and no bytes
- **WHEN** a Blood test reads all lines of each, and only the first of the limited one
- **THEN** the lines are `ab` and then the end (D11); an empty line and `x`; `a b`; `ab` with position 2; and the end at once

#### Scenario: T75 Names
- **GIVEN** the 8 byte fields `AR0100 00 00`, `AB 00 CDEFG`, `abc` with 5 spaces, 8 spaces, and one with the byte `E4`
- **WHEN** a Blood test reads each as a name of 8 bytes
- **THEN** the results are `AR0100`, `AB`, `abc`, an empty name, and the bytes unchanged, and the position advances by 8 each time

### Requirement: R23 Encrypted data
The reader SHALL detect encrypted files by the first bytes `FF FF`, and decrypt them on every way of access.

#### Scenario: T76 Encrypted access
- **GIVEN** the fixture `file_encrypted.bin`, which holds the bytes 0 to 63
- **WHEN** a Blood test checks the encryption twice, seeks to 10 and reads a byte, copies the reader and reads on in both, returns to the start, and reads a slice of 4 bytes at 20
- **THEN** both checks are true with the size 64, the bytes are 10, 11 and 11, the start is 0, and the slice is 20, 21, 22, 23 (D12, D13)
- **AND** a check of files with 0, 1 and 2 bytes `FF` gives false, false and true with the size 0
- **AND** `file_encrypted.bin` as a slice at offset 5 of an unencrypted archive is detected as encrypted and reads 0 to 63, and slices of slices of encrypted data read the same bytes as their parent

### Requirement: R24 Slices
A slice SHALL cover a range of its parent, with its own position, and MUST NOT give access outside of it.

#### Scenario: T77 Slice bounds
- **GIVEN** a reader of 6 bytes at position 1
- **WHEN** a Blood test takes slices of 3 bytes at 2, of 0 bytes at 6, of 5 bytes at 4, of the largest `u64` at 1, and a slice of 2 bytes at 1 of the first slice
- **THEN** the first has size 3 and refuses to read or seek past it, the second is empty, the third and fourth are refused (D16), the last holds the parent's bytes 3 and 4, and the parent stays at position 1

#### Scenario: T78 Mapped and copied files are equal
- **GIVEN** random files of 0 to 40000 bytes, half of them starting with `FF FF`, and a random sequence of seeks, reads, lines and slices
- **WHEN** a property test runs the sequence on the mapped file and on the bytes read with `std.sys.Fs`
- **THEN** all results, failures and positions are equal

#### Scenario: T79 Streams equal the C++ code
- **GIVEN** the vectors `streams.txt`, which C++ made from random bytes with lines of all line ends, random line limits, and decryption at random positions
- **WHEN** a Blood test makes the same inputs
- **THEN** all lines, positions and decrypted bytes are equal
- **AND** the rows of `known_differences_streams.txt` hold the C++ values of D9 to D13 and D15, which differ from those of Blood
