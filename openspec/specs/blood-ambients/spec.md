# blood-ambients Specification

## Purpose

Schedule area sounds according to time, listener position and occlusion, and verify audio behavior against the C++ engine.

## Requirements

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

#### Scenario: T333 Ambients in a task
- **GIVEN** `run_ambients` in a task, with a layer of sounds that owns its data, a backend that records its calls, and an ambient without pauses whose sound has 100 ms
- **WHEN** a Blood test lets it run for a few sounds, switches the ambient off and on, and cancels the task
- **THEN** the sound is played again and again, switching works while the task runs, and the task ends within 5 s; and with a test clock, a step while the sound still plays asks to be called again within 50 ms, with the same next sound (D117)

### Requirement: R115 Occlusion of ambients
Ambients with a position SHALL be muffled while their origin is outside of the view or not visible, as in C++.

#### Scenario: T332 Occlusion of ambients
- **GIVEN** a backend that records its calls, and ambients that play: a visible one, one in the view but not visible, one outside of the view, and a main ambient
- **WHEN** a Blood test updates the occlusion, moves the view, and deactivates an ambient
- **THEN** only the visible one is not occluded, the change is applied, and neither the main ambient nor one without a sound is updated

### Requirement: R114 Test vectors of audio
The committed vectors SHALL come from the C++ code.

#### Scenario: T331 Vectors and differences are current
- **GIVEN** a build of `blood_vectors` without `USE_BLOOD`
- **WHEN** `vectors_e2e.py` runs
- **THEN** the files `audio.txt` and `known_differences_audio.txt` equal the committed ones, and the second one shows D100 to D103 and D110 to D114 (D111 on the null device of OpenAL)
