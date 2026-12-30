# Review 1 of stage 8 (speech, modal states, learning, personal stats, stances), `ws-11-world`

Verdict: not clean, but close. There is one wrong result that a player can notice, two small ones, and no wrong version survived.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. "Ran" means a small case in a copy of the tree, "read" means only the source. No C++ was built, so every C++ result below comes from reading or from the committed vectors.
I did not repeat the full run of 1015 tests, `blood check` or `blood lint`.

## Findings

### 1. `impl`, medium: a paladin or ranger who already fell falls again at the first refresh

- `stat_changes.blood:161`: `gemrb.ie.IE_REPUTATION => world.reputation_changed(id, new)`. The old value is not looked at. C++ `Scriptable/Actor.cpp:908`: `if (oldValue == newValue) return;`.
- `refresh_effects` (`stats.blood:383`) runs all reactions at the first refresh, also those without a change, as C++ does. `resurrect` (`death.blood`, C++ `Actor.cpp:5487`) clears `IF_INITIALIZED`, so the refresh after it is a first one again.
- Case (ran): BG2, a paladin of level 5 (class 6) in the party, reputation 60 in his stat and in the game, dead. After `raise` and `refresh` he gets two more effects `DisableButton` (opcode 144), the flag of the fallen in stat 215, and the message PaladinFall (constant 142). C++ returns at line 908 and does nothing (read). The same case with the correction gives none of the three (ran).
- Any other first refresh of somebody who is a member already does the same. I did not trace whether loading a saved game is one of them.
- `design.md:1178` is right: "`IE_REPUTATION` with another value".
- Correction: `gemrb.ie.IE_REPUTATION => if old != new { world.reputation_changed(id, new) }`.

### 2. `test`, medium: no test has a first refresh of a member with a low reputation

- All cases of `[the fallen in bg2]` and `[happiness in bg2]` change the reputation of actors who are refreshed already, so finding 1 stays green.
- Correction: a case with the steps `raise:b:0:0` and `refresh:b` for `b.34=5 b.232=6 b.206=2048` and the reputation 60, without new effects and without a message. The committed sections do not change, so it is a section of its own.

### 3. `impl`, low: a huge level in an item file stops the port in `uses_magic_device`

- `modal.blood:583`, `584` and `588`: `level + 20` and `level * 6 / 2` trap on overflow. `level` is `power` or `parameter1` of the first effect of the item, so any number of 32 bits. C++ (`Actor.cpp:9510` to `9525`, `Interface::Roll`) goes on.
- Case (read): IWD2, a thief or bard who needs the skill, an item with `parameter1` above 2147483627, or above 357913941 when the check fails. No sensible item has it, but a broken file must not end the game.
- Correction: `wrapping_add` and `wrapping_mul`, and one case in the test for D931 (`modal_tests.blood:143`).

### 4. `impl`, low: `go_to_start` turns an actor without the sound of its armor

- `party.blood:214` writes `orientation` and `new_orientation` directly. C++ `Game.cpp:426` calls `SetOrientation`, which plays the sound of the armor for another direction (`Scriptable/Movable.cpp:98`), and that can draw a number. It only shows for an actor with ticks above 0, so with `set_expansion(0)` or when somebody who was already updated joins with `JP_INITPOS`.
- `set_expansion` (`game.blood:107`) goes from the first member to the last, C++ `Game.cpp:2460` from the last to the first. This was without effect until the turn can draw.
- Read only. Correction: call `world.turn` after the place is set, and go through the party backwards. The other direct writes (`death.blood:273`, `spawns.blood:455`, `area_loader.blood:156`) are for new actors, which have no ticks and are silent in C++ too.

### 5. `spec`, low: one shortcut of `set_modal` is missing in design.md

- `modal.blood:69`: the permanent changes of the spell with the effect stay (`RemoveAllEffects`) until WS-12. "What stays a shortcut" (`design.md:1254`) does not name it. Correction: one line for WS-12 there.

### 6. `impl`, cosmetic: two empty lines in a row

- `damage.blood`, lines 56 and 57, left over from the removed `DAMAGED_SOUND`.

## Compared with C++ by reading, without a finding

- Speech: `interact`, `party_comment`, `speak` with search, draw, renumbering and dying, `creature_sound` from table and INI, selection sounds, war cries, sounds of swings and of armor.
- Modal states: `set_modal` and its callers, `update_modal_state` in its order, `try_to_hide`, `turn_undead`, `can_see_actor`, `panic`, `override_actions`, `idle`, and the order of the draws in `uses_magic_device`.
- Learning and personal stats: `teach_spell`, the experience for locks and traps, the text dream, feats, quick slots, rows of buttons, `update_happiness`. That everybody gets the happiness of the table where C++ ends early (`Actor.cpp:916` and `922`) is D935.
- Stances: `update_actor`, `end_of_stance`, `set_stance`, `turn`, the speed.

