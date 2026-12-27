## Code changes

- `blood/audio/`: the package `gemrb.audio`. It depends on `gemrb.collections`, `gemrb.formats`, `gemrb.geom`, `gemrb.log`, `gemrb.res`, `gemrb.rng`, `gemrb.streams` and
  `gemrb.strings`, and links `openal` and `vorbisfile`. One file per area, each with its `_tests.blood`: `sound` (reading, splitting, loading), `acm`, `wav`, `ogg` with `ogg.c`,
  `ring_buffer`, `settings`, `reverb`, `backend` (the service and `Null`), `openal`, `playback`, `playlist`, `music`, `ambients`.
- `blood/e2e/AudioVectors.h`: the vectors of this workstream. `Vectors.cpp` only includes it and calls it.
- `gemrb/tests/resources/audio/`: fixtures and the `make.py` that writes them. The stereo Ogg file is written once with libvorbisenc.
- `gemrb/tests/resources/foundations/audio.txt` and `known_differences_audio.txt`: the vectors.
- `blood/AGENTS.md`: a section "Audio" with D100 to D117 and the replacements. `migration/blood/ws-07-audio.md`: the deviations.

No file of the C++ engine changes.

## Interface

The tests use these names. All are in `gemrb.audio`.

| Blood | C++ |
|---|---|
| `Sound.open(move bytes: Vec<u8>) -> Sound` fails `BadSound`; `read(mut out: [i16]) -> u64`, `channels()`, `rate()`, `sample_count()`, `length_ms()`, `close` | `SoundMgr`, `ACMReader`, `WavPCMReader`, `OGGReader` |
| `Sound.read_all() -> Vec<i16>`, `split(samples: [i16]) -> (Vec<i16>, Vec<i16>)` | `read_samples`, `ReadSamplesIntoChannels` |
| `load_sound(name, silent: bool = false) -> Option<Sound>` | `GetResourceHolder<SoundMgr>` |
| `Channel` (an enum), `Settings` with `set_channel(name, volume)`, `load_channels`, the volumes as fields, and one method per preset that returns `Playback` | `SFXChannel`, `AudioSettings`, `AudioPlaybackConfig` |
| `Reverb`, `reverb_of(profile: u32, area_type: u32)`, `reverb_profile(area: str) -> u32` | `MapReverb`, `MapReverbProperties` |
| service `AudioBackend`, with numbers for buffers, sources and streams; layers `OpenAl(device)` and `Null` | `AudioBackend`, `SoundBufferHandle`, `SoundSourceHandle`, `SoundStreamSourceHandle`, `OpenALBackend`, `NullSound` |
| `Sounds.play`, `play_default`, `speak`, `stop_speech`, `update_occlusion(area, view, is_visible)` | `AudioPlayback`, `PlaybackHandle`, `SpatialMonitor` |
| `Playlist.parse(bytes)`; `Sequence`, which gives `Cue`s to load a piece or to stop, with `switch_to(name, hard)`, `end`, `end_now`, `next`, `is_playing`; `Music`, which plays them, with `pause`, `resume`, `step()` | `MUSImporter`, `MusicMgr`, `MusicLoop` |
| `Ambient`, `Ambients.set`, `remove`, `activate`, `deactivate`, `is_active`, `set_volume`, `update_occlusion(view) { point => visible }`, `step(now) -> u64`, with the listener, the hours and the settings as fields | `Ambient`, `AmbientMgr` |
| `run_music(music: Mutex<Music>)`, `run_ambients(..)`, until the task is cancelled | the threads of `MusicLoop` and `AmbientMgr` |
| `RingBuffer<T>.fill`, `consume`, `reset` | `RingBuffer` |

## Decisions

- Playing effects gives a `Handle`, a number that is never used again, because OpenAL gives the numbers of its sources out again. A handle of a sound that has finished does nothing.
- A `Sound` owns the bytes of its file, so music does not borrow from `Resources`. The files are compressed and small.
- Buffers and sources are numbers, as in OpenAL. The backend frees them when it is asked to, or when its layer ends.
- `OpenAl` takes the device: the default one, or a loopback one, whose `render` is only for tests.
- The C++ vectors of ambients use a backend that records its calls, set as the driver of the core. The vectors of music compile `MUSImporter.cpp` a second time, as WS-05 did with `Animation.cpp`.
- OpenAL itself is not compared with C++: the results of a loopback device are checked instead, because the C++ code cannot use one.

## Risks

- The levels that OpenAL renders depend on its version. The tests compare levels with each other, not with fixed samples.
- `/etc/openal/alsoft.conf` or the user can change the mixing. The tests set the format of the loopback device themselves.
- `AudioDriver = none` stays the way to run tests of the engine.

## How to run

Build the C++ side once per round, and only the program for the vectors:

```sh
cmake --build build/blood-check/cpp --target blood_vectors
```

These do not depend on each other, so they can run at the same time:

```sh
blood check
blood lint
blood test --guard
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
xvfb-run -a ctest --test-dir build/blood-check/cpp --output-on-failure -j4   # once, at the end
```
