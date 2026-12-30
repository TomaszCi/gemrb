# Review 2 of stage 12 (corrections D978 to D998), `ws-11-world`

Verdict: not clean. 11 of 15 wrong versions survived. D978 to D998 are all defects of C++, and most corrections are right and complete. D986 does not work for a real pause, D991 ends too much, and D993 slows down what should be at its goal at once.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. All C++ results come from reading or from the committed vectors: no C++ was built or run.
I ran only the wrong versions below. I did not repeat the full test run, `blood check`, `blood lint` or `blood/check.sh`.

## Findings

### 1. `impl`, medium: after a real pause, a dialog or a fade a projectile still jumps ahead (D986)

- `projectile.blood:227` to `231` moves `step_start` along only if `update_projectiles` is called while the world is frozen. The game does not call it then: `timer.blood` (`update_timer`) leaves it out in a dialog that freezes the scripts and in a fade without a shaking screen. The first update afterwards has a large `passed` and is not frozen, so `do_step` flies all of it.
- C++ is the same: a paused game only calls `GlobalTimer::Freeze` (`Interface.cpp:1911` to `1914`, `2486` to `2494`), and `GlobalTimer.cpp:157` to `172` leaves the projectiles out in a fade and in such a dialog. Then `Projectile.cpp:749` counts from the old time.
- What is corrected is the stop of the time, and a shaking screen while the game is frozen.
- The test "T625 a projectile goes on from where it stood still (D986)" calls `update_projectiles` in each tick of the pause, which the game does not do. So it hides this.
- Right: time without an update does not count. For example `update_timer` gives the projectiles a clock of their own, which grows by one tick for each call, as the time of the game does (`advance_time(1)`). The vectors that call `update_projectiles` with 200 ms between two updates then stay as they are; those with `timer:` may need a known difference. The test has to go through `update_timer`, with a gap, a dialog and a fade.
- `design.md` ("the time in which the game is frozen") and the rows of D986 in `proposal.md` and `blood/AGENTS.md` ("while the game is paused") claim more than the code does.

### 2. `impl`, low: an inner animation that has nothing more to show ends the whole outer one (D991)

- `compound_animation.blood`, `update_compound`: an inner one answers true if its entries are over or if it has none, and the caller then ends the outer one, also if other entries of it are still shown or come later.
- C++ `VEFObject.cpp:122` to `158` answers false for such an inner one, so the others go on. Only a part whose animation really ended ends all, which is open point 5 and stays. This difference is new and comes from the correction.
- Right: "nothing more is to come" removes only the outermost one. It needs a test: an outer VEF with a short inner one and an entry that comes later.
- For a single animation of an area the same rule is right. C++ never draws it after its end and never removes it.

### 3. `impl`, low: flames of a projectile without a speed crawl (D993)

- `explosion.blood:385`: `max(speed - draw, 1)` makes 1 of the speed 0. Speed 0 means "at the goal at once" (`projectile.blood`, `fly_to`; `Projectile.cpp:809`), and speed 1 is 132 ms for each pixel. In C++ such a flame has 0, or about 65530, which is as good as at once.
- The test takes the speeds 1, 3, 7 and 20, and its helper `raise_speeds` leaves 0 out.
- Right: 0 stays 0, and the draw stays. No PRO file that GemRB brings has speed 0 and `APF_FILL`, so only other files show it.

### 4. `doc`, low: sentences of `design.md` and `spec.md` that the corrections made wrong

- `design.md:1684`: "the level of a wild mage is asked for again ... 3: kept, one more draw". Since D994 there is one roll. The note "For T619 (stage 12)" (about line 1593) still says "Stage 12 follows this, or gives it a D number": it has one now, D994.
- `design.md:1916` to `1918`, the rules for wrong versions: rule 9 "Failing IDS needs the touch" is the behavior before D983, and rule 18 "The count is asked before it is lowered" the one before D978.
- `spec.md`, R324: animations "end when they do" in C++, and T718 "ends ... are those of C++". D991 and D998 say otherwise. A reference to the differences is enough.
- The rows D960 to D998 are the same in `blood/AGENTS.md` and `proposal.md`, and apart from D986 they say what the code does. No `shortcut:` names stage 12.

