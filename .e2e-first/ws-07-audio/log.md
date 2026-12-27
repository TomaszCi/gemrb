planner: change ws-07-audio written and validated, waiting for ACK
user: ACK of the plan
tests: T300-T331 written; vectors from C++ confirm D100-D103, D110-D114; Blood tests fail with unbound names
implementation: begun inline by the orchestrator (sound, acm, wav, ogg.c, ring_buffer, settings, reverb, backend, openal; the last ones not yet compiled)
user: asked for subagents for the other phases; from here implementation coder, test coder and reviewer are subagents
user: T326 corrected to feed 500, occlusion of ambients added (R115, T332); test coder started
implementation: complete, 374/374 blood tests, check.sh green (coder report); review 1 started
C++: ctest 8/8, vectors_e2e OK. review 1: 13 findings; plan extended (D116, D117, T333-T336); test coder started
round 1 tests written: 7 fail for findings 1-5, 9, 11; checksums new; implementation coder started
review 1 fixes done, 39/39 audio, 378/378 workspace (coder report); review 2 started
review 2: 5 findings (2 medium test, 3 low); test coder started
round 2 tests written, only T336 fails; implementation coder started
round 2 fixes: T336 reproduced and fixed in shared format validation, D107/D115 synced, 378/378 Blood tests passed with and without guard. User capped review at two rounds.
final verification: unstable C++ stereo8 split hash traced to out-of-bounds read. T331 records D102 as undefined. blood/check.sh full passed including vectors, CTest, builds and traces. Awaiting user verification.
user requested archive: ws-07-audio archived as 2026-12-27-ws-07-audio, 16 requirements added.
