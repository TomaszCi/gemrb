# Review 2 of stage 3, `ws-12-effects`: the corrections of round 1

State: `git diff 625ed8b38..c8f286bb5` of `blood` and `gemrb/tests`, the code that it touches, and the twelve rules that round 1 did not try.
The findings come from reading. Only the wrong versions are run, see the end. "Proved" means read on both sides, "suspected" means that a part of the way was not followed.

`FX` is `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`. `f01` to `f15` are the wrong versions in `mutants-stage3-2.txt`.

**No finding is high or medium.** The three corrections do what C++ or the decision says.

## Findings

### 1. `impl`, low: a protection from weapons of the kind 12 or 13 with all bits set is not translated

- `blood/fx/protections.blood:105`, `is_done`. C++ FX:3922 to 3980.
- With the first parameter 0xFFFFFFFF and the kind 12 or 13 the effect counts as done before its first application. The parameters 3 and 4 stay 0, so `is_immune_to_weapon` (`effects.blood:341`) protects from every weapon.
- C++ writes the mask and the value 0xFFFFFFFF for the kind 12 at the first application, which protects from a weapon with all flags only, so from none. By the rule of D1047 the kind 13 protects from a weapon without any flag.
- The sentence that round 1 added to D1057 names the parameters 3 and 4 only. This is the same limit with another mark.
- Smallest correction: half a sentence in D1057. The kinds 12 and 13 are extensions of GemRB, and I know no file with this number.
- Proved by reading.

### 2. `spec`, low: two places still say that the owner of a familiar is the summoner only

- `openspec/changes/ws-12-effects/proposal.md:105` (the row D1067: "its summoner") and `design.md:1016` ("Blood asks for its summoner").
- The code, `blood/AGENTS.md` and the decision at `proposal.md:191` say: the caster if he is in the party, otherwise the summoner.
- Smallest correction: the same words in both places.
- Proved by reading.

### 3. `test`, low: nothing looks at ammunition that was in use before, outside of IWD2 (D1170)

- `blood/world/inventory.blood:237`, `has_sets &&`. `wield` sets `EQUIPPED` on the arrows in all games, and a change to another weapon does not take it away. So only `has_sets` keeps arrows from counting in BG2 when the sword is in the hand again.
- T787 puts on either the arrows or the dagger on somebody new each time, never one after the other. `f13` tries it.
- Smallest correction: in the D1170 test for BG2 put on `q0` and then `w0`, and ask for the type 5.
- Proved by reading.

### 4. `test`, low: no test has a marker with both a caster in the party and another member as the summoner (D1067)

- `blood/fx/familiars.blood:131`. C++ FX:5795 to 5798 asks the caster only, so he has to go first.
- The new tests have the summoner 0, or a caster who is a stranger. `f14` swaps the two.
- Smallest correction: in "a familiar that a member marks is the one of this member" give another member as the summoner.
- Proved by reading.

### 5. `test`, low: the end of Bounce:SpellDec and Protection:SpellDec is still not run

- `blood/fx/protections.blood:66` and `89`. C++ FX:5920 to 5937 and 5950 to 5960.
- The new test of D1049 and D1164 looks at the bits and the answers with the number 3. Nobody gives the number 0, so the end with the sound EFF_E02 is not seen, nor `Aborted` for the spell that protects from itself. By reading all three are right.
- `f15` takes the end of the protection away.
- No `effects.ids` in this repository other than that of the test has the two names.
- Smallest correction: one more case with the number 0 in that test.
- Proved by reading.

### 6. `test`, low: a dimension door for somebody without an area is not tested (D1068)

- `blood/fx/movement.blood:43` and, for the swap, line 48. C++ FX:4064 with `Actor.cpp:5174` uses a null pointer.
- The test "a move without somebody to move to (D1068)" has only the missing owner. `f06` takes line 43 away.
- It matters little: without the line only the place of somebody who is nowhere would change, as `set_position` looks for the area itself.
- Smallest correction: in that test move the target out of its area and try the kind 0.
- Proved by reading.

## What I read without a finding

**The books of IWD2** (`actor_loader.blood:139` to `165`), against `CREImporter.cpp:1401` to 1461, 1667 to 1680, 912 to 929, `Spellbook.cpp` and `Actor.cpp:2663` to 2885, 6204 to 6236:

