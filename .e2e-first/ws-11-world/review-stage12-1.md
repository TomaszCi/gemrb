# Review 1 of stage 12 (projectiles, explosions, casting, item use, particles, overlays), `ws-11-world`

Verdict: not clean. The port follows C++ closely, and one wrong version of 40 survived. But it copies ten defects of C++, four of which a player can notice.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. All C++ results come from reading or from the committed vectors: no C++ was built, and no small case was run for a finding.
I did not repeat the full test run, `blood check`, `blood lint` or `blood/check.sh`.

The rule that a defect of C++ is fixed and not copied came during this review. The findings 1 to 10 are such defects: the port does what C++ does, so the committed vectors agree with it. A correction needs a D number and a known difference in the tests that cover the line. `review-stage12-1-defects.md` of the orchestrator, which I read only after I had written my findings, proposes D978 to D994. The number behind a title below is the one from there. New here are the findings 7 and 11 to 14. Finding 10 stands there as perhaps intended.
Three known ones are left out, as the orchestrator checks them: the count of `PAF_AFFECT_ONE`, the second fetch of the projectile after a surge with another target, and the touch roll for a target of the wrong kind.

## Findings

### 1. `impl`, medium: a projectile jumps ahead after a pause or a stop of the time (D986)

- `projectile.blood:564`: the steps are `now - step_start`, and `step_start` stays behind while `update_projectile` returns early. `design.md` says "so the projectile catches up afterwards. That is C++".
- C++ `Projectile.cpp:1315` to `1323` returns before `DoStep` while the game is frozen or the time stands still, and `Projectile.cpp:749` then counts from the old `timeStartStep` with the clock of the computer.
- At speed 20 a pixel takes 6 ms, so a pause of 3 seconds moves a fireball 500 pixels in the first tick after it. Usually it is at its target at once.
- Right: the time that it did not move does not count, for example by moving `step_start` along while it is held. `projectiles in stopped time in bg2` (T712) changes with it.

### 2. `impl`, medium: the duration and the bonus for saving throws grow with each projectile of one cast (D982)

- `spells.blood:355` and `356` change the effects, and line 365 writes them back into the spell. `casting.blood:529` says "a second question changes them once more, as in C++".
- C++ `Spell.cpp:178`, `181` and `258` change `Effect& fx = features->at(i)` in place, and `CreateProjectile` (`Scriptable/Scriptable.cpp:797`) asks the same copy of the spell for each projectile.
- With several castings of a surge, or the doubled spells of PST, the second projectile has the modifier of the duration twice and the bonus of the focus twice, the third three times. A second fetch in `ModifyProjectile` does the same for one projectile. Durations that the file sets again each time (`SF_SIMPLIFIED_DURATION`, `spldurat.2da`) are not affected.
- Right: each fetch starts from the values of the spell.

### 3. `impl`, medium: the wild surge that changes the saving throw does nothing (D981)

- `casting.blood:688`: "only the next projectile of this cast has it". The change comes after the projectile got its effects.
- C++ `Scriptable/Scriptable.cpp:765` to `770` changes the features of the spell, but `pro` has its own copy of them already, and only a surge with another projectile fetches it again. One surge sets one of these fields, so the saving throw is never the one of the table.
- `wild surges in bg2` shows it: the row `6.-20` casts with `surge 0/0/0/-20/0/0`, and the projectile has `save 1+0`.
- Right: change the features before the projectile is made. The vectors of T715 with the rows `6.*` become a known difference.

### 4. `impl`, medium: the surge with a random target hits the old target (D980)

- `casting.blood:675`: "the projectile itself flies to the old target. That is C++."
- C++ `Scriptable/Scriptable.cpp:740` changes only `objects.LastSpellTarget`, and line 857 launches at `tgt`, the number from before. The comment in `ModifyProjectile` wants the opposite: "change the payload or this was all in vain". At a place the new one counts, as `LastTargetPos` is read again.
- Right: the projectile flies to the chosen actor, who already gets the trigger. This is close to the known second fetch, but it is a line of its own.

