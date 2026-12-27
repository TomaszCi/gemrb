# WS-08 movies, review 1

"Measured" means run, "read" means argued from the code only.

Most probes compare Blood with the existing C++ build: a copy of `blood_vectors`, changed only in the path it reads its clips from, decoded
clips that I generated, and Blood decoded the same files. No C++ was built. The probes, the clip generator and a copy of the workspace are in
`review1-probes` in the scratch directory of the session. With the committed clips, that copy printed the committed `movies.txt`.

**Result:** on well-formed random streams the decoders agree with C++. The defects are in what Blood refuses: findings 1 to 3 are movies that
C++ plays to the end and Blood stops with Malformed.

## Findings

### 1. `spec`, high: a Bink movie stops when an audio packet reports a size that is not a whole number of blocks
`blood/movie/bink_audio.blood:26` (`bytes % (count * 2) != 0`) and `:51` (`r.at != data.len() * 8`).
- Measured: a stereo DCT clip whose packets report 100 bytes more than their blocks hold, and an RDFT clip with 4 spare bytes after the last block.
  C++ plays all four pictures of both. Blood fails on the first `read`, so nothing is shown.
- C++ decodes the blocks that fit and drops the rest (`BIKPlayer.cpp:604`). Its comment at `:613` says that using the decoded size "provides almost
  perfect sound" and the reported size gives "worse results". That only makes sense if real movies have such packets. I have none to confirm it.
- D812, T545 and `count.mve` (reports 1924 for 1920) require the refusal, so this needs a decision.
- Options: (a) as in C++, decode the whole blocks that fit in the reported size and ignore the rest; (b) keep the refusal; (c) play the picture
  without the sound of that packet.
- Recommended: (a). Keep Malformed for a packet that is larger than its frame, has fewer than 4 bytes, reports more than 64 MiB, or ends inside a
  block. Amend D812 and T545, make `count.mve` a clip that plays, and add its samples to T548, as C++ decodes it safely.

### 2. `impl`, high: Interplay motion that wraps around the side of the picture is refused
`blood/movie/mve_video.blood:45` (`sx < 0 || .. || sx + 8 > w`).
- Measured: six clips (both depths) with random vectors that stay inside the buffer but may cross the left or right edge. C++ decodes every one to the
  end. Blood fails in every one.
- C++ checks only the linear offset, `0 <= offset <= max_block_offset` (`mvevideodec8.cpp:30`, `mvevideodec16.cpp:31`). A block past the right edge
  continues one line lower.
- From memory, not checked here: FFmpeg's `interplayvideo.c` handles this wrap explicitly in `copy_from`, which suggests that real files use it.
- `design.md:16` says "check both motion axes", but no requirement, scenario or listed difference covers it.
- Fix: compute `src = (y + dy) * w + x + dx` and refuse only `src < 0` or `src > (h - 7) * w - 8`. Correct the design line and add a clip with wrapped
  vectors to T548.
- Read: Bink motion (`bink.blood:131`) has the same check and C++ has none at all. Reading outside the plane must stay refused. Whether real Bink
  files wrap is unknown.

### 3. `impl`, high: an Interplay movie whose second chunk already shows a picture does not open
`blood/movie/movie.blood:60` (`if chunk(mut m, mut packet)? { fail .Malformed }`, twice).
- Measured: a clip with video and sound set up in one chunk, followed by five display chunks. C++ opens and plays it. Blood gives Malformed from `open`.
- A movie without sound has the same form: one setup chunk, then pictures. C++ allows it on purpose: the second `ProcessChunk` only has to be
  `!= ERROR` (`MVEPlayer.cpp:52`). It then loses the first picture, which Blood need not copy.
- No clip has this form. All MVE clips have two setup chunks and sound.
- Fix: stop the setup as soon as the size is known, or keep the first picture in `m.initial` and return it from the first `read`. Add a clip without
  sound for Interplay, as T533 has for Bink. If the first picture is kept, list the difference.

### 4. `test`, high: the clips do not reach most of the decoder, 23 of 26 mutants survive
Measured with `blood test blood/movie` in the copy, 18 tests each. Two of the three caught were controls. The third was a sign in the IDCT.
Survivors:
- Bink sound: all spectral coefficients dropped, quantizer scale, frame length at 44100 Hz, overlap shift at 44100 Hz stereo.
  `make.py:48`, `transform` writes only the first two values of each block, at 16000 Hz. T537 therefore tests no band, width or quantizer.
- Bink trees and bundles: order in merged trees, run lengths of block types, the repeat flag, groups of DC deltas, the tree chosen by the last color.
  `make.py` uses tree 0 and one explicit tree only.
- Bink blocks: run pattern index (always 0), scaled blocks other than pattern, quantizer index (always 0), expansion of the coefficient tree, sign when
  residue is refined, cropping of padded planes.
- Interplay: every variant of codes 7 to 10 chosen by the order of the colors or the high bit (cell width, split halves, and all of them at once),
  motion codes 2 and 3 above 55, the version check of compressed sound.
- `picture.blood`: red from V, green from both, and the position of the chroma sample. T540 has only neutral chroma, so color could be wrong
  in every Bink movie without a failing test.