- The order is that of C++: the pages, the effects, the things, `InitStatsOnLoad`. No random number is drawn between them, so the draws stay the same.
- A refresh only adds levels to a book. Nothing in `spellbook.blood` takes a level away, so `own[kind][i]` always exists in the new book. Levels and books that are new keep what the refresh gave them, and for innate spells there is no bonus to take out.
- The pages are always 75, so an empty book occurs only if the actor is gone, and then nothing is changed.
- The subtraction wraps, and the addition too. With fewer slots than before the sum is still right. Nothing in a refresh lowers them today.
- Without the slot -1 there is no refresh, the difference is 0, and the number of the file stays (27964 in T671).
- D959: the bonus of the refresh is taken out and `start_stats` adds it once. Slots that an effect of the opcodes 42 and 62 gave in the refresh are taken out too and come back at the next refresh, as before the correction.
- The other callers are `load_character` and `load_actor`, and both go through `begin_actor`. The first entry into an area runs `ApplyFeats`, whose script counts the memorized spells. It finds those of the file and the taught ones, as in C++.
- The type of a book that chooses freely is set at the end of the refresh in both engines (`ChangeSorcererType`), so the change of the order does not reach it.

**`uses_item_type`** (`inventory.blood:227`), against `Inventory.cpp:184`, 251, 997 to 1023 and 1072 to 1090:

- The only caller is `ApplyEffectItemType` (`basics.blood:29`). A type above 255, an empty slot and a thing without a file answer no.
- Loading clears `EQUIPPED` (`sanitize_item`), and neither engine puts on other ammunition at the first entry. So after loading it counts only from the next use, as in C++.
- After a change from the bow to a sword in IWD2 the arrows still count although their effects are gone. D1170 says so, and C++ does the same.

**`familiar_marker`**: a caster 0, a caster who is gone, the familiar itself and a stranger are passed over. The upgrade returns before this part. After loading the caster and the summoner are 0, so the number of the save stays.

**The other changes:** the common constant of the text 14782 and the comment in `protections.blood` change nothing. `BLOOD_ONLY` has the right number of rows, and the reason for D1171 is true.

## The rules that round 1 did not try

Each has a test that reads the changed value. By reading all of them would notice the mistake of C++:

| Rule | Version | By reading |
|---|---|---|
| D1046 | `f01` | noticed |
| D1051 | `f02` | noticed |
| D1053 | `f03` | noticed. Only the kind 0 is tested, but the check stands before the kinds |
| D1056 | `f04` | noticed, in `bg2` |
| D1057 | `f05` | noticed, by the two cases with no flag |
| D1068 | `f06` | **not noticed**, finding 6. The familiar, the prison, the lock, the casts and the door as an owner have tests |
| D1069 | `f07` | noticed |
| D1162 | `f08` | noticed |
| D1163 | `f09` | noticed |
| D1164 | `f10` | noticed |
| D1165 | `f11` | noticed |
| D1167 | `f12` | noticed |

## The new tests

| Test | Would it fail without its code? |
|---|---|
| T802 for IWD2 | yes: LABJURE would be there twice, and the innate page would have no slot |
| T787, three tests | yes for IWD2 (`w0 and q0 5`) and for the bow. The one for BG2 see finding 3 |
| T798, a member marks | yes |
| T798, a stranger and a summoner who is gone | it also passes without the correction. It is for the open cases of round 1 (point 4 there) and guards the question for the place in the party |
| T803 (D1171), T786 maze | yes: `d09` to `d12`, `d31` and `e07b` (the order of the books of IWD2) were caught in the run of the survivors by the orchestrator (`survivors.log`) |
| T780, a spell that is counted | yes for the two bits, not for the end (finding 5) |
| T781, a cure inside of a refresh | yes, if the cure took the bits of the others |
| T797, leaves at the end | yes: it follows each tick |

## Not tried with a wrong version

The list has its limit of 15. Without one: the two halves of the correction for IWD2 (the bonus that is taken out, T671, and the slots of taught spells, T802), the second check for an area in the swap, and the other null pointers of D1068. By reading the tests notice the first two.

## Wrong versions

`mutants-stage3-2.txt` has 15, run once on c8f286bb5 with `blood/e2e/mutants.py`, after the gate had the lock. The tests passed without a change: **11 caught, 4 survived, 0 not run**.

Caught: `f01` to `f05` and `f07` to `f12`. So 11 of the 12 rules are confirmed, and of D1068 only the door without an area is open.

| Survived | Lost rule | What it means |
|---|---|---|
| `f06` | a dimension door for somebody without an area (D1068) | a missing test, finding 6. Hardly anything that a player can see |
| `f13` | ammunition of before does not count outside of IWD2 (D1170) | a missing test, finding 3. The code is right. With the mistake, an `ApplyEffectItemType` for arrows would work on somebody who has changed to the sword |
| `f14` | the caster of a marker goes before the summoner (D1067) | a missing test, finding 4. The code is right. It matters only if one member marks the creature of another |
| `f15` | the end of Protection:SpellDec at 0 | a missing test, finding 5. The code is right, and no game file here names the opcode |

All four were expected from the reading, and none shows a mistake in the code.
