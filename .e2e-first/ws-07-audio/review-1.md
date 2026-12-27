# WS-07 audio, review 1

Checked by reading the C++ code and by experiments in a scratch copy (deleted). The 35 tests pass there, and `tests.sha256` matches.
"Measured" means run; "read" means found by reading only.

## Findings

### 1. `impl`, high: a piece with another sample rate than the piece before it is lost
`blood/audio/music.blood:247`, `Music.feed_part` (`let _ = AudioBackend.feed(..)`) and `:206`, `Music.step` (8 parts in advance); `openal.blood:355`, `feed`.
- OpenAL refuses a buffer whose format differs from those still in the queue. `feed` then gives false, but `feed_part` ignores it and drops the samples it has read.
- Measured on a loopback device: `feed` at 22050 Hz gives true, then at 44100 Hz false. A list with A (1 s, 11025 Hz) and B (1 s, 22050 Hz), 5.4 s rendered: B is never heard. With equal rates both alternate correctly.
- Read: C++ also loses samples here, but `FillBuffers` stops at the first refused part, while Blood goes on and drops all 8. Neither is in the known differences.
- Breaks R112 ("without gaps between pieces"). T325 tests exactly this case, but its recorder accepts every format, so it hides the defect.
- Fix: keep a refused part and offer it again when the queue is empty. Add a test on the loopback device, or let the recorder refuse mixed formats.

### 2. `impl`, high: an ACM file of 18 bytes blocks for 31 s and takes 512 MiB
`blood/audio/acm.blood:35`, `open_acm` (`Vec.filled(columns * rows, 0)`) and `next_block`.
- Only the number of samples is limited, not the size of a block. 15 levels and 4095 rows give 134 million `i32`, all decoded for a sound of 163 samples.
- Measured: header of `method19.acm` with the bytes 12 and 13 set to 0xFFFF, plus 4 zero bytes: 54 s in a test build, 31 s with `--release`. In `run_music` or `run_ambients` the mutex is held meanwhile, so callers wait too.
- T301 sets rows to 0 but never to a large number with many levels. D107 names only the claimed samples.
- Fix: refuse blocks above a limit that real files do not reach, and test it.

### 3. `impl`, medium: an ambient without pauses gets gaps of a second in `run_ambients`
`blood/audio/ambients.blood:181`, `step_one` (`if state.is_playing() { return .Some(state.delay) }`) and `:241`, `run_ambients`.
- The next sound is due at `now` + length, but `now` is taken before the sound is loaded and started. At that time the old one still plays, so the step returns the fallback of 1000 ms.
- Measured with `run_ambients`, the recording backend and a sound of 100 ms. Starts in ms: 37, 1104, 1203, 1302, 1407, 1506, 1605, 1703, 2805, 2904. There are gaps of 1.1 s after the first and the eighth start.
- Read: the same rule is in C++, but its thread waits for the length after the sound was started, so it wakes later. T328 compares only `step` with a clock that is exact.
- Fix: in `run_ambients`, or for `interval == 0` while the sound still plays, try again soon instead of after a second. If `step` changes, list the difference.

### 4. `impl`, medium: Ogg files are not held to the length they claim
`blood/audio/sound.blood:105`, `Sound.read` (`Vorbis.read`), and `ogg.c`.
- The limit of 256 MiB checks `ov_pcm_total`, which comes from page positions in the file. Reading does not stop there; C++ stops at `samplesLeft`.
- Measured: `stereo.ogg` with changed positions and valid checksums claims 20 samples and gives 16640. So D107 ("more than 256 MiB of samples are refused") is not true for Ogg: `read_all` has no bound but the data. `length_ms` is wrong too.
- Fix: count the samples that are left, as for ACM and WAV. Add the file to T305.

### 5. `impl` and `spec`, medium: speech keeps the channels of its first source
`blood/audio/playback.blood:143`, `Sounds.speak` (`if sounds.speech.is_none()`).
- Measured on the OpenAL layer: a source made with a flat configuration, then configured as positional, plays a split stereo sound without its right channel. A sound only on the right is silent.
- It can occur in the engine. `GSUtils.cpp` (`DS_SPEECH`) uses a flat configuration for the party, dialogs and cutscenes and a positional one for others; `TLKImporter` and `VerbalConstant` are always flat. All share one source. It needs a stereo line, which every plain ACM is.
- C++ has the same defect, so it is no regression, but D115 says "both uses are right".
- Fix: replace the source if `config.spatial` changes and the line interrupts or nothing plays. Otherwise limit D115 and list the rest.

### 6. `test` and `spec`, medium: `run_ambients` has no test and no scenario
`blood/audio/ambients.blood:232`.
- Mutant: a `run_ambients` that never calls `step` passes all tests. It is a public function in the interface of `design.md`, and `run_music` has T327.
- A test is possible: a layer of `Resources` that owns its data works in a task. Such a test found finding 3.
- Fix: add a scenario under R113, with `PoolTasks`, the recorder and cancellation.
- The note in `blood/AGENTS.md` that it cannot run with `gemrb.res.Live` is right: the compiler refuses it with `worker_violation`.

