# blood-sound-formats Specification

## Purpose

Load game sounds by resource name, decode ACM, WAVC, WAV and Ogg Vorbis, and split stereo samples for positional playback.

## Requirements

### Requirement: R100 Reading ACM
The `gemrb.audio` package SHALL decode ACM files and WAVC files to the samples that C++ gives.

#### Scenario: T300 ACM equals C++
- **GIVEN** the vectors of fixtures, plain and WAVC, mono and stereo, with 0 to 10 levels, that use every filling method
- **WHEN** a Blood test decodes the same files in one read, and in reads of 1, 7 and 4096 samples
- **THEN** the channels, the rate, the length in ms, the number of samples and their hash are equal, and plain ACM is always stereo

#### Scenario: T301 Damaged ACM
- **GIVEN** a small ACM and a small WAVC fixture
- **WHEN** a Blood test cuts them at every length, changes each byte, sets the rows to 0, uses codes outside of the tables, and claims 4294967295 samples
- **THEN** a file without a complete header, without rows or above the limit is refused with `BadSound`; the others give at most the samples they claim and end with their data; nothing traps (D106, D107)

### Requirement: R101 Reading WAV
WAV files with 8 or 16 bits of PCM SHALL be read as samples of 16 bits.

#### Scenario: T302 WAV equals C++
- **GIVEN** the vectors of fixtures with 8 and 16 bits, mono and stereo, with a `fact` chunk, a longer `fmt ` chunk and a chunk behind the samples
- **WHEN** a Blood test reads the same files
- **THEN** the channels, the rate, the length in ms and the samples are equal

#### Scenario: T303 Refused and cut off WAV
- **GIVEN** WAV files with ADPCM, 24 bits, 0 and 3 channels, a missing `data` chunk, and one that is cut at every length
- **WHEN** a Blood test reads them
- **THEN** those that are cut inside of the samples give the samples that are there, all others are refused with `BadSound` (D104, D105)

### Requirement: R102 Reading Ogg Vorbis
Ogg Vorbis files SHALL give the samples of libvorbisfile, to the end of the file.

#### Scenario: T304 Ogg equals C++
- **GIVEN** the vectors of all Ogg files in `demo/` and of a stereo fixture
- **WHEN** a Blood test decodes the same files in one read, and in reads of 1000 samples
- **THEN** the channels, the rate, the length in ms and the samples are equal; of the stereo file, C++ has the first half (D100)

#### Scenario: T336 Files that claim too much
- **GIVEN** an ACM of 18 bytes with 15 levels and 4095 rows, WAV files with rates of 8 and 4294967295 Hz, and an Ogg file whose pages claim 20 samples but hold more
- **WHEN** a Blood test opens and reads them
- **THEN** the ACM and the WAV files are refused with `BadSound` at once, and the Ogg file gives 20 samples (D107)

#### Scenario: T305 Damaged Ogg
- **GIVEN** a file of `demo/`
- **WHEN** a Blood test cuts it at 64 lengths and damages one page in its middle
- **THEN** a file without its headers is refused with `BadSound`, the others give the samples that can be read, nothing traps, and no memory of the decoder is lost

### Requirement: R103 Splitting channels
A stereo sound SHALL be split into two mono sounds of equal length, for positional playing.

#### Scenario: T306 Split channels
- **GIVEN** stereo fixtures as ACM, Ogg, and WAV with 8 and 16 bits, with 1, 1023, 1024, 1025 and 5000 frames for WAV
- **WHEN** a Blood test splits them
- **THEN** the left and the right samples are the even and the odd samples of the whole sound (D101 to D103), and for ACM they equal the C++ vectors

### Requirement: R104 Loading by name
A sound SHALL be found by its name through `Resources`, and its content decides the format.

#### Scenario: T307 Load sounds
- **GIVEN** a layer of `Resources` with an Ogg file named `.wav`, a WAVC file named `.wav`, an ACM file, an Ogg file named `.ogg`, a damaged file, and a name with two formats
- **WHEN** a Blood test loads each name, and one that does not exist
- **THEN** each sound is decoded, the first format in the order of C++ is used, and the damaged and the missing one give nothing and are logged
