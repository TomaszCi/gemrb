# blood-random Specification

## Purpose

Defines the random numbers and hashes that must be equal to those of the C++ engine, so that traces can be compared.

## Requirements

### Requirement: R12 Random numbers equal to C++
The `gemrb.rng` package SHALL give, for the same seed and the same calls, the same numbers as
`RNG.h` built with libstdc++.

#### Scenario: T28 Three seeds match the C++ sequence
- **GIVEN** the vectors that the C++ code printed for the seeds 0, 42 and 20260317, with 1000 draws each of: raw 64 bit, 1 to 6, -10 to 10, the full `i32` range, 0 to 2^40, the full `u64` range, and a chance of 0.5 and 0.05
- **WHEN** a Blood test makes the same draws in the same order
- **THEN** all numbers are equal
- **AND** the first raw draw is 2947667278772165694 for seed 0, 13930160852258120406 for seed 42 and 465433229141865154 for seed 20260317, and draw 10000 of seed 5489 is 9981545732273789042

#### Scenario: T29 Special ranges
- **GIVEN** a generator with seed 42
- **WHEN** a Blood test draws from 3 to 3, then from 0 to -5, then from 5 to 1
- **THEN** the first draw returns 3 without using a number, the second returns the negated draw from 0 to 5 of an equal generator, and the third fails with an invalid-range error without using a number

#### Scenario: T30 Certain and impossible chances
- **GIVEN** a generator with seed 42
- **WHEN** a Blood test draws 1000 times with chance 0 and 1000 times with chance 1
- **THEN** the first 1000 results are false, the others are true, and 2000 numbers were used

### Requirement: R13 Murmur hash equal to C++
The `gemrb.hash` package SHALL compute the 32 bit Murmur3 hash of `MurmurHash.h`.

#### Scenario: T31 Ported hash test passes
- **GIVEN** the test of `Test_MurmurHash.cpp`, ported as `MurmurHashTest.Feed`
- **WHEN** `blood test` runs
- **THEN** the hash is 0 without input, 0x721C5DC3 after 0x34333231, and 0x91B313CE after 0x38373635