### 7. `test`, medium: the leak check of T305 cannot fail
`blood/audio/sound_tests.blood:216`, `assert resident_kib()? < before + 20000`.
- Without `ov_clear` in `ogg.c`, 200 rounds grow by 13984 KiB, below the limit of 20000. The correct code grows by 8 KiB. T305 promises that no memory of the decoder is lost.
- Fix: a limit of about 2000 KiB, after one round to warm up.

### 8. `test`, medium: more mutants that no test notices
- `openal.blood:309`, `enqueue`: the right channel of a positional stereo sound is never queued. T313 has silence on the right, so it cannot see it. This is the main promise of R103 and T313.
- `openal.blood:303`, `enqueue`: no stop when the format changes. T312 changes it only after the sound has ended.
- `openal.blood:249`, `drop_played`: buffers of streams are never deleted, a leak for as long as music plays.
- `openal.blood:340`, `set_volume` does nothing. Only `set_stream_volume` is tested on the device.
- `playback.blood:147`, `speak`: `configure` is left out. T319 never looks at that call.
- `playback.blood:171`, `Sounds.stop_looping` does nothing.
- `playback.blood:47`, `mono: true` for all sounds. T318 plays the stereo sound positional first, so D115 is tested in one direction only.
- `music.blood:222`, `follow_cues`: the rest of the old piece is not fed on a soft change.
- `music.blood:219`, `follow_cues`: music is decoded although the backend is silent.
- `acm.blood:242`, `join_band`: the first level does not cut its memory to 16 bits. The fixtures have no values that large.
- `ambients.blood`, `is_same`: an ambient that was switched off is not removed any more.

### 9. `impl`, low: ambients are removed by equality, not by identity
`blood/audio/ambients.blood:87`, `Ambients.remove`.
- C++ compares pointers. `Map` removes its ambients when it is destroyed (`Map.cpp:230`). If an equal ambient of another map is active by then, for example the same area loaded again, Blood removes that one as well. Read; whether it happens depends on the order in WS-11.
- Fix: give each ambient a number, or document it for WS-11.

### 10. `impl`, low: occlusion starts one frame late
`playback.blood:109`, `Sounds.start`, and `Ambients.step_one`. Read: `SpatialMonitor::AddHandleToMonitor` evaluates the occlusion at once, so a hidden sound starts muffled in C++. In Blood it is clear until the next `update_occlusion`. Not listed. Fix: list it, or occlude at the start.

### 11. `impl` or `spec`, low: text behind the count of a playlist empties it
`blood/audio/playlist.blood:59`, `Playlist.parse` (`parse_u64`). Measured: `x\n2 #\nA\nB\n` gives 0 entries. `atoi` in C++ gives 2 here. D108 does not say so. Fix: read the leading digits.

### 12. `spec`, low: D110 is too narrow
Read: in C++ a source that never played has not "finished", so with pauses too, a missing first sound keeps an OpenAL source from ever trying the others. Blood tries them. Fix: drop "without pauses" for missing sounds, after a vector confirms it.

### 13. `impl`, `nit`
- Conversions such as `to_i32()` wrap in this version of Blood (measured: `u32` max gives -1). So a pitch variance above about 2.1 billion can still give a pitch below 1 in `ambients.blood:198`, against D114. Clamp before the conversion.
- `music.blood:232`, `Music.set_piece` sizes a part by the rate of the file, so a WAV that claims 4294967295 Hz reserves about 1 GiB. Read.
- `playback.blood:33` says "names of resources have no slash". `VerbalConstant` passes `folder/name`. Only a name ending in `/split` could collide, so just correct the comment.

## The points that were asked for

- `is_silent` equals the check for `AudioDriverName != "none"` in `MUSImporter::PlayMusic` when the driver is chosen by that name. It is better if the null driver is used under another name (`Interface.cpp:2373` sets "null").
- D100 to D115: D107 is not true for Ogg (4), D115 not for speech (5), D110 is incomplete (12), D114 fails for extreme values (13). I found no other false one.
- Music whose piece is missing stops once and does not load again in a loop, as in C++.
- Failure paths of `Device.open`, `load`, `create_source`, `feed` and `ogg.c` free what they made, by reading.
- `feed 500` in T326 and R115 were taken as approved.

## Mutations

25 tried, 11 caught, 14 not.

Caught: ACM bad packed code (T301), WAV length of `data` ignored (T302), distance of walking monsters (T308), ended source not stopped (T312), paused stream resumed (T314), retired buffers forgotten (T318), 7 parts in advance (T325, T326), pending list forgotten (T324), resume not passed on (T326), ambient out of range not stopped (T328), lower limit of the decay (T310).

Not caught: the 11 of finding 8, `run_ambients` without `step` (6), no `ov_clear` (7), and the radius of an ambient with `>=` for `>`, which only matters at the exact distance.

## Not checked

- C++ was read, not run: no C++ build, no `vectors_e2e.py`, no CTest.
- No real sound card, no OpenAL without EFX, no failure forced inside OpenAL.
- Chained Ogg streams whose channels change: `ogg.c` was only read. `ov_read` keeps to the size of the buffer, but the samples would be played with the first number of channels.
- Clocks that go backwards and areas without tables: only read.
- `blood check` and `blood test --guard`; the coder reports them green.
