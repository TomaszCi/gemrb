## 1. E2E tests

- [x] 1.1 Generate the fixtures, coverage manifest and benchmark inputs
- [x] 1.2 Batch the C++ vector harness, build only blood_vectors once and confirm safe differences (T548) (compile retry and clean-build runtime modules documented in .e2e-first/ws-08-movies/e2e.md)
- [x] 1.3 Write one acceptance case per T530 through T547 and demonstrate failures due to missing behavior

## 2. Implementation

- [x] 2.1 Resource lookup, sequential BIKi and Interplay readers and frame parity (T530–T536)
- [x] 2.2 PCM and movie streams (T537–T539)
- [x] 2.3 Presentation, timing, controls and subtitle cues (T540–T543)
- [x] 2.4 Bounds, failure cleanup and guarded runs (T544–T545)
- [x] 2.5 Measure and meet both throughput targets (T546–T547)
- [x] 2.6 Document replacements and differences in blood/AGENTS.md and run the design checks

## 3. Review

- [x] 3.1 Resolve findings in at most two rounds, sharing one targeted C++ build per round
- [x] 3.2 Tests of review 1 (T549 to T551 and the changes of T537, T540, T542 and T545)
- [x] 3.3 Fixes of review 1
- [x] 3.4 Controller buttons of review 2: T542, then the fix

## 4. User verification

- [x] 4.1 User verification of the change, differences and benchmark results
