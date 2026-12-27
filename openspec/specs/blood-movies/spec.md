# blood-movies Specification

## Purpose

Decode the BIK and Interplay MVE movies of the games as C++ does, and play them with sound, subtitle cues and controls to skip.

## Requirements

### Requirement: R220 Movie resources
`gemrb.movie` SHALL select BIKi or Interplay MVE by content and return the movie dimensions and timing.

#### Scenario: T530 Both players under one extension
- **GIVEN** a WS-05 directory with a 32×32 BIKi and a 32×16 Interplay file named with .mve
- **WHEN** a Blood test opens each by mixed-case resource name and again from its bytes
- **THEN** each pair yields identical frames, the respective sizes and periods of 1/30 second and 40000 microseconds

#### Scenario: T531 Missing and unsupported
- **GIVEN** a missing name, MOV, WBM, BIKf and a BIKi with two tracks
- **WHEN** the caller requests playback
- **THEN** the missing name gives Missing and the other byte inputs give Unsupported, without presentation or sound

### Requirement: R221 Bink pictures
The reader SHALL reconstruct all three visible BIKi planes in presentation order.

#### Scenario: T532 Bundles and predicted pictures
- **GIVEN** four-frame stereo BIKi clips covering key flags, Huffman trees, fill, raw, pattern, runs, scaled blocks, skip, motion, residue, intra and inter DC and AC coefficients
- **WHEN** a Blood test reads each to completion twice from fresh opens
- **THEN** the Y, U and V hashes for frames 1 through 4 match T548 in both passes and further reads return End

#### Scenario: T550 Bink variety
- **GIVEN** seeded BIKi clips that use merged and explicit Huffman trees, repeats and run lengths, DC delta groups, all patterns and scaled block types, several quantizers, random coefficients and refined residue, and a 44×36 clip
- **WHEN** read to End
- **THEN** every plane hash matches T548, and the 44×36 planes equal the visible part of the same stream at 48×40

#### Scenario: T551 First picture without a predecessor
- **GIVEN** a BIKi clip whose first picture skips one block and moves another
- **WHEN** read to End
- **THEN** both blocks have luma 16 and chroma 128 and all four pictures are returned (D818)

#### Scenario: T533 No soundtrack
- **GIVEN** the same pictures without track descriptors or audio lengths
- **WHEN** played to completion
- **THEN** all four picture hashes equal the tracked version, with no stream created (D810)

### Requirement: R222 Interplay pictures
The reader SHALL reconstruct indexed and RGB555 frames from chunks, including changes to the palette and both reference buffers.

#### Scenario: T534 Indexed frames
- **GIVEN** four displays with a partial palette update, a reused code map, a delta swap and a bounded unknown segment
- **WHEN** read to End
- **THEN** the four index and displayed palette color hashes match T548, including the changed color of an unchanged index

#### Scenario: T535 Block codes and end of stream
- **GIVEN** four-frame clips at each depth collectively exercising codes 0 through 5 and 7 through 15 at each depth, including split motion data in RGB555
- **WHEN** read past the last display
- **THEN** each visible frame hash equals T548 and exactly four pictures precede stable End (D816)

#### Scenario: T549 Interplay variety
- **GIVEN** seeded clips at both depths with motion that wraps past the left and right edges and every variant of codes 7 to 10, a clip without sound whose second chunk shows a picture, and a clip without an end marker
- **WHEN** each is played
- **THEN** the frame hashes match T548, the clip without sound gives all its pictures including the first one and creates no stream (D819), and the clip without an end marker gives Completed

#### Scenario: T536 PST override
- **GIVEN** `gemrb/override/pst/cannon.mve`
- **WHEN** playback is attempted
- **THEN** it terminates with no picture, no samples and no live stream

### Requirement: R223 Movie sound
Playback SHALL send interleaved signed 16-bit samples at the source rate and channel count through `AudioBackend` with `Settings.for_movie`.

#### Scenario: T537 Bink transforms
- **GIVEN** stereo DCT and RDFT clips with successive nonzero overlapping blocks and a mono DCT clip with zero coefficients
- **WHEN** played with movie volume 37
- **THEN** stereo counts, rates and ordering equal T548 and every sample differs by at most 1, mono yields the declared number of zeros on one channel (D811), and the stream uses volume 37
- **AND** clips at 22050 and 44100 Hz with random spectral coefficients in every band differ from T548 by at most 1 per sample
- **AND** a packet that states more bytes than its whole blocks hold, or has spare bytes behind them, gives the samples of its whole blocks as in T548

