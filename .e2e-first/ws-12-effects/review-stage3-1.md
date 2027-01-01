# Review 1 of stage 3, `ws-12-effects`: part A (slices 1 to 4: numbers, protections, bodies, places) and part B (slice 5: spells)

State: the diff `ca61f250c..4a71de092` of `blood` is read against `FXOpcodes.cpp` (0x71 to 0xe6) and what it calls.
The findings come from reading. Only the wrong versions were run, see the end. "Proved" means read on both sides, "suspected" means that a part of the way was not followed.

Blood files without a folder are below `blood/fx/`, tests below `blood/world/`. `FX` is `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`.
The names `d01` to `d32` are the wrong versions in `mutants-stage3-1.txt`.

## Findings

### 1. `test`, medium: no test has a member who loses a worn critical thing when he leaves the party

- `bodies.blood:115` (`petrified`), `bodies.blood:160` (`imprisoned`) and `bodies.blood:225` (`replace_creature`) write their entry back before `leave_party`. C++ FX:4341, FX:6050, FX:4984.
- With `SellableCritsNoConv` (1 in `gemrb/unhardcoded/bg1`, `iwd` and `how`) `World.leave_party(…, true)` takes critical things from the member (`party.blood:311`, `Game.cpp:382`). If one is worn and has effects, this refreshes him, and an entry that waited (timings 3, 4, 7) runs again.
- The vectors "stone, prison and maze" and "opcodes that replace and remove" have waiting effects and members, but nobody carries anything, and the games are `bg2` and `iwd2`, where the feature is off. So a lost `end_entry` or `keep` is not seen.
- For a player: a member who is replaced with the kind 1 after a delay would bring two creatures. A petrified one would send its death and the change of morale twice.
- Smallest correction: one test with the features of `how`, a member with a worn critical thing that has an effect, and each of the three opcodes with the timing 4. Count the new creatures and the triggers.
- Proved by reading. `d10`, `d11` and `d12` are the three lost lines, and all three survived the run.

### 2. `impl` and `test`, low: ammunition beside another weapon does not count as worn in IWD2 (D1170)

- `inventory.blood:227`, `uses_item_type`: a missile slot counts only if it is the weapon in use. C++ `Inventory.cpp:184` and 1018 to 1023.
- In IWD2 ammunition is put on without changing the weapon: `equip_ammunition` only sets `EQUIPPED`, and `equip` then adds its effects. So with a sword in the hand the effects of the arrows work on the wearer, but an `ApplyEffectItemType` for arrows does not find them. C++ sets the bit of the type there.
- That contradicts the text of D1170 ("while a thing of this type is in use"). It matters only for an IWD2 file with this opcode.
- Smallest correction: with `HAS_WEAPON_SETS` a missile slot also counts if its thing has the flag `EQUIPPED`.
- The same function has no test for a bow with its ammunition: the gears of T787 have no bow, and T787 does not run with IWD2. `d31` (the bow is forgotten) survived the run. A gear such as `w0:wbow q0:warrow*5` in the D1170 test closes it.
- The difference is proved. Whether the shields of weapon sets that are not in use should count (`_ => true`) is only suspected.

### 3. `spec`, low: two corrected defects of C++ have no D row

- `bodies.blood:115` and `bodies.blood:225`. C++ works twice in the case of finding 1, and Blood once. The fix is right, but neither `proposal.md` nor `blood/AGENTS.md` has a number for it, and the table "The handlers that refresh" says "reads before" for both handlers.
- Smallest correction: one D row for both, and the two lines of the table.
- Proved by reading.

### 4. `test`, low: nothing looks at the end of a maze that is rolled

- `bodies.blood:186`, `fx.effect.timing = LIMITED`. C++ `fx_maze`.
- In the vectors of T786 every maze has the second parameter 1, so none is rolled. The test of D1166 rolls, but with the timing 0, and it reads only the duration.
- Without the line a maze with the timing 1 or 9 would hold its target for good, and nothing fails (`d09` survived the run).
- Smallest correction: in the test of D1166 use the timing 1, go to the end of the rounds, refresh, and ask that the effect is over.
- Proved by reading.

### 5. `test`, low: the handlers of Bounce:SpellDec and Protection:SpellDec are never run

