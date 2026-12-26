# blood-strings Specification

## Purpose

Defines the text helpers, fixed-size names and encodings that the ported GemRB code uses for game text.

## Requirements

### Requirement: R8 String helpers
The `gemrb.strings` package SHALL provide the search, trim, split, substring, case and range
helpers of `String.h` and `StringView.h` on UTF-8 text, with byte offsets as positions.

#### Scenario: T16 Ported string tests pass
- **GIVEN** the 21 tests of `Test_String.cpp` and the 3 tests of `Test_StringView.cpp`, ported under their GoogleTest names
- **WHEN** `blood test` runs
- **THEN** all 24 pass with the expected values of the C++ files, except `StringDeathTest.Substr`, which expects the failure of T17
- **AND** splitting `"   a, b, c  "` at `,` gives `["a", "b", "c"]`, and `",,"` gives three empty parts

#### Scenario: T17 Substring outside the text is refused
- **GIVEN** the text `"some string"` (11 bytes) and the text `"äb"` (3 bytes)
- **WHEN** a Blood test takes 20 bytes at offset 10 of the first, 0 bytes at offset 11 of the first, and 1 byte at offset 0 of the second
- **THEN** the first and third calls fail with an out-of-range error, and the second returns `""`

#### Scenario: T18 Positions are byte offsets
- **GIVEN** the text `"äbc"`
- **WHEN** a Blood test searches for the first of `"c"`, and converts the text to upper case
- **THEN** the position is 3, and the upper case text is `"ÄBC"`

### Requirement: R9 Fixed-size names
The package SHALL provide `ResRef` (8 bytes) and variable names (32 bytes) as copyable values
that ignore ASCII case in comparison and hash.

#### Scenario: T19 Ported fixed-size string tests pass
- **GIVEN** the 3 tests of `Test_CString.cpp`, ported under their GoogleTest names
- **WHEN** `blood test` runs
- **THEN** all 3 pass, and the first 4 bytes of `"spwi103"` give a `ResRef` of length 4 with the text `"spwi"`

#### Scenario: T20 Names ignore case
- **GIVEN** a `Map` with the key `ResRef "SPWI103"` and the value 7
- **WHEN** a Blood test looks up `"spwi103"` and `"spwi104"`
- **THEN** the first lookup gives 7 and the second gives `.None`
- **AND** the stored key still has the text `"SPWI103"`

#### Scenario: T21 Long names are cut
- **GIVEN** the texts `""`, `"spwi1034"`, `"spwi1034x"`, a text of 33 `a`, and `" my var "`
- **WHEN** a Blood test makes a `ResRef` of the first three and a variable name of the last two
- **THEN** the lengths are 0, 8, 8, 32 and 5, the third equals the second, and the last is `"myvar"`

### Requirement: R10 Text encodings
The package SHALL convert between UTF-8 text and the encodings that iconv knows, and MUST fail
with a distinct error for an unknown encoding and for text that cannot be converted.

#### Scenario: T22 Code pages of the games decode and encode
- **GIVEN** the pairs CP1250 `B3` "ł", CP1251 `C6` "Ж", CP1252 `80` "€", ISO-8859-1 `80` U+0080, GBK `C4 E3` "你", BIG5 `A7 41` "你", SJIS `82 A0` "あ", EUCKR `B0 A1` "가", UTF-8 `F0 9F 98 80` U+1F600
- **WHEN** a Blood test decodes the bytes and encodes the text
- **THEN** each decoded text and each encoded byte sequence is the other half of the pair

#### Scenario: T23 Conversion errors are reported
- **GIVEN** the bytes `81` in CP1252, `C4` in GBK and `C3` in UTF-8, and the text "ж"
- **WHEN** a Blood test decodes the bytes, encodes the text to ISO-8859-1, and decodes `61` from the encodings `"NOPE"` and `"GBK\0"`
- **THEN** the first four calls fail with the malformed-text error, the last two with the unknown-encoding error, and none returns text

#### Scenario: T24 Empty text converts to empty text
- **GIVEN** no bytes and the text `""`
- **WHEN** a Blood test decodes and encodes them with GBK
- **THEN** both results are empty and nothing fails

#### Scenario: T25 Conversions equal the C++ code except for D3
- **GIVEN** the vectors that the C++ code printed for every byte and byte pair of GBK, BIG5, SJIS and EUCKR and every byte of CP1250, CP1251, CP1252 and ISO-8859-1, converted without the wide flag
- **WHEN** a Blood test decodes the same bytes
- **THEN** every text is equal, and Blood fails exactly where C++ returned an empty string
- **AND** for the listed D3 rows, converted with the wide flag, C++ has the texts "", "你好" and "" for GBK `C4 E3`, `C4 E3 BA C3 61` and `61 C4 E3 BA C3`, and Blood gives "你", "你好a" and "a你好"

#### Scenario: T62 The last character is kept, unlike in C++ (D7)
- **GIVEN** the CP1255 byte `E0` and the CP1258 bytes `61 62 63 61`, and the texts "あ" and "ж"
- **WHEN** a Blood test decodes the bytes and encodes the texts to ISO-2022-JP
- **THEN** the results are "א", "abca", and the bytes `1B 24 42 24 22 1B 28 42` and `1B 24 42 27 58 1B 28 42`
- **AND** the C++ vectors record "" and "abc" for the first two

### Requirement: R11 Comparison that ignores case
The package SHALL compare UTF-8 texts by the lower case of each character. An ASCII character
MUST NOT equal a non-ASCII character.

#### Scenario: T26 Ported comparison tests pass
- **GIVEN** the 2 `Test_UTF8Comparison.cpp` tests (one per platform), ported as one test named `UTF8ComparisonTest.UTF8stricmpEquality`
- **WHEN** `blood test` runs
- **THEN** it passes with the C++ values, where a null pointer is `.None`: `.None` equals `.None` and not `"abc"`

#### Scenario: T27 Different letters differ, unlike in C++ (D1)
- **GIVEN** the pairs "ä"/"ö", "ж"/"ä", "你"/"好", "ä"/"Ä", "é"/"e", and "K" (U+212A)/"k"
- **WHEN** a Blood test compares them and reads the C++ results from the vectors
- **THEN** Blood gives false, false, false, true, false, false
- **AND** the C++ results of the first five are true, true, true, true, false
