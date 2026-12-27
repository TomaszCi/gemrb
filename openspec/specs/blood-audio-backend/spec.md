# blood-audio-backend Specification

## Purpose

Provide device and silent playback for effects and speech, with volume controls, spatial audio, area reverb and sample buffering.

## Requirements

### Requirement: R105 Volumes and presets
The settings SHALL give the playback configuration that C++ gives for each preset, channel and volume.

#### Scenario: T308 Presets equal C++
- **GIVEN** the vectors of all presets for all channels, with three sets of volumes, points, gains, ranges, 16 orientations, two screen sizes, and with and without environmental audio
- **WHEN** a Blood test asks for the same configurations
- **THEN** all fields are equal, the direction to 5 decimals

#### Scenario: T309 Channels by name
- **GIVEN** `sndchann.2da` of the shared tables
- **WHEN** a Blood test loads it, and sets a channel to -5, to 200, and one that does not exist
- **THEN** the volumes are those of the table, 0 and 100, and the unknown one changes nothing

### Requirement: R106 Reverb of areas
The reverb of an area SHALL come from `reverbs.2da` and `reverb.2da`, with the type of the area as fallback.

#### Scenario: T310 Reverb equals C++
- **GIVEN** the vectors of the rows 0 to 20 and 255 of `reverb.2da` with the area types outdoor, city, forest, dungeon and none, and of areas in and not in `reverbs.2da`
- **WHEN** a Blood test asks for the same ones
- **THEN** all parameters, and whether the reverb is off, are equal

### Requirement: R107 Device
The layer `AudioBackend.OpenAl` SHALL play sounds, streams and reverb on an OpenAL device.

#### Scenario: T311 Volume and position
- **GIVEN** the layer on a loopback device with 22050 Hz and stereo
- **WHEN** a Blood test plays a tone with a volume of 100, 50 and 0, and a positional one left of, right of, and behind the mute distance of the listener
- **THEN** the rendered level is proportional to the volume, 0 is silent, the side of the sound is louder, and the one that is too far away is silent

#### Scenario: T312 Life of a source
- **GIVEN** the layer on a loopback device
- **WHEN** a Blood test plays a sound of 100 ms, plays a second one on the same source after it, loops one, stops the loop, changes the pitch to 200, and frees the source while it plays
- **THEN** it has finished after its length, only the second sound is heard (D111), the loop plays until it is stopped, the pitch halves the length, and a sound that is freed is silent

#### Scenario: T313 Positional stereo
- **GIVEN** a stereo sound with silence on its right channel
- **WHEN** a Blood test plays it positional, and not positional
- **THEN** positional, it is heard from the position of the source; otherwise, the right side is silent

#### Scenario: T314 Streams
- **GIVEN** a stream on a loopback device
- **WHEN** a Blood test feeds 8 buffers of 125 ms, renders them, pauses in between, feeds during the pause, resumes, and stops
- **THEN** the rendered samples are those that were fed, in order, the pause is silent (D109), and `has_processed` is true when a buffer was played

#### Scenario: T315 Occlusion and reverb
- **GIVEN** the layer on a loopback device with EFX
- **WHEN** a Blood test occludes a source with a high tone, and plays a click with `efx` and the reverb of a cave, of none, and without `efx`
- **THEN** the occluded tone has a lower level, and only the first click has an echo

#### Scenario: T316 No device
- **GIVEN** a name of a device that does not exist
- **WHEN** a Blood test starts the layer
- **THEN** it fails with `NoDevice`, and the caller can use `Null`

#### Scenario: T317 Null
- **GIVEN** the layer `AudioBackend.Null`
- **WHEN** a Blood test makes all calls of the service
- **THEN** each source has finished, and each stream takes all data, as in C++

### Requirement: R108 Playing effects and speech
Effects and speech SHALL be played by name, with a cache of 40 sounds.

#### Scenario: T318 Effects
- **GIVEN** a backend that records its calls, and sounds in `Resources`
- **WHEN** a Blood test plays a sound twice, a stereo sound positional and not positional, an empty name, a missing one, a default sound by its number, one number too high, and 45 different sounds
- **THEN** the second time does not load it, the stereo sound is split only for the positional use (D115), invalid ones give nothing, the length is that of the sound, sources that have finished are freed, and the cache keeps at most 40 buffers, without those in use

#### Scenario: T319 Speech
- **GIVEN** a backend that records its calls
- **WHEN** a Blood test speaks a line, a second one with and one without interruption, and stops
- **THEN** all use one source, only the interruption stops the first line, and a missing line gives the length 0

#### Scenario: T335 Speech of both kinds
- **GIVEN** a loopback device and a stereo line with sound only on its right channel
- **WHEN** a Blood test speaks it not positional, then positional, then not positional again
- **THEN** it is heard each time (D115)

#### Scenario: T320 Occlusion
- **GIVEN** three positional sounds: visible, in the view but not visible, and outside of the view, and one of another area
- **WHEN** a Blood test updates the occlusion, moves the view, and lets a sound finish
- **THEN** only the visible one is not occluded, the change is applied, and the finished one is no longer updated

### Requirement: R109 Ring buffer
The ring buffer SHALL behave as `RingBuffer` in C++.

#### Scenario: T321 Ported tests
- **GIVEN** the 4 GoogleTests `RingBufferTest`
- **WHEN** `blood test` runs their ports under the same names
- **THEN** all pass