### 5. `impl`, low: the parts of a composite animation are at the corner of the area, with a wrong length (D990, D991)

- `compound_animation.blood:179` and `180`, and `push_parts`, which gives the parts neither the place of the whole nor their offset. `design.md` calls both C++.
- C++ `VEFObject.cpp:116` calls `CreateCell(name, entry.length, entry.start)`, but its parameters are `start, end` (line 71). The length is negative and wraps. Line 75 also multiplies it by the ticks of a second, although both numbers are ticks already, as in the other callers (`Projectile.cpp:1533`).
- C++ `VEFObject.cpp:160` to `176` draws each part at its own `Pos`, which nobody sets. `CreateVisualEffectCore` (`GameScript/GSUtils.cpp:972`) sets only the place of the whole, and `entry.offset` is read and never used.
- Right: end minus start in ticks, and each part at the place of the whole plus its offset. Whether a file that is over should then vanish belongs to the same correction: today nothing removes it once the time of all entries is over.

### 6. `impl`, low: one random fragment moves the explosion (D984)

- `explosion.blood:113` and `114`. C++ `Projectile.cpp:1773` gives `Pos` by reference to `SpawnFragment`, whose lines 1469 and 1470 add the random offset to it. `SpawnFragments` (line 1476) gives a copy.
- An explosion that comes several times wanders, and its next targets are those around the new place.
- Right: only the fragment moves.

### 7. `impl`, low: each blended projectile is drawn with the blend mode of two flags

- `projectile_drawing.blood:15` and `113`: "PTF_TRANS_BLEND, of which one bit is enough".
- C++ `Projectile.cpp:1994` tests `flags & PTF_TRANS_BLEND`, which are the two bits together. `Projectile.h:177` to `180` gives each combination a function of its own. As `SDL20Video.cpp:602` asks for `SRC` first, the modes for one bit are never used. All flames of an explosion have `PTF_TRANS`.
- Right: `SRC` only with both bits, and the other two only with one. WS-16 draws it, but the flags are decided here.

### 8. `impl`, low: a lightning whose caster is gone hits only neutrals (D985)

- `projectile.blood:881` and `882`. C++ `Projectile.cpp:965`: without an extension neither `GA_NO_ALLY` nor `GA_NO_ENEMY` is set, so turning them around sets both.
- It needs `PEF_CONTINUE` without an area and a caster who left the area while it flies. With an area and no wish for a side, C++ returns before (line 935), so the caster does not matter there.
- Right: without a wish for a side everybody can be hit.

### 9. `impl`, low: slow projectiles that fill an area get the highest speed (D993)

- `explosion.blood:380` with a `u16`. C++ `Projectile.cpp:1621`: `pro->Speed -= RAND(0, 7)` wraps for a speed below 7, for example 3 - 5 = 65534.
- Right: at least 1. Only files with such a speed show it.

### 10. `impl`, low: spells at the dead do not get the projectile that does not follow

- `casting.blood:467`: "C++ compares the distance with a wrong number".
- `Spell::GetCastingDistance` answers 0x7fffffff for `TARGET_DEAD` (`Spell.cpp:351`), but `GetSpellDistance` asks for more than 0xff000000 (`GameScript/GSUtils.cpp:2050`), so the comparison with 0x7fffffff in `CastSpellEnd` is never true. The comment there names 0x7fffffff as the value for this.
- Right: such a projectile is `.Unfollowed`. WS-13 needs the same correction for the distance itself.

### 11. `impl`, low: a PRO file with a negative tile hangs the game

- `explosion.blood:248` to `259` and `blood/formats/projectile.blood:150`, which replaces only 0 by 64. C++ `Projectile.cpp:1480` does the same.
- With `APF_TILED` and a tile of -64, both loops go down until 32 bits wrap, one inside of the other. `x * x + y * y` wraps too, so fragments are launched all the way.
- Right: `<= 0` gives 64. Read only, I did not run it.

### 12. `test`, low: no test has a file and a table that both name the pictures of an explosion

