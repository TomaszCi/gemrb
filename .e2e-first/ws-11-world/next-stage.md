# What stage 13 needs

How a stage runs is in [migration/blood/stage.md](../../migration/blood/stage.md). This file has only what the next stage
needs, and each stage replaces it. The times of stage 12 are at the end of `log.md`.

## What stage 13 needs from stage 12

- `show_portals` (`compound_animation.blood`) has no caller yet. Stage 13 calls it where the area is drawn or updated.
- The weather, which uses `Particles`, belongs to stage 13.
- The rule about defects in the briefs: a plainly wrong result is corrected, gets a D number, a run of C++ as a known difference and a test. What is unsure is ported and listed for the user.
- Free numbers start at R326, T720 and D999. Search for them first.

## What other work needs from stage 12

- WS-12: `ImmuneToProjectile` never says yes in C++, as `RefreshEffects` empties the list (`Actor.cpp:2677`).
- WS-13: walking to a dead target of a spell takes the answer "needs no distance" (D996). A cast at a region or a door does nothing at its end (`Scriptable.cpp:1298`).
- WS-16: the palette of a `CellPart` does not count for pictures of 32 bits. A real pause needs `GlobalTimer::Freeze`, which Blood does not have.
- Open findings of `review-stage12-2.md`, also in [ws-11-world.md](../../migration/blood/ws-11-world.md#open-points): a projectile jumps ahead after a pause, a dialog or a fade (1), a nested animation ends the outer one (2), flames of speed 0 crawl (3), and missing tests for D994, D989 and D991 (5, 6).
- Open points for the user: 1 to 11 in `review-stage12-1-defects.md`, 12 to 14 in `review-stage12-2.md`.
