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

- `gemrb.movie` is a sequential CPU decoder and blocking player. The scalar loops meet the throughput target.
  It uses `ResType.Mve.format()` for both codecs. WS-05 represents `Format` as a struct.
- WS-09 presents the game surface and dispatches input. WS-07 streams PCM. The caller supplies subtitle
  references and an overlay, leaving font rendering and game state to later integration.
- As in WS-07, the approved exception to migration rule 4 defers the C ABI and removal of the C++ plugins.
  WS-08 omits VLC, seeking, multiple Bink tracks, other Bink versions and external soundtrack overrides.
- See Movies in `blood/AGENTS.md` for D810 to D819 and the C++ evidence. These changes apply only to Blood.
  The 26-byte Interplay signature ends in `33 11` in the PST override and fixtures. The C++ literal ends in
  `11 33` but the comparison stops at the embedded zero.
- For unaligned dimensions the C++ Bink luma allocation uses visible width times height while the decoder
  writes complete blocks. This risk was identified by reading the source only. Blood pads reference planes
  to whole blocks and copies out visible rows.

## Tests

T530 to T545 and T549 to T551 use generated clips, native picture hashes and PCM from the C++ vectors, and the truncated PST
override. Floating transforms allow one signed sample unit of error. T546 and T547 exercise the same workloads
in tests and in `blood bench -k movie`. Each release benchmark warms up once and measures five sequences of
60 pictures at 640×480, including conversion, sound and checksums. The target is a median of at most two
seconds per sequence. T548 regenerates the safe C++ observations for comparison. The synthetic clips do not
establish compatibility with every game movie.
