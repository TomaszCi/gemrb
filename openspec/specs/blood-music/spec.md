# blood-music Specification

## Purpose

Read MUS playlists and stream their pieces in order, preserving transitions, pauses and changes of sample format.

## Requirements

### Requirement: R110 Playlists
MUS files SHALL be read as C++ reads them.

#### Scenario: T322 Playlists equal C++
- **GIVEN** the vectors of the MUS files in `demo/music` and of fixtures with loops, tags, `end`, `SPC` entries, tabs, CRLF and blanks at the end of the name
- **WHEN** a Blood test reads the same files
- **THEN** the name, and the file, loop, tag and end of each entry are equal

#### Scenario: T323 Damaged playlists
- **GIVEN** MUS files that are empty, have the count -1, 0, 1000 and `x`, names of 40 bytes, bytes that are not UTF-8, and text behind the count
- **WHEN** a Blood test reads them
- **THEN** the list has at most the entries of the file, names are cut to 9 bytes, the digits at the start of the count are used, and nothing traps (D108)

### Requirement: R111 Order of the music
The music SHALL play the pieces of a list in the order of C++, and change lists as C++ does.

#### Scenario: T324 Order equals C++
- **GIVEN** the vectors of the playlists of T322: 20 steps of each, with a soft end, a hard end, and a soft and a hard change to another list at steps 0, 1 and 5
- **WHEN** a Blood test does the same steps
- **THEN** the paths of the pieces, and whether music plays, are equal at each step, with the folders `mx9000` and `mx0000` and `SPC` as in C++

### Requirement: R112 Streaming
Music SHALL be decoded while it plays, without gaps between pieces.

#### Scenario: T325 Pieces without a gap
- **GIVEN** a list with two pieces of different rates, of 1 s each, and a stream that records what it is fed
- **WHEN** a Blood test calls `step` until the second piece has ended
- **THEN** 8 buffers of 125 ms are fed first, then one for each that was played, and all samples of both pieces are fed in order, with their formats

#### Scenario: T326 Pause, volume and missing pieces
- **GIVEN** music that plays
- **WHEN** a Blood test pauses, resumes, changes the volume, stops, and plays a list whose piece is missing
- **THEN** nothing is fed during the pause, the volume reaches the stream with the next step, and the stop and the missing piece silence the stream, so that nothing of the old piece is heard after them

#### Scenario: T327 Music in a task
- **GIVEN** `run` in a task on a loopback device, with a list of `demo/`
- **WHEN** a Blood test starts the music, asks `is_playing`, changes the list and cancels the task
- **THEN** the samples are heard, the answers are right, and the task ends within 1 s

#### Scenario: T334 Pieces of different rates on a device
- **GIVEN** a list with pieces of 11025 Hz and 22050 Hz, each with its own tone, on a loopback device
- **WHEN** a Blood test renders the music while it calls `step`
- **THEN** both pieces are heard with their whole length, in order (D116)