### 5. `test`, medium: most of D994 has no test (w1 to w7)

- "T625 a wild mage has one level for each cast (D994)" checks one cast, a cast that `can_cast` refuses, a cast that is over already, and the second roll of a surge. All seven other places can be taken away and no test fails:
  - `scripting.blood`, `release_action`: a cast that is cut off, for example by `clear_actions`, must not leave its roll.
  - `rest.blood`, both `end_wild_roll`: two healing spells of a wild mage in one rest have one roll each. The spells must be wizard spells, as only these ask for it.
  - `casting.blood`, `start_directly` and `end_directly`: a direct cast between `cast_spell` and `finish_cast` of another one has its own level, and the projectile of the outer one has the level of the outer cast.
  - `casting.blood`: a cast that a surge ends, and one whose spell is not in the book. A caller that ends the action hides this, as `release_action` ends the roll too, but the scripts that do so come only with WS-13.
- Right: one Blood test with these cases, which asks for the level afterwards and counts the draws, as the existing one does.

### 6. `test`, low: the eyes and the end of single animations have no test (o1, v1)

- `overlays.blood`, `turn_eyes`: if only the first picture turns, nothing fails. Needs an actor whose old picture of the eyes fades out beside a new one, with another number of eyes.
- `compound_animation.blood`, `update_compound`: if a single animation is kept after its time, nothing fails, as the helper `keep_like_cpp` of `compound_animation_tests.blood` adds an entry without an end to each single one, so the vectors cannot show it. Needs a Blood test without that helper: a looping animation with a duration is gone from `cells` after it.

## The choices of the implementation

| Choice | Judgement |
|---|---|
| D994: the roll also ends in `release_action` | right. An action that is cut off never reaches the end of the cast. C++ has no such place (`Scriptable.cpp:494`), but keeps the roll for the next cast, which is the defect. No test: finding 5 |
| D994: and after each healing spell of a rest | right, each is a cast of its own. No test: finding 5 |
| D994: a direct cast inside of another one has its own roll and gives the outer one back | right, the level of the outer cast must not change. No test: finding 5 |
| D986: `Projectile.last_update` | right for what it does, but not enough: finding 1. The tests catch a wrong field and children that are left out |
| D989: the seven eyes turn all pictures with that name | right. `FindOverlay` of C++ turns one (`Actor.cpp:1128` to `1135`), and there is only one there. Now a fading one can stand beside it. No test: finding 6 |
| D991: "nothing more is to come" also for single animations | right. For inner ones it is not: finding 2. Neither has a test: findings 2 and 6 |
| D997: the size is corrected in `explosion.blood`, `normalize` replaces only 0 | right. The size is used only there, before tiled and random fragments |
| D996: missiles that follow each other look up the place at their own launch | right. All are launched in the first update after the cast, so at most one tick later. The vectors catch another target |

## Wrong versions

One list of 15, run once with `blood/e2e/mutants.py`. None repeats one of round 1. 4 were caught, 11 survived, and none of these is equivalent.

| Name | Wrong version | Result |
|---|---|---|
| w1 | scripting: an action that ends keeps the roll of a wild mage | survived, needs a test |
| w2 | rest: a rest: one roll for all spells that heal all | survived, needs a test |
| w3 | rest: a rest: one roll for all other healing spells | survived, needs a test |
| w4 | casting: a direct cast has the roll of the cast around it | survived, needs a test |
| w5 | casting: a direct cast takes the roll of the cast around it away | survived, needs a test |
| w6 | casting: a cast that a surge ends leaves its roll | survived, needs a line in the test of D994 |
| w7 | casting: a cast without its spell in the book leaves the roll | survived, needs a line in the test of D994 |
| t1 | projectile: the first tick of a stop takes the whole flight away | caught |
| t2 | projectile: the flames of an explosion jump ahead after a stop | caught |
| m1 | projectile: the missiles after the first follow the target | caught |
| f1 | explosion: flames of a projectile without a speed have none | survived, proves finding 3 |
| o1 | overlays: only the first picture of the eyes turns | survived, needs a test |
| v1 | compound_animation: a single animation stays when its time is over | survived, needs a test |
| v2 | compound_animation: a file inside of another one that is over does not end the whole | survived, proves finding 2 |
| v3 | compound_animation: a file inside of another one is at the corner | caught |