- T532 promises Huffman trees, runs, scaled blocks and AC coefficients. The clips have one trivial case of each.
- Fix: replace or extend the clips with richer ones. The generator of this review (`gen/gen.py`) writes streams that both decoders accept and has every
  item above except chroma conversion and cropping. A fixed seed for a few small clips, including one at 22050 Hz and one at 44100 Hz, is enough. Add one
  Bink clip with colored chroma to T540 with expected RGB values, and one of 44×36 (see "Checked").

### 5. `spec`, medium: a movie cannot be skipped with a controller or by touch
`blood/movie/playback.blood:56` and `:58`. Only `KeyDown`, `Press` and `Quit` are handled.
- Read, and measured for the event: `Events.dispatch` gives a `ControllerDown`, not a `Press`, so it falls into `_ => {}`. `Movie.play` also makes its own
  `Events.new()`, where `touch_enabled` is false, so touches are dropped. The SDL layer drops the mouse events that SDL makes from touches.
- In C++ the buttons A, B and left stick, and a touch with one finger, become a mouse press (`View.cpp:803` and `:846`), which stops the movie.
- T542 and the design list only keys, mouse and quit. The difference is not listed.
- Options: (a) also skip on `ControllerDown` when `gemrb.host.controller_mouse_button` gives a button, and on `TouchDown` with one finger, with touch
  passed in by the caller or enabled here; (b) list it as a difference and leave it to the integration.
- Recommended: (a). It is a few lines, and without it players on a handheld must watch every movie. Add both inputs to T542.

### 6. `spec`, low: a movie that ends without an end marker finishes with Malformed
`blood/movie/mve.blood:27`.
- Measured for Blood: an Interplay clip without the final end-of-stream chunk gives all four pictures, then an error. Read for C++: `DecodeFrame` copies the
  last picture and returns false, and `Play` ends normally.
- All pictures are shown, so only the outcome differs. A caller that treats an error as "not seen" would act differently.
- Options: (a) end normally if the file stops exactly between two chunks; (b) list the difference.
- Recommended: (a).

### 7. `spec`, low: a skipped block in the first Bink picture stops the movie
`blood/movie/bink.blood:124` (`if first { fail .Malformed }`).
- Read: C++ copies from the second buffer, which it has allocated but not cleared (`BIKPlayer.h`, `get_buffer`). What it shows is undefined, but it goes on.
  Not listed. I do not know whether real movies do this.
- Options: (a) start with a black previous picture (luma 16, chroma 128); (b) keep the refusal and list it.
- Recommended: (a). It also removes the special case `first`.

### 8. `test`, low: the limit of one million pictures is not tested
`many.mve` has 984 bytes, but an index of 1000001 entries needs 4 MB. Read: `minimum > end` in `open_bink` refuses it even without `frames > 1000000`.
T544 passes either way. Fix: accept this and say so in the manifest, or drop the claim. A 4 MB clip is not worth it.

## Checked and found correct

- **Decoders against C++, measured:** 5 seeds, 45 random clips of 4 pictures. All pictures are equal. Interplay sound is equal, and Bink sound differs by
  at most 1. The clips cover all 16 trees in both forms, repeats and runs, bundles over several rows, all block types and scaled blocks, all patterns,
  random coefficients, residue and quantizers, DCT and RDFT in stereo from 8000 to 48000 Hz, 1 to 3 sound blocks per packet, and all Interplay
  codes and variants at both depths with random buffer swaps, palettes and compressed sound.
- **Tables, measured:** scan, tree codes and lengths, patterns, both quantizer tables and the audio deltas equal the C++ sources value by value.
- **Sizes that are not multiples of 8, measured in Blood only:** 44×36, 43×35 and 41×33 give the cropped planes of the same stream at 48×40. C++ cannot be
  the reference, as its rows overlap there.
- **Damaged input, measured with `--guard`:** 2000 clips with three random bytes changed. No trap and no endless loop.
- **T548 comes from the C++ code:** the harness includes the unchanged plugin sources, and its output changed with my clips and matched independent decoding.
- **Playback, read:** deadlines come from the start of the movie, so there is no drift. The last picture is held for its period. Late pictures are dropped
  while their sound is fed. The stream is stopped and freed on every exit, including errors. The clock is monotonic. Cues are safe at both ends.
- **Limits, read:** sizes, offsets, timer products and sample counts are checked before memory is reserved.
- **Code, read:** no debug leftovers. The workspace has no other general bit reader to share. I found no false statement in `blood/AGENTS.md` or
  `migration/blood/ws-08-movies.md`, but the differences of findings 2, 3, 5, 6 and 7 are missing.

## Commands

| Command | Result |
|---|---|
| `blood check` | ok |
| `blood lint` | 4 advisories, in formats, host and image, none in movie |
| `blood test` | 485 of 485 passed (139 from the cache) |
| `blood test --guard` | 485 of 485 passed |
| `vectors_e2e.py` | 4 of 4 passed |
| `blood bench -k movie` | BIKi 0.355 s (169 fps), Interplay 0.245 s (245 fps) per 60 pictures |
| `sha256sum -c tests.sha256` | all files match |

## Not checked

- No movie of a real game, so how often findings 1, 2, 3 and 7 occur in practice is unknown.
- Mono Bink sound with nonzero values has no C++ reference (D811). Its code path is the same as for stereo.
- A scaled Bink block in the last row or column of a plane with an odd number of blocks is refused (`bink.blood:107`, `:113`). C++ writes past the
  plane. Whether encoders produce it is unknown.
- No real sound card, window, controller or touch screen. The C++ side of finding 5 was only read.
