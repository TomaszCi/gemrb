## Code changes

- `blood/movie/package.blood` keeps `gemrb.movie`. Declare workspace dependencies for resources, streams, audio, host, geometry and images as used, testkit for tests. Keep file and device access at the edges.
- `movie.blood` opens owned bytes or a resource from `gemrb.res.Manager.find` with `Format.Mve` (0x2).
  Both plugins register mve. Probe the four BIKi bytes or the 26-byte Interplay header including embedded zeros.
  Use checked little-endian reads, sizes and products before slicing, allocating or advancing.
- `bink.blood`, `bundles.blood`, `bink_audio.blood` and transform and table files replace `BIKPlayer`, `GetBitContext`,
  `binkdata.h`, DCT, FFT and RDFT. Keep upstream attribution. Mask low index flags before checking monotonicity,
  use declared file size plus eight as the final boundary, cap at one million frames and validate maximum packet size.
  Consume the track length only when present. Decode aligned plane bundles, padded blocks, previous-picture references,
  integer inverse transforms and residuals. Respect sample-rate bands at 22050 and 44100, stereo RDFT interleaving,
  DCT per channel, 1/16 overlap and aligned blocks. Decode the whole blocks that fit in the reported output and ignore the rest (D812).
- `mve.blood`, `mve_video.blood` and `mve_audio.blood` replace `MVEPlayer` and the three low-level decoders.
  Read setup chunks and then segments within chunk bounds. Handle mode, buffers, timer, palette, code map, video data,
  display and stream end separately. Skip bounded extensions including compressed palette as `ProcessSegment` does.
  Use 8×8 blocks, low nibble first, swap buffers on delta, check the linear offset of motion, not each axis, because blocks may wrap past the sides as in C++ and RGB555 secondary offsets.
  Enforce C++ limits of 65000 bytes per segment, 900000 for audio storage and 12300000 for both video buffers,
  and palette start plus count at most 255. Decode stream mask bit zero, signed predictors and saturating deltas.
- `picture.blood` converts visible rows to RGBA. Expand RGB555 by bit replication, use palette components shifted left two,
  and limited-range BT.601 for 4:2:0 (nearest chroma, clamp after rounding). Draw to a black game-size `Surface`
  with centered clipping. Keep conversion in WS-08. `Host.present` scales the finished game surface.
- `playback.blood` owns pacing, input, overlays and stream lifetime. `*_tests.blood` drive the public entry points.
  `bench` cases belong with the package. Update `blood/AGENTS.md` with replacements, commands and verified differences.

## Interface

Opening returns a sequential movie with dimensions and time base. Each read yields ordered PCM and the next
complete native picture with one-based number and timestamp, or stable End. Allow terminal audio and end without
a picture. Keep reference storage private. Distinguish Missing, Unsupported and Malformed from completion.
Bound Bink dimensions to 4096 per side, packet and decoded PCM to 64 MiB each, and reject zero or overflowing
durations. Never loop without consuming input or advancing a bounded counter.

Playback takes the screen size, settings and optional ordered cues with an overlay callback. Return Completed,
Skipped, Quit or a load/decode failure. Schedule frame n from start plus floor((n−1) × 1000000 × denominator /
numerator) microseconds for Bink, or accumulated MVE timer rate times subdivision. Hold the final picture for its
period. Feed validated PCM in order as due, including late frames. Decode through missed periods and show only
the most recent due picture. Never wait indefinitely for `has_processed`. Stop and free once on every exit.
Poll `Host.poll` during waits at intervals at most 10 ms and before catch-up frames. Use `Events.dispatch` and
handle KeyDown, Press, Quit, ControllerDown for every button but Guide, Start and the right stick (5, 6 and 8), and TouchDown with one finger. Toggle on key code s independently of text messages. Resolve the last cue at
or before the displayed number, default color (233,226,202,255), clear when disabled. No overlay means no text.

`Game.cpp` and `GameScript/Actions.cpp` call `Interface::PlayMovie`. `GemRB_PlayMovie` consults the dictionary
unless forced. `Interface.cpp` handles the star sentinel, overrides, speech, music, ambients, subtitle flags and
table, a modal window, and marks the original name seen on return. Leave those responsibilities with the future
caller. `MoviePlayerControls` handles s, other keys and mouse down inside the blocking loop.

### Public names used by the acceptance tests

`Movie.open(move bytes: Vec<u8>)` and `Movie.find(manager: gemrb.res.Manager, name: str)` return
`Movie` and fail with `MovieError` (Missing, Unsupported, Malformed). Lookup needs `std.sys.Fs` and
`std.Log`. A movie exposes `size() -> gemrb.geom.Size`, `period() -> (u64, u64)` in seconds
(Bink denominator/numerator, MVE microseconds/1000000), and a mutating
`read() -> Option<Packet> fails { MovieError }`. None means End.

- `Packet` exposes `picture: Option<Picture>`, `samples: Vec<i16>`, `channels: u8` and `rate: u32`.
- `Picture` exposes `number: u64`, `timestamp_us: u64`, `native: Native` and
  `surface(screen: gemrb.geom.Size) -> gemrb.host.Surface`.
- `Native` has `Yuv { y, u, v }`, `Indexed { indices, rgb }` and `Rgb555 { bytes }`.
  Each field is a tightly packed visible byte vector. RGB triples are per pixel and RGB555 is little-endian.