- `dispatch.blood:180` and `187`, `protections.blood:62` and `87`. C++ FX:5920 to 5970.
- Only `gemrb/tests/resources/projectiles/counted/effects.ids` names the two opcodes. In T780 `world.rules.opcode` finds neither, so the lines are "-". The test of D1164 lists `Protection:SpellDec` and passes over it with `else { continue }`, so it seems to be covered and is not.
- The older projectile tests put the two into the list and set the stat by hand, so they test `check_immunity` and not the handlers.
- By reading both handlers are right: the bit, the sound at 0, and `Aborted` for the spell that gives the protection from itself. No `effects.ids` in this repo other than that of the test has the names, so no player meets a mistake here.
- Smallest correction: run the tests of D1049 and D1164 once with `counted/effects.ids`, or take `Protection:SpellDec` out of the list of D1164.
- Proved by reading.

### 6. `test`, low: the cure of a sanctuary inside a refresh is not tested beside another overlay

- `protections.blood:150`, `cure_sanctuary`. C++ `fx_cure_sanctuary_state`.
- The test of D1064 and D1169 adds the cure directly, so `reacts` is always true there. The vectors of T781 have cures that wait, but at most one other opcode beside them.
- By reading it is right: the stat keeps the other bits, and the refresh compares the pictures at its end.
- Smallest correction: one more order in that test, with the cure at the timing 4.
- Proved by reading.

### 7. `impl`, low: the cure of a sanctuary also takes a bit that another effect has set

- `protections.blood:159`, `& ~own`. If the second parameter of the sanctuary has the same bit as another overlay (4 for the spell trap), that overlay is gone until the next refresh.
- Smallest correction: none is needed. A sentence in D1064 is enough.
- Proved by reading. It needs a file with an unusual second parameter.

### 8. `impl`, low: a protection from weapons whose file has the parameters 3 or 4 is never translated

- `protections.blood:105`, `is_done`. C++ FX:3977 to 3979 writes over both in the first application.
- An effect from an EFF file with `parameter3 = 1`, the kind 1 and the first parameter 0 stays as it is in Blood: the enchantment 0 and the mask 1, not "all magical weapons".
- D1057 does not say this. The two parameters are also the mark for "done", so a correction needs another mark.
- Smallest correction: name the limit in D1057 and with a comment.
- The code is proved. Whether any game file has such an effect was not looked up.

### 9. `impl`, low, suspected: an effect of a file that is ended from inside can come back

- `basics.blood:73`, `end_entry(…, true)`. With the mark `is_over` the queue takes the live timing that the handler gives at the end.
- If the inner effect, or a refresh inside of it, ends the outer entry and the inner handler then gives `Applied`, the outer entry lives again. In C++ it stays over.
- I found no opcode of the slices 1 to 4 for which this happens. The effects that undo their own spell are the ones to look at.

### 10. `spec`, low: an effect of a file that names itself has no end

- `basics.blood:42`, `apply_file_effect`. C++ FX:5378 to 5457.
- `ApplyEffect` with a file whose effect is again `ApplyEffect` with the same file calls itself without an end in both engines. A damaged file or mod then ends the program.
- No D row and no open point says so. Smallest correction: an open point, or a limit for the depth.
- Proved by reading.

### 11. `spec`, low: three sentences that are not true any more

- `design.md`, table "The handlers that refresh", MoveToArea: it only says that the parameter 6 is written and kept. The code also ends the entry (`movement.blood:93`).
- `proposal.md:133` says "free from D1167", but D1167 to D1170 are used.
- `proposal.md:179` says "D1162 to D1166" and adds the later four only in its last sentence.

### 12. `impl`, low: the same number twice

- `states.blood:452` `CONFUSION_TEXT` and `pictures.blood:33` `CONFUSED_TEXT` are both 14782, in the same namespace. One of them is enough.

## The known points without a test

| Point | Verdict |
|---|---|
| Bounce:SpellDec and Protection:SpellDec | right by reading, never run (finding 5) |
| cure of a sanctuary inside a refresh beside other overlays | right by reading, not tested (finding 6). A shared bit is lost until the next refresh (finding 7) |
| `petrified` and `replace_creature` with `end_entry` | needed and right. No test (finding 1) and no D row (finding 3) |
| ammunition beside another weapon in IWD2 | differs from C++ and from the text of D1170 (finding 2) |
| place of a moved target at the start of a cast and for line projectiles | right. T801 covers the cast. No test moves the target of a line, but `projectile.blood:861` makes the same call as the cast |
| MoveToArea whose area does not load | the branch `AreaError` can hardly be reached, as the name is that of the current area then. With a name that does not exist the target waits outside of all areas for good, as in C++ |
| extreme parameters | nothing in the slices 1 to 4 traps or loops very long by reading. `Point.add` wraps, `adjust_position` is limited by the size of the map, dice above 100 are not rolled one by one, and the words, slots, buttons and tables are limited |

