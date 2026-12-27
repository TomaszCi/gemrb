# WS-07 audio, review 2

Run in a scratch copy (deleted). 39 of 39 audio tests pass there. `tests.sha256` matches. No defect of high severity is left.

## Findings

### 1. `test`, medium: T333 fails now and then on a busy machine
`blood/audio/ambients_tests.blood:307` (`gap < 500` in real time).
- It failed in 4 of 28 runs of the whole audio suite with mutants that have nothing to do with it (rate limit, Ogg count, speech configuration, pause of music), while three test runs shared the machine. It also failed in 1 of 10 runs with 8 busy loops on its 2 cores: "gap of 863 ms before sound 3".
- 863 ms is less than the second of the old defect, so the likely cause is a task that did not get the processor. That is not proven.
- The first half of T333, with the test clock, already catches a missing retry without real time.
- Fix: in the task, check only that sounds go on, that off and on work, and that it ends. Leave the length of the gap to the first half, and change the THEN clause of T333.

### 2. `test`, medium: nothing checks that a stop drops the parts that wait
`blood/audio/music.blood:235`, `music.waiting.clear()`.
- Without this line all tests pass, but the player then hears a part of the old piece after a hard change. Proven with a temporary test: play list `x` until one part of B waits, `switch_to("long.mus", true)`, `step`. The next sample fed must be 0, the first of the new piece. It passes now and fails without the line.
- Fix: add that to T326.

### 3. `impl`, low: a file with a very low rate blocks the music for minutes
`blood/audio/music.blood`, `Music.read_part` (at least 1 sample per part) and `follow_cues`.
- A WAV of 400 KB with a rate of 8 Hz has 200000 parts of one sample. A soft end reads and feeds them all in one step: more than 100 s, also with `--release`, with the mutex held. Normal files are fast (below).
- Only damaged or hostile files have such a rate. It is the same kind of file as in D107, which now has an upper limit for the rate but no useful lower one.
- Fix: refuse rates below about 1000 Hz, or give a part a minimum size. The recorder's fixtures use 1000 Hz and more.

### 4. `test`, low: two more branches of the waiting parts are not tested
- `Music.step`: after a format change, `starting` must stay true until 8 parts are fed. A mutant that ends the start at the first refusal passes. The music then plays with one part of 125 ms in advance, so it can stutter.
- `Music.step`: parts that wait may not be fed while the music is paused. A mutant that feeds them passes, because T326 pauses when nothing waits.

### 5. `spec`, low: D115 is wider than the code
`blood/audio/playback.blood:144`. The comment says that a split line queued behind an unsplit one plays only its left channel. D115 in the proposal and in `blood/AGENTS.md` says "both uses are right" for speech as well.
- It can happen in the engine: `VerbalConstant` with `DS_QUEUE` (`Actor.cpp:886` to `897`, `1165`, `3630` to `3642`) queues lines on the source of speech, and those of non-party actors have a place (`GSUtils.cpp`). It needs a stereo voice line, and C++ loses the channel there as well. So the limit is acceptable.
- Fix: one sentence about it in D115.

`nit`: no test has a pitch variance above 2147483647, so the upper clamp in `step_one` can be removed unnoticed. The boxes 1.1 to 1.3 in `tasks.md` are still open.

## Findings of review 1

| Finding | Result |
|---|---|
| 1 rates of pieces | fixed, T325 and T334 fail without it |
| 2 ACM block | fixed, T336 |
| 3 gaps of ambients | fixed, T333; see finding 1 for its stability |
| 4 length of Ogg | fixed, T336 |
| 5 speech | fixed when a line interrupts or nothing plays, T335; see finding 5 |
| 6 `run_ambients` | tested by T333 |
| 7 leak check | works, T305 fails without `ov_clear` |
| 8 surviving mutants | all caught now |
| 9 equal ambients | one is removed for each, T329. By reading: if `set` runs before the old map removes an equal ambient, the new one still goes. I found no such order in the C++ engine |
| 10 occlusion | documented in the proposal, `blood/AGENTS.md` and the plan file |
| 11 count of playlists | fixed, T323 |
| 12 D110 | text corrected |
| 13 conversions, rate, comment | fixed |

## Questions

- **16 bits in ACM:** the claim is right. The first level saves values that come from a table of `i16`, so cutting them changes nothing.
- **`>=` for the radius:** now caught by T329.
- **Waiting list:** a soft change reads the whole rest of the piece, as C++ does. It is fed in the same step unless the format differs or the music is paused, so it is limited by the piece, at most 256 MiB of samples. While paused it stays in the list; C++ would have fed it. Later steps do not read more while a part waits.
- **Time with the mutex held**, 3 minutes of stereo at 22050 Hz after a soft end: ACM 166 ms with `--release` and 710 ms in a test build, WAV 33 and 109 ms. C++ also decodes under its lock.
- **Part refused for another reason:** it is tried again every 30 ms and the music stays silent, until a hard change. The remaining reason is that OpenAL is out of memory, as `Sound.open` has checked rate and channels. By reading; acceptable.
- **Retry of 10 ms:** looping ambients are excluded, and a mutant without that fails in T328. A stuck source would cost a step every 10 ms and no more. Nothing in the package pauses such a source.
- **Speech with two channels:** one more source for the whole program. Mono lines use only the first one.

## Mutants

28 tried, 22 caught, 6 not.

- **The 13 left of review 1:** all caught. T311: `set_volume`. T312: format change. T313, T335: right channel. T314: buffers of streams. T318: `stop_looping`, `mono`. T319, T335: `configure`. T325: rest of the old piece. T326: silent backend. T329: radius, ambient that is off. T333: `run_ambients`. T305: `ov_clear`.
- **New, caught (9):** refused part dropped (T325, T334), no retry (T333), retry for looping ones and with intervals (T328), removed ambient kept in the list (T329), limits of block and rate (T336), Ogg samples not counted (T336), flat source for speech (T335).
- **New, not caught (6):** no clearing on stop (2), start ended too early and feeding while paused (4), upper clamp of the pitch (nit). Two more make no difference that can be heard: the retry for an ambient that is out of range, which then stops a few ms later, and reading on while a part waits.

## Stability

| Runs | Result |
|---|---|
| T305, T314, T327, T333, T334, T335, 10 times while mutants ran | all pass |
| The same, 10 times with 8 busy loops on their 2 cores | T333 failed once, the others passed |
| Whole audio suite, 10 times on 4 cores and 8 times on 2 | all pass |

## Docs

The tables D100 to D117, the occlusion note and the plan file agree with the code, except for finding 5.

## Not checked

C++ was only read: no build, `vectors_e2e.py` or CTest. No real sound card. `blood check`, `blood lint`, `blood test --guard` and the other packages were not run.
