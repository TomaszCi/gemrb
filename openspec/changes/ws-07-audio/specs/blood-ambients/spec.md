## ADDED Requirements

### Requirement: R113 Schedule of ambients
Ambients SHALL start the sounds that C++ starts, at the same times, for the same clock and random numbers.

#### Scenario: T328 Schedule equals C++
- **GIVEN** the vectors of random ambients: 0 to 4 sounds, with and without interval, variances, `random`, `main` and `looping`, with a schedule by hours, and 200 steps with clocks that advance by the returned delay or less, a listener that moves, and sources that finish after the length of their sound
- **WHEN** a Blood test does the same steps with a generator of the same seed and a backend that records its calls
- **THEN** the returned delays, the sounds, their configurations and pitches, and the stops are equal

#### Scenario: T329 Switching ambients
- **GIVEN** three ambients that play
- **WHEN** a Blood test deactivates one by its name, activates it again, deactivates all, removes one and changes the volume
- **THEN** the sounds stop and start again as in C++, `is_active` gives the state by name, the others continue without a pause, and the new volume counts once (D112)

#### Scenario: T330 Unusual ambients
- **GIVEN** ambients whose first sound is missing, whose sound has no samples, with an interval variance of 100000 ms, and with a pitch variance of 300
- **WHEN** a Blood test does 200 steps
- **THEN** each delay is above 0, the other sounds are tried, the intervals use the whole range, and no pitch is below 1 (D110, D113, D114)

### Requirement: R114 Test vectors of audio
The committed vectors SHALL come from the C++ code.

#### Scenario: T331 Vectors and differences are current
- **GIVEN** a build of `blood_vectors` without `USE_BLOOD`
- **WHEN** `vectors_e2e.py` runs
- **THEN** the files `audio.txt` and `known_differences_audio.txt` equal the committed ones, and the second one shows D100 to D103 and D110 to D114