## New open points for the user

12. A cone whose last degree is exactly 360 misses those who stand exactly on that edge, as the angle is taken modulo 360, while its other edges count (`Projectile.cpp:1136`). Ported as it is.
13. The second and later missiles of a spell cast at a place get the target 0 and expire at once (`Projectile.cpp:191`, `854` to `857`), so a magic missile at a place is one missile. Ported as it is.
14. A single animation with a duration never shows its end phase, as its entry is over first (`VEFObject.cpp:32`, `129`). Ported as it is.

None of the 11 open points of `review-stage12-1-defects.md` is plainly wrong. All of D978 to D998 are.

## Rules that round 1 did not check

- D983 agrees with the code before commit 9e4c8370a: the wrong kind is never hit, the right kind needs the roll. D987: `SetPalette` copies 12 colors, so the starts 4, 16 and so on are right. D992 and D994 are right, apart from the open point 12.
- A spark that a projectile adds while it is drawn: C++ updates it in the same picture only if it stands behind the next one in the list (`Map.cpp:1101`), Blood always one picture later. That is at most one picture, not plainly wrong, and a note for WS-16.
- `SetDrawingStencilForScriptedAnimation`: `DrawMap` gives the height 0 (`Map.cpp:1088`), so `IE_VVC_HEIGHT` changes nothing, and `scripted_item` leaves it out rightly. Box and place are the same.
- The sound of an animation that ends stops: `begin_picture` calls `stop_sounds`, also for inner ones, as the destructor of C++ does.
- `update_projectiles`: one that is added in front does not move in the same tick, one behind does, as with the list of C++. One that goes meanwhile skips nobody.
- Files that are cut off: a VVC gives an animation without a phase, which ends at once, and a BAM gives none, which ends the whole. Both end without an error of the program and are logged. C++ goes on with the fields that it could read of such a VVC.

## Not checked

- Palettes and tints pixel by pixel (WS-16).
- C++ itself: no small case was run for a finding, and the findings 1 to 3 have no test that shows them, except through the wrong versions.
- How the clock of finding 1 changes the committed lines with `timer:`.

## Outcome

The user decided on 2026-12-30 that only high findings are corrected. There is none, so no code and no test changed after this review.

- Findings 1, 2, 3, 5 and 6 stay open, with the 11 wrong versions that survived. Findings 2 and 3 come from the corrections D991 and D993, C++ does not have them.
- Finding 4 is corrected in `design.md` and `spec.md`. The rows of D986, D991 and D993 name what is still open.
- Sketch for finding 1, checked against C++ but not built: `update_timer` hands the time since the last tick to `update_projectiles`, and what passed beyond that for a projectile (`last_update`) moves its `step_start` along. A real pause also needs `GlobalTimer::Freeze` (`GlobalTimer.cpp:18`), which Blood does not have.

## Found by reading after round 2, not corrected

C++ defects that are ported as they are. None has a run or a test yet.

- 15: an overlay with a picture of its own (Enhanced Editions) stays if its effect ends before the stat changes, as hiding looks for the name again and finds the usual one (`Actor.cpp:1289`, `RemoveVVCells`; `overlays.blood`, `hide_overlay`).
- 16: the projectile of an attack starts only if the animation shows exactly the ninth frame. `NextFrame` skips frames after a delay, and then the attack has no hit (`Actor.cpp`, `UpdateActorState`; `stance.blood`, `launch_attack`).
- 17: on a rest, a healing spell whose cast fails because a sorcerer has no slot left counts as healing (`Game.cpp:2185`; `rest.blood`, `cast_on_rest`).