## Specs and tests

- R310 to R315: each of T690 to T699, T604 to T606 and T625 (D921, D922, D930 to D935) has a test, and at least one wrong version of each slice was killed by them. The gap is finding 2.
- T585 and T586 now run with creatures from files and whole ticks. The stand-ins `searchers` and the counted draws are gone.
- `is_unseen_line` leaves out texts only while `Subtitles` is off. Draws and answers are still compared, and other sections have the option on. It hides no difference that I found.
- The stat 204 is left out in five lines of T698. The effects that change it are compared in the same section, and the opcode is WS-12.
- `die_like_cpp` undoes D921, `teach_like_cpp` D906 and D908. D921 has a test without the helper.
- `check_fights` replaces "speech" by "sound" and drops "interrupt" (WS-16), so a voice in place of a sound would not be noticed.

## The table "What earlier stages left"

Every row is done or deferred to a named stage with a reason. `grep -rniE "stage 8" blood` finds only two harmless comments (`learning_tests.blood:9`, `blood/e2e/WorldVectorsCombat.h:572`) and no `shortcut:`. The hits in `design.md` are history. The lines 547 and 815 still call things open that are done now.

## Wrong versions

40 ran, one at a time: 40 killed, 0 survived, 0 equivalent. All of them compile. The first 2 took 66 s, the other 38 took 9 min 4 s, both with the clean run before them. `blood/e2e/mutants.py` needed no repair.

| Name | Wrong version | Result |
|---|---|---|
| s1 | speech: speak does not renumber the first line | killed |
| s2 | speech: a sound set is searched from the first line up | killed |
| s3 | speech: the line of a sound set is drawn from all lines | killed |
| s4 | speech: the silenced say nothing when they die | killed |
| s7 | speech: anisndex.2da does not win over the prefix | killed |
| s8 | attack: a swing count of -2 is silent at the end | killed |
| s9 | speech: the slot of interact.2da is not used | killed |
| s10 | speech: a compliment with a slot gets an answer | killed |
| s11 | speech: the armor is heard in a fight | killed |
| s12 | movement: the armor is heard when somebody turns to the same direction | killed |
| s13 | speech: plate has 6 sounds | killed |
| m14 | modal: the same state twice turns it off for everybody | killed |
| m15 | modal: a song lingers for one round | killed |
| m16 | modal: a song does not linger while its bard is held | killed |
| m17 | modal: the time of the last round goes on for the held | killed |
| m18 | modal: haste does not halve the round | killed |
| m19 | modal: the third edition detects once a second | killed |
| m20 | modal: a check that fails leaves the state on | killed |
| m21 | modal: only the first round is told | killed |
| m22 | modal: a roll of 1 cannot hide in IWD2 either | killed |
| m23 | modal: being seen ends the try to hide | killed |
| m24 | modal: somebody who stands still can be heard | killed |
| m25 | modal: somebody out of sight is turned | killed |
| m26 | modal: turning kills only above the limit | killed |
| m27 | modal: a magic device needs one more | killed |
| m29 | modal: without an attacker nobody walks at random | killed |
| m30 | modal: a second panic acts as well | killed |
| m31 | modal: confusion forces an action each time | killed |
| m32 | modal: feeblemind ends the scripts | killed |
| m33 | modal: a busy member draws for his head | killed |
| l34 | learning: a specialist loses nothing for other schools | killed |
| l35 | learning: a spell that was not learned is told | killed |
| l36 | lock: a lock that stays shut gives experience | killed |
| p37 | personal_stats: a filled quick slot is written each time | killed |
| p38 | personal_stats: a paladin falls only below the limit | killed |
| p39 | personal_stats: the protagonist leaves as well | killed |
| t40 | stance: only somebody awake draws for his head | killed |
| t41 | stance: the held are no longer selected | killed |
| t42 | stance: the pictures do not begin again | killed |
| t43 | stance: READY ends also with an action | killed |

## Rules not tried

- Rule 5 (a draw for `*`), rule 6 (a missing row or table draws nothing) and rule 28 (the dice of the damage of a device). t41, t42 and t43 took their places, so that the slice of stances has more than one.

## Not checked

- No C++ was built or run, so the C++ side of findings 1, 3 and 4 is read.
- Findings 3 and 4 did not run in the port either.
- The new vectors were not made again from C++. I took them as they are.
- The actors that leave while a loop runs were checked by reading only.
