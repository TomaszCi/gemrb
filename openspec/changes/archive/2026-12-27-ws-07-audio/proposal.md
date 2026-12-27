# WS-07 audio of the Blood migration

## Why

The movies (WS-08), the world (WS-11) and the main loop (WS-16) need sounds, music and ambients. Blood needs the same samples and
the same choice of sounds as C++, a device to play them on, and a way to test this without a sound card.

## What Changes

- Fill `gemrb.audio`: decoders for ACM, WAVC, WAV and Ogg Vorbis, and loading a sound by its name through `Resources`.
- A service `AudioBackend` with two layers: `OpenAl` for the device, with positional sound and reverb, and `Null`.
- The volumes and presets of `AudioSettings`, the reverb of areas, playing of effects and speech, and occlusion.
- Playlists in MUS files, music that is read while it plays, and ambients with their schedule.
- The ring buffer with its 4 GoogleTests.
- Fixtures for the formats that `demo/` does not have, and test vectors of the C++ code.
- Document the known differences D100 to D117, and what replaces the C++ classes, in `blood/AGENTS.md`.

## Known differences from C++

Blood has the correct behaviour. The C++ code keeps the defect. All were found by reading the C++ code. T331 confirms those with
a defined result by a run; one that the run disproves is removed from this list.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D100 | a stereo Ogg file that is not positional ends after half of its samples, because frames are counted as samples | it is complete |
| D101 | a positional stereo WAV loses what is behind its last full 4096 bytes, and gets silence at its end | it is complete, without silence |
| D102 | splitting an 8-bit stereo WAV reads the right channel at offset +2 instead of +1, past the end of each full buffer. T331 records this undefined case without running the split | the samples are right |
| D103 | chunks behind the samples of a positional stereo WAV are played as noise | they are ignored |
| D104 | a WAV that is cut off gives an undefined number of samples | the samples that are there |
| D105 | a WAV that has neither 8 nor 16 bits is read as 8 bits, and sounds without channels or with more than 2 are undefined | they are refused |
| D106 | an ACM file with codes outside of its tables, or without rows, reads outside of memory or never ends | the sound ends there, or is refused |
| D107 | a sound can claim any length, memory is reserved for it, and an ACM that is cut off is continued with silence | more than 256 MiB of samples, ACM blocks of more than 1048576 values and rates below 1000 or above 384000 Hz are refused, and the sound ends with its data, or at the claimed length |
| D108 | a playlist with a negative count fills the memory, one with a count that is too high gets empty entries, only the first 4 bytes of the count are read, and names above 9 bytes are written behind their end | the list ends with the file, and names are cut |
| D109 | feeding the music resumes it while it is paused | it stays paused |
| D110 | an ambient whose first sound is missing never tries its other sounds, and one without pauses whose sound is empty makes the thread fail an assertion or spin | it tries the next one, after a second if it has no pauses |
| D111 | an ambient that plays its second sound plays the first one again before it, and so on | only the new sound is played |
| D112 | after a change of the ambient volume, the volume of the channel counts twice for sounds that play | it counts once |
| D113 | the random part of an interval is cut to 16 bits | it is complete |
| D114 | a pitch variance above 100 can give a pitch below 0, which OpenAL refuses | the lowest pitch is 1 % |
| D115 | the cache does not know for which use a stereo sound was split: one that was first played positional has only its left channel later, and the other way round it is not positional. The source of speech has the same defect | both uses work, except that a positional stereo speech line queued behind an unsplit line still plays only its left channel |
| D116 | a piece of music with another format than the one before it loses its first samples, because OpenAL refuses to queue both | it is complete |
| D117 | an ambient without pauses whose sound still plays when the next one is due waits another second, which is heard as a gap | it tries again after at most 50 ms, with the same next sound |

## Out of scope

- Any change of the C++ engine, and exports for the C++ engine.
- `SDLAudio`: OpenAL replaces it, as the plan says. Only its ring buffer is ported, because its tests are part of WS-07.
- The tasks of the main loop that run music and ambients, the configuration `AudioDriver`, and pausing on Android (WS-16).
- The choice of the playlist of an area, and the ambients of ARE files (WS-06, WS-11). The sound of movies (WS-08).
- `DAMPING`, `REVERB_LEVEL` and `VOLUME` in `reverb.2da`, which C++ does not read either.

## Decisions

The user confirmed the plan, and chose the devices, the threads and the place of the fixes:

- **Numbers:** requirements start at R100, scenarios at T300 and differences at D100. WS-06 is developed at the same time and continues at R66, T179 and D60.
  The gap avoids the renumbering that WS-05 needed after WS-04.
- **Bridge:** none, as for WS-03 and WS-05. This deviates from rule 4 of `migration/blood/README.md`.
- **Comparison with C++:** committed vectors, as before. The C++ program is changed in one batch, and built once per round.
- **Ogg Vorbis:** libvorbisfile through a small C file, because Blood has no decoder. The packages `audio` and `flac` do not help.
- **OpenAL:** bound directly. Its loopback device renders the samples for the tests, so they need no sound card.
- **Devices:** OpenAL and `Null`. `SDLAudio` is not ported, except for its ring buffer.
- **Threads:** `Music` and `Ambients` are values with a method `step(now)`, which returns when it wants to be called again. Tests call it with their own clock.
  `run` calls it in a task, with the value in a `Mutex`, because callers need answers such as `is_playing`. This replaces the `Channel` of the plan.
- **Occlusion of ambients:** the first plan had it only for effects. The user added it for ambients during the implementation (R115).
- **Review 1:** D116, D117, the wider D107, D110 and D115, and T333 to T336 come from it. They follow the decision that defects of C++ are fixed only in Blood.
- **Review 2:** rates below 1000 Hz are refused, because a small file with such a rate would block the music for minutes. No sound of the games has one.
- **Start of the occlusion:** a hidden sound is muffled with the next `update_occlusion`, not when it starts as in C++, because only the caller knows what is visible.
- **T326:** its first version expected a part of 250 samples after the pause. The user confirmed 500, as T325 and C++ have it.
- **C++ defects:** fixed only in Blood, as before.
- **Shared files:** the C++ vectors are in a file of their own and the notes in `blood/AGENTS.md` in a section of their own, so that this branch and WS-06 merge.
