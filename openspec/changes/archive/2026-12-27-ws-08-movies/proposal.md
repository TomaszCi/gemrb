# WS-08 movies of the Blood migration

## Why

GemRB needs to play the Bink and Interplay movies shipped under the same MVE resource type.
WS-05 can find them, WS-07 can play their samples and WS-09 can show a frame and deliver input.
The Blood game loop needs a player with those boundaries and evidence that it decodes the same pictures as the plugins.

## What Changes

- Fill `blood/movie` (`gemrb.movie`) with the two CPU decoders, a sequential reader and blocking playback.
- Present opaque surfaces, stream sound with movie volume, handle controls and expose timed subtitle references.
- Add reproducible fixtures, C++ vectors, Blood acceptance tests and two throughput benchmarks.
- Record replacements and differences in `blood/AGENTS.md` during implementation.

## Known differences from C++

These are source findings only. T548 must check defined results where safe. Remove disproved findings,
record unexercised cases explicitly and never run unsafe inputs through C++. Fix only Blood.

| Id | C++ source | Blood |
|---|---|---|
| D810 | `BIKPlayer::DecodeFrame` reads an audio length even with zero tracks | Video starts at the indexed offset for zero tracks |
| D811 | `header {}` starts with zero channels and `sound_init` assigns only stereo | One channel for a mono track |
| D812 | `ReadHeader` clamps an oversized frame and `DecodeFrame` ignores audio decode errors | Reject packets that are larger than their frame or end inside a sound block. Ignore what is behind the last whole block, as C++ does |
| D813 | `MVEPlayer::RenderFrame` ignores both video decoders' failure returns, including opcode 6 | Fail without presenting the damaged frame |
| D814 | `QueueAudio` fills even unsigned 8-bit silence with zero bytes | Emit zero signed samples |
| D815 | `IESubtitles::SubtitleAtFrame` selects the first entry before it starts and dereferences the end iterator at or beyond the last cue | No early cue, retain the last cue safely |
| D816 | `MVEPlayer::DecodeFrame` copies before testing `endAfterNextFrame`, including a copy on the final false return | Emit once per play-video marker, no extra copy at stream end |
| D817 | BIK waits relative to the last wake and can omit copies, MVE waits after lookahead | Both use absolute deadlines and omit only obsolete presentations |
| D818 | A skipped or moved block in the first Bink picture copies from a buffer that `get_buffer` does not clear | The picture before the first one is black |
| D819 | `MVEPlayer::Import` runs two chunks before playback, so a picture in the second one is lost | It is the first picture |

## Out of scope

C++ engine or plugin changes, game startup and script bindings, modal windows, cursor and fade management,
music and ambient restoration, dictionary persistence, `mvesnd` overrides, font rasterization, seeking,
multiple Bink tracks, new codec versions, and distribution of game assets.

## Decisions

Each choice below is the recommended option. The user approved the plan with them on 2026-12-27.

- **VLC** — Drop or add optional FFI? Drop MOV and WBM for now. `VLCPlayer` opens paths through libVLC and needs an independent callback and device lifecycle.
- **Bridge** — Export a C ABI or keep Blood independent? No bridge, as in WS-07 and WS-09. This defers the unlinking in README rule 4 to engine integration and leaves C++ intact.
- **Entry** — Recreate `Interface::PlayMovie` and GUIScript or accept resolved resources and cues? Choose the latter plus WS-05 lookup. The caller owns game state and replay policy.
- **Samples** — Ship game extracts, depend on external tools or generate? Use deterministic Python `make.py`. The only standalone MVE found is the 100-byte PST override with no display frame. No standalone BIK, Bink encoder or ffmpeg executable was found. Generate BIKi Huffman, run, scaled, raw, pattern, fill, motion, skip, residue and transform blocks with DCT/RDFT audio, and both MVE depths with palette, block maps, deltas, PCM, silence and compressed audio.
- **Oracle** — Compare screenshots or decoder output? Hash visible native planes and referenced colors before display conversion to avoid driver differences. Compare integer PCM exactly and allow one signed sample unit for floating transforms because math libraries vary.
- **Subtitles** — Wait for WS-10, draw a temporary font or deliver cues? Deliver frame-indexed string references and color to a caller overlay before presentation. This preserves timing without duplicating text layout.
- **SIMD** — Start with intrinsics or scalar loops? Scalar first. No explicit SIMD path was found in the two plugins. Profile and vectorize hot loops if needed to pass the gate with unchanged hashes.
- **Performance** — Measure paced playback or useful work? Gate each codec separately at 30 fps at 640×480 in `blood-dev-box` with `blood bench`, including conversion and PCM but excluding sleeps and physical devices. This measures available throughput.
- **Skip** — Bind Escape only or match movie controls? Lowercase s toggles, other key presses and mouse presses skip. Propagate quit separately so the application can exit.
- **Sync** — Device position or monotonic time? Use absolute movie timestamps since `AudioBackend` has no sample cursor. Preserve decode order and audio when late. Continue silently on backend failure to avoid hangs.
- **Malformed data** — Clamp and continue or fail? Bound reads and allocations and stop at the first invalid packet. Skip only length-delimited unknown MVE segments. This prevents partial output and unbounded work.
- **Bink sound sizes (review 1, finding 1)** — Refuse a stated size that is not a whole number of blocks, as first approved, or play like C++? The user chose to play: whole blocks that fit are decoded and the rest is ignored. D812 and T545 changed.
- **Skip with controller and touch (review 1, finding 5)** — The user chose to add both, as in C++.
- **Which controller buttons (review 2, finding 1)** — Review 1 named only A, B and the left stick, but in C++ all buttons except Guide, Start and the right stick skip. The recommended option, the same buttons as C++, was applied because it follows the choice above. The user confirmed it at the verification.
- **Tests left out (review 2, finding 2)** — Three correct behaviours without a test are accepted: sound in the setup chunks, a packet that states part of a further block it holds, and a last sound block without padding.
- **No end marker (review 1, finding 6)** — The user chose a normal end if an Interplay file stops exactly between two chunks.
- **First Bink picture (review 1, finding 7)** — The user chose to copy from black instead of refusing the movie (D818).
- **Defects of review 1** — Findings 2, 3, 4 and 8 follow the approved goal of the same pictures as C++. T549 to T551, the color of T540 and D819 come from them.
- **Build and review** — Full builds or targeted vectors? Batch all C++ harness edits, build only `blood_vectors` once per round, reuse results and limit review to two rounds to contain build time.
