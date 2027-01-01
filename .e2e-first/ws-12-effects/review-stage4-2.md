# Review 2 of stage 4, `ws-12-effects`: the corrections of round 1

State: `git diff f77e89985..a80b16f7f`, and the code that it touches, read against the C++ code. Everything comes from reading. Nothing was built, and no test and no wrong version was run.
Paths as in review 1: Blood files without a folder are below `blood/fx/`, tests below `blood/world/`, `FX` is `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`.
The names `k01` to `k15` are the wrong versions in `mutants-stage4-2.txt`.

One finding is high, one is medium, three are low.

## Findings

### 1. `impl` and `test`, high: an image that an effect with an inner effect makes copies itself without end (D1094)

- `world/death.blood:287`, `copy_actor`: the filter leaves out entries of the opcode `ProjectImage` only. Line 288 then sets `is_working` of all others to false, and line 291 refreshes the copy.
- `ApplyEffect`, `ApplyEffectCurse` and `ApplyEffectRepeat` hold their own entry while the inner effect works (`basics.blood:80`, 105, 130). `project_image` ends only the inner effect, which is in no list (`copies.blood:23`).
- Case: an `ApplyEffect` with the timing 3 or 4, whose EFF file has `ProjectImage`. Its time comes. The image gets the entry of `ApplyEffect`, no longer marked as working, and its refresh applies it: an image of the image, and so on.
- Result: a recursion without a limit, so the program ends. The same with a delayed curse, and with a repetition from its second time on, as the copy is made in the same tick and is due too.
- Without a delay `ApplyEffect` is safe, as it is not in the list at its first application. A contingency that ends is safe, as it ends its entry first.
- C++ has no end there either (`Actor.cpp:10760`). But D1094 and `spec.md` (T813) say "made once", and this is the nested case of the correction.
- **How likely:** no file of the repository does it, and the repository cannot show whether a file of a game or a mod does. It is high because the program ends, not because it is common. If that is not enough for a correction in this stage, the sentence below is for the table.
- Round 1 named it twice without following it: "whether a list can be copied while an entry works" and the rule `is_working = false`.
- Smallest correction: the copy does not get the entry that works, so `!one.is_working` goes into the filter, and line 288 is not needed then. Before that, check that no non-ending contingency (fire shield) makes an image inside of its cast, as the image would lose the shield. Test: T813 with a delayed `ApplyEffect` and an EFF file with `ProjectImage`.
- What this leaves: a *second* `ApplyEffect` of this kind that still waits goes to the image, which makes one image more, as in finding 3 of round 1. That has an end.
- For the table: "An image that is made by the inner effect of a delayed ApplyEffect, of a curse or of a repetition gets this effect too, and copies itself without end, as in C++."

### 2. `spec` and `test`, medium: a bonus to critical hits goes to the blow after the one it belongs to (D1180)

- `stats.blood:745` asks for the hand in use, and only in a refresh. `perform_attack` chooses the hand (`world/attack.blood:305`) and `swing` reads the stat at once (352), without a refresh between them. C++ does the same (`Actor.cpp:7456` to 7465, and 7558).
- Case: a dagger in the right hand, a sword in the left, a bonus of 3 for daggers, two attacks each round in BG2. The dagger has the bonus. For the second blow the hand changes, but the stat is still that of the dagger, so the sword gets the 3.
- With the bonus for the sword instead, it is 0 in both blows: the sword never has it. With three attacks each round, the third blow, with the dagger, has the bonus of the sword.
- Before D1180 such a bonus ended for good, so this is no loss. But the row D1180 and `spec.md` say that it "works again with its weapon", and with two weapons that is not so.
- T805 (D1180) sets `used_left_hand` by hand and then refreshes, so it does not see it. The caller of the game, `perform_attack`, is not in this test.
- `perform_attack` itself has no caller outside of the tests yet, so no player can meet it before WS-13.
- Smallest correction: an open point and a more exact text of D1180. A real one: `swing` asks for these effects with the weapon of the blow.
- For the table: "With two weapons a bonus to critical hits for a kind of weapon is that of the hand of the blow before, as the stat comes from the last refresh (`Actor.cpp:7456`, 7558), so a bonus for the left weapon never counts with two attacks."