- Wrong version `p2` survived: `projectile_server.blood:86` may keep the spread of the file, and T713 stays green. C++ `ProjectileServer.cpp:155` lets the row of `areapro.2da` win.
- Correction: a PRO file with a kind of explosion and a spread of its own, with another name than the row. The center, the second spread and both sounds go the same way.

### 13. `spec`, low: `design.md` says that the pulse on a hit and the light are in no vector

- `design.md:1746` names the colors of `PEF_RGB` and the light of `set_up` under "Not in any vector". Slice 4 added both to `drawn projectiles in bg2` (`blood/e2e/WorldVectorsProjectiles.h:1524` and `1556`, checked by `projectile_drawing_tests.blood`).
- Correction: take the two out of that sentence.

### 14. `spec`, low: numbers that are out of date

- `tasks.md`, 2.12.10 asks for "the differences D960 to D975" in `blood/AGENTS.md`. There are D960 to D977.
- `design.md` calls the findings 1 to 6 and 10 "That is C++". These sentences have to change together with the code.

## Odd behavior, perhaps intended

Ported as it is in C++. I cannot tell whether it is meant.

- `CanCast` (`Scriptable/Scriptable.cpp:1146`): a spell of another kind than wizard, priest or innate always fails, as its chance is 1000.
- A spell whose casting time is 0 keeps its caster invisible, also a hostile one, and nobody recognizes it (`Scriptable/Scriptable.cpp:1291` and `1334` ask for a duration above 0).
- A region as target of `CastSpell` gives only its place, and `CastSpellEnd` then casts nothing, although the comment says "use its position". `DirectlyCastSpell` with a region is lost without a word.
- `ApplyEffectQueue` asks for the immunity again for the effects that do not go to the target, so a counter can go down twice for one hit (`Interface.cpp:3716`).
- An overlay that is fading out still counts as there (`Scriptable/Actor.cpp:1326`, D989 there), so a shield that comes back in this moment has no picture.
- `pcf_entangle` (`Scriptable/Actor.cpp:1353`) lacks the `return` of the other overlays. If the first refresh finds the stat set before and after, the picture ends at once (D988 there).
- Sparks vanish if two updates are less than 33 ms apart (`Particles.cpp:246`), as "nothing drawn" also means "remove it" (`Map.cpp:1101`).
- An item used at a place keeps `PSF_FLYING`, one used at an actor loses it (`Scriptable/Actor.cpp:9927`), so the heights differ. A failed magic device pollutes the aura also with `UI_NOAURA`.

## Questions of the brief

- **The generator that crashed with an animation next to an actor:** a defect of C++, not of the setup, as far as reading shows. `Map.cpp:1088` asks for the walls with `GetSingleObject()`, which is null for an animation made of others, and `Map.cpp:1394` uses it at once. The actor does not matter. D967 covers it. I did not reproduce the crash.
- **An animation that contains itself:** ends in Blood by the names around it (D967).
- **Immunity by projectile number:** `RefreshEffects` empties the list (`Scriptable/Actor.cpp:2677`), so C++ never says yes. It is left to WS-12 with this reason. The other question, by the effect, is ported.
- **A cone and its caster:** C++ leaves him out in `InCone`, and so does the port.
- **Conversions:** `to_*()` of whole numbers keeps the low bits and that of floats stops at the limits (`language.md`), so the light, the places and a header of -1 do not trap.
- **More than 16 cycles (D974), D964, D965, D968, D969, D972, D973, D976 and D977:** the C++ lines say what the table says.

## Compared with C++ by reading, without a finding

- Launch, order in the list, `Setup`, the pictures with their mirrors, trails, `FailedIDS`, the walls and corners, cones, lines and who was hit lately, `GetNextExplosionState`, children with their draws and followers.
- The order and the counters of `check_type`, `ApplyEffectQueue`, effects without a target.
- `CanCast`, concentration, spellcraft, `SpellCast`, `CheckWildSurge` and its codes, both ends of a cast, the last trigger, projectile 108, use of items, `CastOnRest`.
- `Particles`, `Sparkle`, `FadeSparkle`, portals, overlays, seven eyes, `GetTrap`, the frame of an attack, the sound of a cast.