An effect of the kind "self" would get the place of the caster at a cast, and in C++ that of the aimed target (`EffectQueue.cpp`, `AddEffect`). It cannot happen: `GetEffectBlock` takes these effects out of the block first (`Spell.cpp:273`, `Item.cpp:80`).

## The table "The handlers that refresh"

Each row that belongs to the slices 1 to 4 was followed on both sides. None of them works twice or never.

- `keep` in the aid and in the level drain has no effect today, as no reaction of the hit points refreshes. `d15` and `d16` therefore test that the base changes once, and not `keep`.
- `FamiliarMarker`, `FindFamiliar`, `FamiliarBond` and the casts of spells belong to slice 5.

## `BLOOD_ONLY`

The eight new rows (D1051, D1053, D1054, D1058, D1061, D1062, D1068, D1165) hide nothing. Each has a test in the named file, and the reason is right for each. The test of D1068 is in two files, and the row names only `opcode_bodies_tests.blood`.

## Wrong versions

`mutants-stage3-1.txt` has 32, all for the slices 1 to 4. They were run once on 4a71de092 with `blood/e2e/mutants.py`.
The tests passed without a change, and all 32 versions were built: **26 caught, 6 survived, 0 not run**.

Caught: `d01` to `d08`, `d14` to `d30` and `d32`.

| Survived | Lost line | What it means |
|---|---|---|
| `d09` | `in_maze` writes the timing | a missing test: a maze with rolled rounds and the timing 1, until after its end (finding 4) |
| `d10` | `imprisoned`, `keep` | a missing test: a member with a worn critical thing, the timing 4, and the features of `how` (finding 1) |
| `d11` | `petrified`, `end_entry` | the same missing test (finding 1) |
| `d12` | `replace_creature`, `end_entry` | the same missing test (finding 1) |
| `d13` | `move_to_area`, `end_entry` | nearly nothing that a player can see, see below. **Not expected** |
| `d31` | `uses_item_type`, the bow | a missing test: a bow with its ammunition in use (finding 2) |

`d13`: entering an area refreshes only somebody who was in no area before (`party.blood:484`, `IF_GOTAREA`). The target of T790 has been in one, so nothing is nested there.
For somebody new, such as one who was loaded while he waited, the nested run finds him in the area already. It puts him at the same place once more and ends.
Only random numbers are drawn once more, and at a blocked place he can stand on another free tile beside it. So the line is a precaution, and I ask for no test.

Without a version of their own, as the limit is 32: D1046, D1051, D1053, D1056, D1057, D1068, D1069, D1162 to D1165 and D1167. Each has a test that reads the changed value directly.

# Part B: slice 5, spells

State: the diff `4a71de092..625ed8b38` of `blood`, read against `FXOpcodes.cpp`, `Spellbook.cpp` and `CREImporter.cpp`. The findings come from reading, nothing was run for them.

## Findings of part B

### 13. `impl`, `test` and `spec`, medium: in IWD2 the file's spells come first, and Blood reads them last
- Blood: `blood/world/actor_loader.blood:139` to `145`. Test: `blood/world/opcode_spells_tests.blood:276`. Design: the paragraph on `actor_loader.blood:142` (T802).
- C++: `CREImporter.cpp:1667` to `1680` read the pages of IWD2 inside of `GetActorIWD2` (called before line 912), before `ReadInventory` at 922. Only the other games read their books after it (`ReadSpellbook`, 923).
- Input: a creature of IWD2 with the slot -1 in use, so that the loader refreshes it, and an effect with Spell:Learn or Spell:Add. What goes wrong:
  - A spell that its file also has is known twice. C++ finds it (`Spellbook.cpp:458`, `KnowSpell`) and at most memorizes it. Spell:Learn also stops at a memorized one (`Actor.cpp:6436`).
  - A new innate spell or song loses its slot. C++ adds one to the slots of the file, and Blood writes the slots of the file over it (`actor_loader.blood:529`, `530`). A file of IWD2 always has these pages.
  - The taught spells stand before those of the file, in C++ behind them.
- T802 runs only for `bg2`, so nothing shows it. The comment at 140 and the design say "in front" for all games.
- Smallest correction: for IWD2 read the books into the actor before `fill_inventory`, and leave the other games as they are. The bonus for the ability is then added twice until the next refresh, as in C++ (`Actor.cpp:2875` and `6236`). Add a creature of IWD2 to T802 that teaches one spell of its file and one new innate one.
- Proved by reading. How many files of the game have this is not known.