### 3. `test`, low: two of the places where a projectile takes over its end have no test

- `world/projectile.blood:737`, `apply_default`, and 772, `payload`. Both T824 tests go through `hit_area` and `hit_line`, and have no spell for a hit and no PEF_DEFSPELL.
- Case: a projectile whose spell for a hit has RemoveProjectile with its own number. C++ empties the effects (`Projectile.cpp:2093`), so its own effects do nothing (481). Without line 772 they would work, as `effects` was taken out before.
- The code is right in both places. `k03` and `k04` will probably survive.
- For the table: "No test has a projectile that is removed by its spell for a hit, or by the spell with its own name."

### 4. `impl`, low: the call of `take_end` in `update_children` does nothing

- `world/explosion.blood:106`. Children have no effects, no spells and no target (`spawn_child`), so nothing in their step reaches `end_projectiles`. Nothing else applies effects between the start of the step of their parent and this call.
- No wrong result. It reads as if children could end their parent, and no test can notice if it goes.
- For the table: "`update_children` takes over an end that no child can cause, so the call can go."

### 5. `impl` and `spec`, low: a cutscene without the action StartCutScene would have no end

- `area.blood:231` to 233: the mode is set first, and the action is only added if `named_action` finds it. Details are under "The open question" below.
- Case: a game or a mod with CutScene2 whose `action.ids` and `gemact.ids` do not have the name. `SCREEN_CUTSCENE` stays, `may_run_scripts` (`world/scripting.blood:230`) lets no script run, and nothing ends the mode. C++ runs the script without the name.
- It is low, as no such game is known. If one existed it would be high.
- Smallest correction: set the mode only together with the action, and write the missing name to the log.
- For the table: "CutScene2 sets the cutscene mode also if the game has no action StartCutScene, and then nothing ends it. No such game is known."

## The open question: a game whose `action.ids` has no `StartCutScene`

**No such game is known, and the repository cannot rule one out.**

What the repository shows:
- `CutScene2` (0x12a) is only in `effects.ids` of bg1, bg2, bgee and bg2ee in `gemrb/unhardcoded`. Those of how, iwd, iwd2 and pst do not have it, so only these four games can reach the code.
- `demo/override/action.ids` and `gemrb/tests/resources/projectiles/ticks/action.ids` have `120 StartCutScene(S:CutScene*)`. T826 runs with the second one.
- `gemrb/tests/minimal/data/action.ids` is empty, and `gemrb/tests/resources/state/orders/action.ids` has only the eleven actions of its tests. Both are made for tests and are no games.
- `gemact.ids` of GemRB (bg1, bg2ee, bgee, shared) does not have the name. So it has to come from `action.ids` of the game.
- C++ connects scripts to the function by the name "startcutscene" (`GameScript.cpp:1038`). In a game without it no script could start a cutscene in C++ either.

What it cannot show: `action.ids` of bg1, bg2, bgee and bg2ee. They belong to the game data, and no copy is here. One look into the four files settles it.

## The corrections of round 1

