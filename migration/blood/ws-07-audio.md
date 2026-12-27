# WS-07 Audio

**Depends on:** WS-02 · **Unblocks:** 08, 16

## Scope

| Source | Lines |
|---|---|
| `core/Audio/*` (AudioBackend, Ambient, AmbientMgr, MusicLoop, Playback, SpatialMonitor, AudioSettings, BufferCache) | 1.7k |
| `MusicMgr.h`, `SoundMgr.h`, `MapReverb.*` | small |
| plugins `ACMReader`, `OGGReader`, `WAVReader`, `MUSImporter` | 1.7k |
| plugins `SDLAudio`, `OpenALAudio`, `NullSound` | 1.7k |

## Design notes

- Decoders (ACM, WAV) and MUS playlists are ported to Blood. Ogg Vorbis is
  decoded by libvorbisfile, by FFI through a small C file, because Blood has no
  decoder for it.
- OpenAL is bound directly as `extern service Al`, with positional audio and EFX
  reverb. `layer AudioBackend.OpenAl` plays on a device, `layer AudioBackend.Null`
  replaces `NullSound` (`AudioDriver = none`).
- `SDLAudio` is not ported, as OpenAL replaces it. Only its ring buffer is, for
  its tests.
- `Music` and `Ambients` have a method `step`. `run_music` and `run_ambients`
  call it in a task, with the value in a `Mutex` instead of a `Channel`, because
  callers need answers such as `is_playing`.
- Sounds and tables are read through the packages of WS-03 and WS-04.
- WS-16 starts the tasks, chooses the device and gives the listener, the hours and
  what is visible. It also needs a layer of `Resources` that a task can use:
  `run_ambients` cannot run in one with `gemrb.res.Live`.
- WS-16 calls `update_occlusion` for each frame. A hidden sound is muffled only
  with the next call after it starts.
- See Audio in `blood/AGENTS.md` for D100 to D117. These fixes apply only to Blood.

## Tests

`Test_RingBuffer` (4). Compare decoded samples, presets, reverb, playlists, the
order of the music and the schedule of ambients with committed vectors from the
C++ code. Fixtures cover formats absent from the demo. An OpenAL loopback device
renders what is played, so the tests need no sound card. As in WS-03, there is no
C++ bridge or `USE_BLOOD` shim for this workstream (an exception to migration
rule 4).
