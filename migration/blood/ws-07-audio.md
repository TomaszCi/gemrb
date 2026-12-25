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

- Decoders (ACM, WAV, MUS) are pure: port to Blood. OGG Vorbis: FFI to
  libvorbis unless a Blood decoder exists by then.
- Device output: Blood's `audio` package covers synthesis, not device output
  (check at start of WS). Plan: `extern service OpenAl` over libopenal
  (positional audio, EFX reverb as today) → `layer AudioBackend.OpenAl`;
  `layer AudioBackend.Null` for tests/CI (`AudioDriver = none`).
- Audio runs on its own thread: use `std.tasks` + `Channel` to feed buffers.

## Tests

`Test_RingBuffer` (4). Add: decode ACM/WAV from `demo/sounds` and `demo/music`
→ PCM hash vs C++; MUS playlist parse; ambient scheduling with
`std.sys.Clock.Test`.
