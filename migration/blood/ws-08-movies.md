# WS-08 Movies

**Depends on:** WS-05, WS-07, WS-09 · **Unblocks:** 17

## Scope

| Source | Lines |
|---|---|
| `MoviePlayer.*` | small |
| `BIKPlayer` (Bink video/audio decoder, DCT, Huffman) | 3.8k |
| `MVEPlayer` (Interplay MVE) | 2.2k |
| `VLCPlayer` (libVLC, EE movies) | 0.2k |

## Design notes

- BIK and MVE decoders are pure CPU code: port, use SIMD where the C++ does.
- VLC: drop, or FFI behind a feature flag. Decide with maintainers.
- Playback: frames go to a `gemrb.host.Surface` that `Host.present` shows (WS-09 uses SDL2
  instead of `ui`, [to be approved](01-strategy.md#deviation-sdl2-instead-of-ui));
  audio to the WS-07 backend; subtitles via WS-10 text.

## Tests

New: decode first N frames of sample BIK/MVE files → frame hashes vs C++.
Performance: `blood bench` must hold 30 fps at 640×480 in `blood-dev-box`.