### 14. `impl`, low: the marker of a familiar does not ask its caster
- Blood: `blood/fx/familiars.blood:117` and `130`. C++: `FXOpcodes.cpp:5795` to `5798`.
- Input: a member casts FamiliarMarker on a creature directly, from a spell or a file. C++ notes this member as the owner. Blood asks only for the summoner of the creature, finds none, and the number of before stays. The vectors leave the owner out, so they do not show it.
- Smallest correction: the caster if he is a member, else the summoner. Or say it in the row D1067.
- Proved by reading.

### 15. `spec`, low: two effects of files that have no end, in both engines
- A familiar of Throne of Bhaal whose file has an old marker (first parameter not 2) and a script name whose first six letters with "25" give its own file. `make_familiar` refreshes the new one (`familiars.blood:53`), and its marker makes the next one. C++ does the same (`FXOpcodes.cpp:5786`). `keep` marks only the old one.
- A spell with Spell:Cast of the kind 1 or 2 on its caster, at once and with its own name (`spells.blood:65`, `FXOpcodes.cpp:4771` to `4779`). `end_entry` does not help, as each cast has a new effect.
- Smallest correction: an open point beside finding 10, which is of the same kind. No code.
- Proved by reading, not run.

### 16. `spec`, low: an innate page beside a taught innate spell ends a debug build of C++
- C++: `CREImporter.cpp:754` asserts that the slots are 0, and `AddKnownSpell` has raised them (`Spellbook.cpp:502`). A release build writes the number of the file over them, so the taught spell has no slot.
- Blood does what the release build does (`actor_loader.blood:504`, `505`), which loses the slot. ETEACH has no innate page, so no test and no D row say so.
- Smallest correction: a D row or a known point, and one Blood test. Adding the slots of both would be the better behaviour, and then needs the D row.
- Proved by reading.

## The six points

1. **The undo of D1010 in T797.** It computes with the end that Blood has written, so a wrong end changes the line (`e08` tries it). That such a creature goes at this moment is not seen in T797. T625 (`effects_tests.blood:493`) has the right delays for the timings of D1010 in BG2 and PST. No test follows one delayed summons to the moment when the creature is gone.
2. **The books of IWD2 and an innate page.** IWD2 is wrong, finding 13. The innate page is finding 16.
3. **The upgrade and the spell that casts itself.** Neither ends, in Blood and in C++, finding 15. A spell for the preset target goes with a projectile, so it casts once for each flight and does not hang.
4. **D1067.** A door is no actor, so nothing is noted. A stranger has no place in the party, so the number of before stays. A dead member keeps his place and is noted, which is right. One who is gone is nobody. None of the four has a test. See also finding 14.
5. **The table "The handlers that refresh".** The rows of Spell:Cast, Spell:CastSpellPoint, FamiliarMarker, FindFamiliar and FamiliarBond are true. `keep` in FamiliarMarker is only a precaution, as nobody refreshes the target inside of it (`e05`).
6. **The tests of D1061.** By reading they notice a lost `end_entry` in both casts, through the timings 3 and 4 (`e01`, `e02`).

`BLOOD_ONLY`: slice 5 changes only the reasons of D989, D991 and D994. They are true, as T800 gives each its own cases.

## Wrong versions of part B

`mutants-stage3-1-b.txt` has 8, run once on 625ed8b38 with `blood/e2e/mutants.py`: **6 caught, 2 survived, 0 not run**. The tests passed without a change.

Caught: `e01` to `e04`, `e06` and `e08`. So point 6 is confirmed for both casts, and a wrong end of a delayed summons is noticed (point 1).
The log does not name the test that caught a version. For `e08` the list has T797 first and then also `effects_tests.blood`.

| Survived | Lost line | What it means |
|---|---|---|
| `e05` | `familiar_marker`, `keep` | expected: a precaution, as nobody refreshes the target while the new familiar is made. No test needed |
| `e07` | the loader, what the effects have taught, only for IWD2 | expected: a missing test, finding 13 |

## What happens with each finding

Decided by the orchestrator on 2027-01-01. Finding 13 was compared with C++ once more.

| Finding | What happens |
|---|---|
| 1 | a test (T803) |
| 2 | corrected, with a test: ammunition in use counts in IWD2. The shields of other weapon sets stay as they are, as this was only suspected |
| 3 | D1171, and the two lines of the table |
| 4, 5, 6 | tests |
| 7 | a sentence in D1064 |
| 8 | a sentence in D1057 and a comment. No other mark, as no file is known to need it |
| 9 | open point 101 |
| 10, 15 | open point 102 |
| 11 | the three sentences are corrected |
| 12 | one constant goes |
| 13 | corrected, with vectors (T802) |
| 14 | corrected, with a test |
| 16 | open point 103 |
| `d13`, `e05` | no test, both lines are a precaution |
