# blood-collections Specification

## Purpose

Defines the path finder queue and the caches that the ported engine code shares.

## Requirements

### Requirement: R16 Path finder queue
The `gemrb.collections` package SHALL provide the queue of `BucketPriorityQueue.h`, which
returns the cheapest entry, holds each cell once, and returns equally cheap entries in the
same order as C++.

#### Scenario: T40 Ported queue tests pass
- **GIVEN** the 8 tests of `Test_BucketPriorityQueue.cpp`, ported under their GoogleTest names
- **WHEN** `blood test` runs
- **THEN** all 8 pass, and pushing the cells 1, 2, 3 at 5000, 6000, 7000 and then 3 at 100 and 1 at 4999 returns 3, 1, 2

#### Scenario: T41 Equal costs come out in the C++ order
- **GIVEN** the cells 0 to 9 pushed in order at cost 100, and the C++ vectors for 20000 mixed calls with many equal costs
- **WHEN** a Blood test makes the same calls
- **THEN** the ten cells come out as 8, 9, 4, 7, 6, 5, 0, 3, 2, 1, and the mixed calls give the C++ order

#### Scenario: T65 A lower cost within a bucket counts
- **GIVEN** cell 1 pushed at cost 63 and cell 2 at cost 50, and then cell 1 at cost 0
- **WHEN** a Blood test takes both cells
- **THEN** it gets 1 and then 2
- **AND** the calls of T41 include many cost changes within a bucket that change the order

#### Scenario: T42 Invalid use of the queue
- **GIVEN** a queue for 4 cells
- **WHEN** a Blood test takes from the empty queue, and pushes cell 4
- **THEN** the first call gives `.None`, the second fails with an unknown-cell error, and the queue stays empty

### Requirement: R17 Caches
The package SHALL provide the least-recently-used cache, the reference-counting cache and the
history buffer of `LRUCache.h`, `Cache.h` and `CircularBuffer.h`.

#### Scenario: T43 The least recently used entry is evicted
- **GIVEN** a cache of size 2 whose entries may all be evicted, with "a" added before "b"
- **WHEN** a Blood test touches "a" and adds "c"
- **THEN** "a" and "c" are present, "b" is not, and touching "x" gives false

#### Scenario: T44 Touching the only entry keeps the size limit, unlike in C++ (D4)
- **GIVEN** a cache of size 1 with "a", and a cache of size 2 with "a", each touched once
- **WHEN** a Blood test adds "b", "c" and "d" to the first, and "b" and "c" to the second
- **THEN** the first holds only "d", and the second holds "b" and "c"
- **AND** the C++ vectors record 4 entries for the first, and "a" and "c" for the second

#### Scenario: T45 Entries in use are not evicted
- **GIVEN** a cache of size 2 with "a", which is in use, and then "b", which is not
- **WHEN** a Blood test adds "c"
- **THEN** "a" and "c" are present and "b" is not

#### Scenario: T46 Reference counts
- **GIVEN** an empty reference-counting cache
- **WHEN** a Blood test adds "a", gets it once, and releases it with removal three times
- **THEN** the releases give 1, 0 and `.None`, and "a" is gone after the second

#### Scenario: T47 History buffer
- **GIVEN** a history buffer of size 3 for unique entries
- **WHEN** a Blood test appends "a", "b", "c", "a", "d"
- **THEN** the entries from the newest are "d", "a", "c", and entry 3 is `.None`