- `Cue` has `frame: u64` and `reference: u32`. The overlay may be a no-op closure.
  `Outcome` has Completed, Skipped and Quit.

```blood
pub fn Movie.play(
    move movie: Movie, screen: gemrb.geom.Size, settings: gemrb.audio.Settings, enabled: bool,
    cues: [Cue], color: Option<gemrb.image.Color>,
    overlay: (mut gemrb.host.Surface, Option<u32>, gemrb.image.Color) -> ()
) -> Outcome needs { std.sys.Clock, gemrb.host.Host, gemrb.audio.AudioBackend } fails { MovieError }
```

The generated `inputs_tests.blood` embeds a compressed four-frame cycle with the full header and trailer
for each benchmark. This keeps file access out of service-free `blood bench` functions. Setup expands the
cycle fifteen times before the first timed step. T546 and T547 check the workload under `blood test` and
gate the median of five single-sequence measurements under `blood bench -k movie`.

## Decisions

See proposal for alternatives and the approved choices. Use real decoders, resources, surfaces and event dispatch.
Only replace the external clock, host device and audio device with deterministic recording layers in tests.
No movie GoogleTests were found under `gemrb/tests`.

### Fixtures and vectors

- `gemrb/tests/resources/movies/make.py` uses Python standard-library bit and chunk writers, fixed inputs and no downloads.
  Generate small four-picture clips and corrupt variants from the scenario matrix. Include non-neutral chroma,
  nonidentity Huffman trees, nonzero AC, distinct stereo channels, predictor saturation and a packet-free end.
  Keep a manifest of intended blocks, dimensions, sample counts and periods independent of the decoder.
  Use 32×32 or larger for motion and separate 32×16 color bars. Read the PST override in place.
- Add `blood/e2e/MovieVectors.h` to `Vectors.cpp` and call from main alongside `AudioVectors` and `HostVectors`.
  Extend the scenario list in `vectors_e2e.py`. Batch all harness edits before building. The target links core,
  not the movie modules. Include unchanged plugin sources and their helper translation units in the test build
  with registration suppressed locally, isolating conflicting symbols as needed. Use test-only adapters at
  the stream, timer, audio feed and `VideoBuffer::CopyPixels` boundaries. No new plugin build or engine edit.
  Suppress real waits and frame skipping. Capture copies even on false returns, recording extra terminal copies
  separately from play markers. Check defined differences with safe probes only. Never feed unsafe mono, zero-track
  or corrupt inputs to C++ for the sake of coverage.
- Write `gemrb/tests/resources/foundations/movies.txt` with fixture name, number, dimensions, period, native
  hashes and audio metadata. Hash visible rows only in Y/U/V order, indexed bytes and expanded RGB separately,
  or little-endian RGB555 words. Use `gemrb.testkit.hash_bytes` and `hash_pcm` conventions. Store short Bink PCM
  sequences as signed decimals for tolerance checks. No timestamps from the machine. Inspect the first four
  outputs against fixture intent before accepting vectors. Never derive expected hashes from Blood.
- Generate benchmark inputs locally outside timing. Repeat a mix of intra, patterned, motion and delta pictures
  with audio, keeping MVE segments within limits. Time 60 sequential reads, PCM consumption and surface conversion
  per iteration with a checksum of every output. Exclude generation, disk, host swaps, device latency and sleeps.
  Warm up once, take five measured sequence times per codec, report median seconds and 60 divided by median.

## Risks

C++ fixture acceptance, duplicate terminal copies, floating transform differences, registration isolation and
performance all need runs. A synthetic corpus cannot establish compatibility with every game. Record unsupported
variants and any extra differences with evidence. Check longer local clips for drift if available. Backend queue
limits may cause silent continuation. Revisit the Bink safety caps if a valid game exceeds them.

## How to run

From the repository root in `blood-dev-box`, after tests and fixture generator exist. Configure only if needed.
Build once per round after the complete C++ batch. Reuse the binary across roles.

```sh
python3 gemrb/tests/resources/movies/make.py
cmake -S . -B build/blood-check/cpp -G Ninja -DUSE_TESTS=ON -DUSE_BLOOD=OFF -DGEMRB_TRACE=ON
# On a clean build the legacy suites also need runtime modules in tester.cfg's PluginsPath.
# On subsequent runs omit everything after blood_vectors.
cmake --build build/blood-check/cpp --target blood_vectors \
  2DAImporter ACMReader AREImporter BAMImporter BIFImporter BMPImporter BMPWriter CHUImporter \
  CREImporter DLGImporter DirectoryImporter EFFImporter FXOpcodes IWDOpcodes PSTOpcodes GAMImporter IDSImporter INIImporter \
  ITMImporter KEYImporter MOSImporter MUSImporter NullSound NullSource OGGReader OpenALAudio \
  PLTImporter PNGImporter PROImporter PVRZImporter SAVImporter SDLVideo SPLImporter STOImporter \
  TISImporter TLKImporter TTFImporter WAVReader WEDImporter WMPImporter ZLibManager
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors --update
git diff -- gemrb/tests/resources/foundations gemrb/tests/resources/formats/expected
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
blood check
blood lint
blood test
blood test --guard
blood bench -k movie
```

Use `--update` only for initial reference capture or a reviewed fixture change. Repeat only Blood commands for
Blood edits. Do not run full or bridge builds in this task.