## The table "What earlier stages left"

Every row is done or names who takes it. `grep "stage 12" blood` finds no open comment, and no `shortcut:` names stage 12.

## Wrong versions

40 ran, one at a time, with `blood/e2e/mutants.py`: 38 caught, 1 survived, 1 equivalent. The first 2 took 73 s, the other 38 took 13 min 41 s, both with the clean run before them. The runner needed no repair.
`p5` is equivalent: `aim` runs in the same tick before it and makes the projectile `.Expired` already. `p7` survived the file that my list named, and was caught in one more run with `projectile_drawing_tests.blood`.

| Name | Wrong version | Result |
|---|---|---|
| p1 | projectile_server: a number above the highest has no file | caught |
| p2 | projectile_server: the file wins over the table of explosions | **survived** |
| p3 | projectile: each missile of a row bends the same way | caught |
| p4 | projectile: projectiles fly twice as fast | caught |
| p5 | projectile: a projectile whose target is gone ends its travel | equivalent |
| p6 | projectile: the next missile has its own speed | caught |
| p7 | projectile: random pictures begin at the first frame | caught by `projectile_drawing_tests`, not by `projectile_tests` |
| p8 | effects: own spells are resisted | caught |
| p9 | stance: short attacks launch one frame early | caught |
| p10 | projectile: both kinds of IDS are joined the wrong way | caught |
| e1 | explosion: targets are counted by level without the flag | caught |
| e2 | explosion: no dice without PAF_AFFECT_ONE | caught |
| e3 | explosion: a count of 1 hits one target | caught |
| e4 | explosion: a cone hits its caster | caught |
| e5 | projectile: a wall waits a tick more | caught |
| e6 | explosion: the own effects go with each target | caught |
| e7 | explosion: later flames fly outward, too | caught |
| e8 | explosion: the draw for the speed is 0 to 6 | caught |
| e9 | area_loader: a trap has the number of the file | caught |
| e10 | explosion: a random fragment leaves the explosion where it is | caught |
| e11 | projectile: a neutral caster has the enemies of others | caught |
| c1 | casting: dead magic stops high level abilities | caught |
| c2 | casting: a roll of exactly the failure works | caught |
| c3 | casting: concentration rolls without an enemy | caught |
| c4 | casting: a refused cast leaves the aura clean | caught |
| c5 | casting: no surge at 5 | caught |
| c6 | casting: a chaos shield loses 2 | caught |
| c7 | casting: a nested surge adds the level again | caught |
| c8 | casting: a second wall is not dropped | caught |
| c9 | casting: a spell on oneself ends the invisibility | caught |
| c10 | spells: bonuses do not add up over the projectiles of a cast | caught |
| c11 | casting: a surge can choose the caster at random | caught |
| c12 | rest: a rest casts the weakest healing first | caught |
| i1 | item_use: a device that fails keeps its charge | caught |
| d1 | particles: sparks move in each picture | caught |
| d2 | overlays: an overlay stays without its bit | caught |
| d3 | projectile_drawing: a popping projectile ends forwards | caught |
| d4 | explosion: a trap waits for one more frame | caught |
| d5 | draw_list: sparks move while the time stands | caught |
| d6 | compound_animation: the next picture of a portal comes later | caught |

## Rules not checked

- Palettes and tints pixel by pixel, and what blending does with them (WS-16).
- Whether a spark that a projectile adds while it is drawn should be updated in the same picture. C++ can do it if the spark comes behind the current one (`Map.cpp:1101`), `begin_picture` does it one picture later.
- `SetDrawingStencilForScriptedAnimation` with its height, and the end of the sound of an animation of an area, only against the calls and not case by case.
- Lists that change while they are walked: read in `update_projectiles`, no wrong version for it.
- D983, D987, D992 and D994 of the orchestrator: I did not check them. For cones I had called the code equal to C++, which does not contradict D992.
- Files that are cut off in the middle, for BAM and VVC inside of a VEF.