| Correction | Verdict |
|---|---|
| `take_end` in `hit_area` | right. The copy for the first target is made before, the later ones get nothing. The state after that gives the sound of the area, and `BurningDown` after the last explosion, as in C++ |
| `take_end` in `hit_line` | right. C++ goes on, but `CheckImmunity` of an empty list is 0, so nobody else is hit. At the end of its way the projectile does not come to `payload`, as its state is not `Travelling` any more |
| `take_end` in `apply_default` and `payload` | right, see finding 3. `payload` is followed by `.Hit` in both engines, so the projectile goes away in its usual way |
| an effect of the others list in `payload` that ends the projectile | the own effects still work, as in C++, where both lists are made first (`Projectile.cpp:495`) |
| `show_stand_in` after an end | keeps the end, as the new stand-in takes over the state `Expired` |
| the area or the caster is gone | `take_end` and `show_stand_in` do nothing, and `update_in_list` drops the projectile. Without the caster `apply_default` returns before both. No path writes to another projectile: real numbers begin with 1, and children have 0 |
| `play_voice` | did not change for its only caller, `speak`, which asks for the sound set before. Names, channel, place and circle are the same as before |
| `say_over_head` | right for all four cases: no sound set, the set `main` without the file, a folder, and no text. The number 0 is the line 0 |
| `critical_bonus` | right for permanent and limited effects: it ends with its time, its thing or a dispel, as one that fits. It is saved like one that fits. For two weapons see finding 2 |
| `slow_poison` | right for each kind. The frequency 0 counts as 1. Twice gives 64, and the kind 4 becomes 5 and then 8 times less often. It cannot wrap |
| `copy_actor` | right for a `ProjectImage` that stands in the list itself, and for a game without the opcode. Nested see finding 1 |
| `change_variable` | right, also for an empty first part, which gives `RETURN_TO_LONELYWOOD` for the game |
| the texts of D1073, D1086, D1091, D1093, D1176 and the open points 122, 137, 138 | agree with the code. D1094 and D1180 see findings 1 and 2 |

## Rules that round 1 did not try

Compared with C++ here, and right: the name with seven letters and an F, the chance of 25, SPCL9 and the level of the thief, WingBuffet, the jump, the time stop, the halves of a shaking, the saved places, the kinds of a float text, the halves of Mislead and Simulacrum, the static charge with its last charge, its delay and its level, and the levels that a short rest gives back.

With a wrong version now: `k11` (the order of a jump), `k12` (the seven letters), `k13` (the time stop), `k14` (the saved places), `k15` (the amount of a poison per round).

Still without a version:

- D1074, D1080, D1083, D1087, D1176, D1179, and the draws of a wish with one row
- the chance of 25 and SPCL9 of a trap, and the level of the thief
- the last charge, the delay and the level of a static charge
- "the last one counts" of `nearest_who`, the half second of a trigger, the hours of a day, the last hitter who is the owner
- the levels of a short rest, the halves of Mislead and Simulacrum, the projected image that goes when its master is disturbed, and the marker of an image whose master is dead
- notes, Farsee, tracks in IWD2, the lists and kinds of RemoveProjectile, the number of a hit, AlterAnimation
- WingBuffet, the 20 pixels and the color of a jump, weather, the halves of a shaking, the kinds of a float text
- `is_working = false` in the copy of a list: finding 1 is about this line
- T818, songs, stats by number, skins and eyes

## Unsure, not followed to the end

- Whether a file of a game or of a mod has an `ApplyEffect`, a curse or a repetition with `ProjectImage` inside (finding 1).
- Whether a spell of a fire shield can make an image inside of its own cast. Most spells come with a projectile, so later. It matters for the correction of finding 1.
- An effect of a projectile that changes the area of the party during the step: whether the old area can leave the memory before the step ends was not followed. `take_end` itself is safe then.

## Wrong versions

`mutants-stage4-2.txt` has 15 versions, 10 for the corrections and 5 for rules that were not tried. `problems()` of `blood/e2e/mutants.py` has no complaint, so each old text occurs exactly once in `a80b16f7f`. They were not run and not compiled. None is in the lists 1a and 1b.
`k03` and `k04` will probably survive (finding 3). No version is for the findings 1, 2, 4 and 5.

## Not looked at

- The handlers of slices 1 to 4 that no correction touches, beyond the rules named above.
- The tests of the corrections were read, but not each expected value was worked out again.
- The generator and the committed vectors, and `make.py` with the new file `ethief.spl`.

## Decisions of the orchestrator

| Finding | Decision |
|---|---|
| 1 (high) | corrected in this stage: the image does not get an entry that is working. A fire shield that makes an image inside of its own cast would be missing in the image, which is accepted. Then the full gate again |
| 2 (medium) | open point 139, and a more exact text of D1180 |
| 3, 4, 5 (low) | open points 140, 141 and 142, task 2.4.16 |
