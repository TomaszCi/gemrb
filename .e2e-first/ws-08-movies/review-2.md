# WS-08 movies, review 2

"Measured" means run, "read" means argued from the code only. The probes are in `review2-probes` in the scratch directory of the session.

**Result:** the decoders agree with C++ on 256 new random clips, and 24000 damaged clips cause no trap. All 8 findings of review 1 are fixed, but the
fix of finding 5 follows a statement of review 1 that was incomplete. That is finding 1 below, the only one to settle before the merge.

## Findings

### 1. `spec`, low, **must fix**: in C++ most other controller buttons skip a movie too
`blood/movie/playback.blood`, the `ControllerDown` case. T542, `design.md` and the test inputs `button x` and `d-pad`.
- Failing input: X, Y, Back, a shoulder button or the D-pad during a movie. Blood goes on playing.
- Read: `View::OnControllerButtonDown` (`View.cpp`) turns A, B and the left stick into a mouse press. Only Start (pause), Guide (text input) and the
  right stick (Alt) have another meaning. Every other button goes to `OnKeyPress`, with the key 0 or an arrow key, and
  `MoviePlayerControls::OnKeyPress` stops the movie for every key but s. `Window::DispatchEvent` sends the button to the view under the pointer.
- Measured for Blood: T542 passes, and it requires that X and the D-pad do not skip.
- Review 1 named only A, B and the left stick. The user decided "as in C++" on that basis, so spec and test now fix a difference that is not listed.
- Options: (a) skip on every button but 5, 6 and 8 (Guide, Start, right stick); (b) keep the three buttons and list the difference as D820.
- Recommended: (a). It is one condition, the two test inputs move to the skipping group, and Start, Guide and the right stick take their place.
  Amend T542, the design and the Movies section of `blood/AGENTS.md`. The effect is small, as A and B already skip.

### 2. `test`, low, accept: three correct behaviours have no test
Measured: these mutants pass all 21 movie tests. The random clips compared with C++ cover all three, so the code is right today.
- Sound in the setup chunks (`movie.blood`, `m.initial = move packet`): dropping its samples is not noticed. This is the most useful one to add, because
  `MVEPlayer.cpp` says that some movies buffer up to a second of sound in advance. Fix: a variant of `solo` with sound in its second chunk.
- A packet that states part of a further block and also holds that block (`bink_audio.blood`, the loop condition): decoding the block is not noticed.
  `count` states more than it holds, so the end of the data hides it. Fix: a packet of two blocks that states 1924 bytes.
- A last sound block without its padding to 32 bits. Fix: cut the zero bytes at the end of one packet.
- Reason to accept: no wrong behaviour, and each needs a new clip and a new C++ capture. Add them with the next change of the clips.

## Open points of the brief

- **Missing padding:** accepting it is right. C++ checks the position only before a block, and clips without padding gave equal samples. See finding 2.
- **Two fingers:** no test needed. `sdl.blood` always sends `TouchDown` with the one new finger, as the SDL 2 driver does in C++, so the condition is always
  true with the real host (read).
- **A stated size below one block:** C++ and Blood both give no samples and show the picture. The random clips draw such sizes. Accept without a test.
- **Touch is always accepted:** accept. C++ enables touch by default if there is a touch device. Only a player who sets `TouchInput=0` sees a difference.
  `blood/AGENTS.md` states it.

## Findings of review 1

| Finding | Status | Evidence |
|---|---|---|
| 1 sizes of sound packets | fixed | Measured: stated sizes above, below and between whole blocks, odd sizes, and 1 to 39 spare bytes give the samples of C++ |
| 2 wrapped motion | fixed | Measured: random vectors past both sides, both depths, pictures from 8 pixels wide. Read: the limit equals `max_block_offset`. Mutants that tighten either limit by one fail |
| 3 picture in the second chunk | fixed | Measured: one setup chunk with sound, 16 clips. The first picture equals that of a twin with two setup chunks in C++, all samples are equal. T549 checks the times |
| 4 variety of the clips | fixed | Measured: all 26 mutants of review 1 are caught |
| 5 controller and touch | fixed as specified | Measured: T542 and mutants. The specified buttons are not all of C++, see finding 1 |
| 6 no end marker | fixed | Measured: T549, and mutants for the missing end and for half a chunk header are caught |
| 7 first Bink picture | fixed | Measured: T551, and mutants of both black values are caught |
| 8 limit of pictures | fixed | Read: `manifest.txt` says that the limit itself is not tested |

## Checked and found correct

- **Against C++, measured:** 16 seeds (2000 to 2007 and 3100 to 3107) with 16 clips each. All pictures and all Interplay samples are equal, Bink samples
  differ by at most 1. The harness was the current `blood_vectors`, copied, with only its source path changed. With the committed clips it printed the
  committed `movies.txt`.
- **Damaged input, measured with `--guard`:** 24000 variants of 12 clips, among them all new playable ones, with 1 to 4 changed bytes or a cut end. No trap
  and no endless loop. After an error, `read` gives the end.
- **Mutants of the fixes, measured:** 18 of 24 are caught. Three survivors are in finding 2. One ignores the number of fingers, see above. Two loosen a
  motion limit by 7 pixels, which `under` and `over` (8 pixels) do not reach. Reading outside the buffer would trap there. Accept.
- **Fixtures, measured:** `make.py` run twice in a copy, with different hash seeds, gives the committed clips, manifest and benchmark inputs.
- **Documents, read:** D810 to D819 agree between the proposal, `blood/AGENTS.md` and the code, and `ws-08-movies.md` matches. The nine clips of D816
  are in `movies.txt`. Only the controller buttons of finding 1 are missing.

## Commands

| Command | Result |
|---|---|
| `blood check` | ok |
| `blood lint` | 4 advisories, in formats, host and image, none in movie |
| `blood test` | 488 of 488 passed (139 from the cache) |
| `blood test --guard` | 488 of 488 passed |
| `vectors_e2e.py` | 4 of 4 passed |
| `blood bench -k movie` | BIKi 0.356 s (168 fps), Interplay 0.237 s (253 fps) per 60 pictures |
| `openspec validate ws-08-movies --strict` | valid |
| `sha256sum -c tests.sha256` | all files match |

## Not checked

- No movie of a real game, sound card, window, controller or touch screen. The C++ side of finding 1 was only read.
- Mono Bink sound with nonzero values, as C++ is no safe reference (D811).
- The first run of the random clips broke a rule of the brief by mistake: my generator wrote Bink packets at odd offsets, which C++ rounds down, and the
  C++ copy crashed. Nothing in the repository was affected. The generator was corrected and the results above are from later runs.