#### Scenario: T538 Interplay sound
- **GIVEN** default and unselected masks, unsigned 8-bit bytes 0, 128, 255, signed stereo PCM, silence and compressed mono and stereo predictors reaching both limits
- **WHEN** played
- **THEN** only default-mask samples arrive, the three bytes give −32768, 0, 32512, silence gives zeros (D814), and signed and decompressed PCM hashes, rates and channel counts equal T548

#### Scenario: T539 Audio unavailable
- **GIVEN** a backend refusing creation or rejecting the second feed
- **WHEN** a four-picture movie plays on time
- **THEN** all four displays complete, no feed follows failure and each created stream is stopped and freed exactly once

### Requirement: R224 Playback and controls
Blocking playback SHALL present centered opaque pictures through `Host` and respond to events while waiting.

#### Scenario: T540 Pixels and borders
- **GIVEN** a 32×16 picture on a 40×24 surface and again on a 24×8 surface
- **WHEN** the host receives each picture
- **THEN** the first has four black pixels of border on each side and the second crops four on each side, without scaling
- **AND** indexed 63 red gives (252,0,0), RGB555 0x03e0 gives (0,255,0), neutral chroma at luma 16 and 235 gives black and white, all with alpha 255
- **AND** a BIKi picture with different colored chroma samples side by side gives the limited-range BT.601 colors of the nearest sample

#### Scenario: T541 On time and late
- **GIVEN** a four-frame 25 fps movie with one audio packet per picture and a controlled monotonic clock
- **WHEN** played normally and again with the clock jumping from 0 to 85000 microseconds after the first presentation
- **THEN** presentation times are 0, 40000, 80000, 120000 normally and 0, 85000, 120000 for pictures 1, 3, 4 on the late run, with identical PCM and completion at 160000 in both (D817)

#### Scenario: T542 Skip and quit
- **GIVEN** playback with sound and a host delivering Escape, another non-s key, a mouse press, any controller button except Guide, Start and the right stick, a touch with one finger or Quit separately during the first wait
- **WHEN** the player polls
- **THEN** it returns Skipped for each press and Quit for Quit before picture 2, stops and frees the stream once and can play again from picture 1
- **AND** key up, release, motion, text and the controller buttons Guide, Start and right stick alone allow completion

#### Scenario: T543 Subtitle transitions
- **GIVEN** enabled cues at pictures 2 and 4 for references 10 and 20 with color (1,2,3)
- **WHEN** played normally and with s pressed before pictures 3 and 4
- **THEN** the overlay receives absent, 10, 10, 20 normally and absent, 10, absent, 20 with toggles, using the supplied color (D815)
- **AND** s without cues never skips or supplies text

### Requirement: R225 Invalid movies
The player SHALL reject malformed input without a trap, hang, partial frame or leaked stream.

#### Scenario: T544 Invalid setup
- **GIVEN** truncated recognized headers, zero dimensions, zero Bink rate or denominator, 1000001 frames, decreasing or out-of-file offsets, oversized buffers and overflowing timer products
- **WHEN** opened under the guarded runner
- **THEN** each returns Malformed before playback without allocating the claimed oversized storage

#### Scenario: T545 Broken packets
- **GIVEN** a valid first display followed independently by a short bundle, impossible motion, an audio packet that is larger than its frame or ends inside a block, short segment, invalid palette range, missing map, opcode 6 or truncated compressed samples
- **WHEN** played
- **THEN** playback returns Malformed with only the first picture, no samples from the broken packet and all streams released (D812, D813)

### Requirement: R226 Throughput
Each codec SHALL sustain at least 30 decoded and converted pictures per second at 640×480 in `blood-dev-box`.

#### Scenario: T546 Bink throughput
- **GIVEN** the 60-picture BIKi benchmark with audio
- **WHEN** measured by `blood bench` without pacing
- **THEN** median time per complete sequence is at most 2 seconds and all 60 pictures and expected samples are consumed

#### Scenario: T547 Interplay throughput
- **GIVEN** the 60-picture RGB555 benchmark with audio
- **WHEN** measured by `blood bench` without pacing
- **THEN** median time per complete sequence is at most 2 seconds and all 60 pictures and expected samples are consumed

### Requirement: R227 Reference vectors
The checked-in movie vectors SHALL reproduce the outputs of the unchanged C++ decoders on shared safe fixtures.

#### Scenario: T548 Fresh vectors
- **GIVEN** the generated clips and a C++ build without USE_BLOOD
- **WHEN** `vectors_e2e.py` runs `blood_vectors` twice in separate runs
- **THEN** both runs match the committed files byte for byte, including ordered native hashes and PCM, with every defined exception recorded separately and no change to unrelated vectors
