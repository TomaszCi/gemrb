# Review 1, part A, of stage 9 (slices 1 to 3), `ws-11-world`

Verdict: not clean. No critical finding, 2 major and 6 minor ones.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`, unless a longer path is given.
"Run" means that I ran the Blood code with this input. The C++ side comes from reading, except where the vectors show it.

## Findings

### Major

1. **impl, major: `enforce_usability` leaves an actor without an area half undressed.**
   - Blood `inventory.blood:1015` to `1025`. `clear_slot` runs first: it takes the effects of the slot off, clears the exclusion and the armor type, and may choose another weapon.
     When the backpack is full and there is no area, `set_slot` puts the item back, but nothing puts its effects back.
   - Input (run): bg2, a fighter without an area, 16 bags in the backpack, WARMOR worn in slot 1 (armor type 3). After the call WARMOR is in slot 1 again, but the armor type is 0. Right: 3, as nothing has changed.
   - C++ `Inventory.cpp:2193` loses the item here (D836), so there is no C++ result to copy. The answer of D836 for this case, "the item stays where it is", is only half true.
   - The test "T607 an unusable item of somebody without an area (D836)" (`inventory_tests.blood:711`) looks only at the names of the items. It cannot see the effects either: `game_events_text` (`game_tests.blood:80`) leaves out the notes of actors without an area.
   - Fix: look for the area and for room in the backpack before `clear_slot`, or call `equip` after `set_slot`. The test should compare the armor type and the equipped weapon before and after.

2. **test, major: rules of T607, T608 and T609 that can be broken without a failing test.** 15 of my 41 wrong versions passed the test file for their code. The ones that matter most:
   - i7 `inventory.blood:551`: a bow gives no effects when its arrows are equipped (`Inventory.cpp`, SetEquippedSlot). WBOW, the only launcher in these tests, has no equipping effects, so the lines cannot show it.
   - i2 `inventory.blood:588`: a weapon that comes into the other hand is not looked at (`Inventory.cpp:961`), so `weapons[1]` stays empty. The right code fills it (run: WSWORD in 35, WDAGGER added to 9).
   - i12 `inventory.blood:339`: a creature without `personal` always uses its first ability, not `equipped_header`.
   - i14 `inventory.blood:374`: a keen weapon has no better critical range (`Inventory.cpp:1534`).
   - c1 `container.blood:94`: a stack that grows is not marked as new (`Inventory.cpp:2171`). In the lines the stack has the mark already.
   - The others are in the table below. All of them need an input that is not there, not a new kind of assertion.

### Minor

3. **spec, minor: D885 promises more than the code does.** `proposal.md:71` says "all of it is dropped". `drop_gold` (`inventory.blood:959`) drops at most 16 stacks, which are 1048560 pieces, and the rest stays with the actor.
   Input (test "T607 more gold than 16 stacks count (D885)", passes): 1049560 pieces, 1000 stay. The gold also stays if `randitem.2da` or its item is missing, where C++ `Inventory.cpp:887` sets it to 0 (reading). Either is sensible, but the entry has to say it.

4. **impl or spec, minor: charging above 65535 differs from C++ and has no number.** `charge_items` (`inventory.blood:1062`) adds with 32 bits. C++ `Inventory.cpp`, ChargeAllItems, has `std::min<ieWord>(add + Usages[h], Charges)`, which cuts the sum to 16 bits first.
   Input: WWAND with 65535 in its second counter and a rest of 1 hour. Blood gives 3 (run), C++ gives 0 (reading). Old saves of C++ have such numbers, see D899. Blood is the better one, so an entry in `proposal.md` is enough.

5. **spec, minor: the text of D888 is too wide.** `proposal.md:74` says that ammunition or a thrown weapon without a launcher that fits crashes. The committed vectors show that it goes on when the fist slot has FIST (`10=FIST 11=WARROW*5 = goes on`), as C++ then takes the fist as the launcher. It crashes if the launcher or the fist is missing, has no file, or has no ability.

6. **test, minor: the sections "carrying ..." can lose lines unseen.** `compare_carrying` (`inventory_tests.blood:598` to `601`) takes inputs and results from the same lines and asks only that there is one.
   The same holds for `asked_of` (`items_tests.blood:173`): "asking what forbids, permits, demands", "asking classes and kits" and "asking quick items". If a game falls out of the generator, the tests pass. "asking for charges" counts its lines. A count, or the list of games, in the others would close this. Shown by reading.

7. **impl, minor: `worn_types` is written and never read.** `actor.blood:86` and `inventory.blood:488`. In C++ `HasItemType` reads it, which only an opcode and a trigger use (WS-12 and WS-13). No test sees it (i9). It can come with its first reader.

8. **spec, minor: buying from an entry with a stock of 0 gives one piece for nothing.** `buy_from_shop` (`stores.blood:266`) does this as C++ does, and says so. C++ relies on the caller to limit the count. The design names it, `proposal.md` and the spec do not, so WS-16 can miss it. Shown by reading.

## Wrong versions

One change at a time in my copy, and the test file of that code after each. I looked for them in the lists of the test coders and found none.
A survivor means that the tests of slices 1 to 3 do not notice it. The tests of slice 4 may: `equipment_tests.blood` reads the color of i8. They could not be used here, as 15 of its 24 tests wait for slice 4.

| Change | Result |
| --- | --- |
| i1 the shield before the magic weapon | caught |
| i2 a shield or second weapon does not refresh the hands | **survived** |
| i3 new armor does not clear the pictures of the stance | **survived** |
| i4 ammunition of IWD2 without its effects | caught |
| i5 the same weapon without a known ability is not looked at again | **survived** |
| i6 effects of the old bow stay | caught |
| i7 the bow gives no effects | **survived** |
| i8 no color of the weapon | **survived** |
| i9 types of worn items are not kept | **survived**, finding 7 |
| i10 throwing is a plain attack, i11 a bow keeps the weapon type | caught |
| i12 a creature uses its first ability | **survived** |
| i13 no critical multiplier | caught |
| i14 a keen ability does not count | **survived** |
| i16 a merged stack is not equipped again, i17 weight after a part is taken | caught |
| i18 the shield can be stolen, i20 last other hand of IWD2 | caught |
| i21 the lost item is told with feedback turned off | **survived** |
| i22 no effects if the picture is the same | caught |
| i23 a rest ignores the hours, i24 a day of 25 hours | caught |
| i25 a copy keeps no weapon, i28 no quick slot for ammunition | caught |
| i29 excluded types are not added, i30 no refresh of the figure | caught |
| c1 a merged stack is not marked as new | **survived** |
| c2 `add_to_stacks` looks on after a merge that failed | **survived**; "T662 piles that move" of slice 4 may see it |
| w1 numbers of races from the wrong table, w3 the last row of a number counts | caught |
| w2 a kit that is not in the table forbids nothing | **survived** |
| w4 the kit by its place and not by its row | **survived**; differs only if `kitlist.2da` has rows that are left out |
| w5 stars from the base stats, w6 the exact strength bonus is too low | caught |
| s1 the kind of a store is not cut, s2 its capacity is not cut | **survived**, both |
| s3 to s7: buying goes on without stock, an empty pile stays empty, two of random treasure, no `max_stack` | caught |

41 changes, 26 caught, 15 survived.

## Differences

- True in C++, a defect, and answered sensibly: D836 (but see finding 1), D879, D880, D881, D882, D883, D884, D886, D887, D889, D890, D891, D892, D893, D894, D899.
- True with a wrong text: D885 (finding 3) and D888 (finding 5).
- D891 and D892 say that C++ only ever takes one out of a bag. That is right: `GameScript/GSUtils.cpp:680` makes 1 of the count 0, and the one caller that gives a count gives 1 (`GameScript/Actions.cpp:4170`).

## Statics of the engine between games

- Each section runs in a process of its own (`Guarded`), and each game in one more (`InGame`). So only what the demo loaded before the first fork can be left over.
- `Inventory::Init` resets all slots but `SLOT_INV`, `LAST_INV` and `SLOT_HEAD`. The generator handles these: the slots of the demo wait, and `StartEngine` sets the head to -1 and fails if an inventory slot is known.
- `ITEM_CASTERLEVEL`: not left over. "bg2 own" gives 7, and the version with a constant 10 is in the coders' list. `itemabil`, `itemuse` and `itemanim`: their lines need the tables of the game, so they were loaded.
- `profs` and `zzmap` of the item importer: the demo has no `proftype.2da`, so both stay empty until the first item of the game.
- Blood keeps nothing between games. So a left-over value would show as a failing comparison, or as a workaround in a test. The only workaround that I found is that for `GetFist` in `carried_lines`.
- Result: I found no other static that makes a vector of stage 9 untrue.
- Run with `only.py`: "asking for effects", "carrying what is used" and "asking what an item demands" are the same as the committed lines (28, 23 and 200).

## Checked and right

- All kinds of slots in `equip`, `wield`, `take_off` and `break_slot`, the best weapon, two weapons, bows and ammunition
- `add`, merging, blocked slots, refusals, `take`, dropping, destroying, counting, stealing, expiry, depletion, `charge_item`, copying
- After an item was taken out I followed every return. Apart from finding 1 none is lost or doubled.
- Conversions wrap and do not trap. I found no index from a file that is used without a check, and no loop without an end.
- Block of effects with its order, glow, damage, proficiencies, usability of all games, types, tables, item loader
- Stores: accepted actions, stock, recharge, identification, rounding when selling, bags, loader
- 65535 for D899: the translation hides nothing. It only changes a counter that was 0, stays 0 and was used, and any other number of C++ fails.
- The unchanged copy passes: 22 tests of `inventory_tests`, 48 of `items_tests` and `stores_tests` together. After the review it has no changes.

## Not checked

- Slice 4 with its tests, and older tests that wait for it
- No C++ was built. Findings 3 and 4 have their C++ result from reading only.
- `blood check`, `item_texts_tests` and the tests of `blood/formats` were read but not run by me.
- Random or broken item and store files were not tried in a run. The statement about traps comes from reading.
- Only 3 sections of the vectors were made again, not all of them.
- Tables with text or negative numbers in `itemuse.2da` were not compared.

## After the review

- Finding 2, w4: with `kitlist.2da` the place and the row of a kit are the same number, also with rows left out. The difference shows in IWD2 with a creature of another game, whose kits come after the classes in `classes.2da`.

# Review 1, part B, of stage 9 (slice 4: equipment in the world)

Verdict: no critical and no wrong result in the code. 1 major test finding and 6 minor ones. Paths and "run" as in part A.

## Findings, part B

### Major

9. **test, major: what happens if the critical items of a leaving member find no room is not tested at all.**
   - `inventory.blood:1012` to `1044`, C++ `GameScript/GSUtils.cpp:717` to `727`. T662 "critical items go to the first member" (`equipment_tests.blood:865`) only has a first member with a free backpack, and critical items that lie in a backpack.
   - These wrong versions pass `equipment_tests` and T607 to T609: the text is always "got item" (21), it comes although the feedback option is off (22), the sound "inventory full" is missing (23), only items in the backpack count and worn ones stay (R3), and the ground is that of the one who leaves (R2, R4).
   - The code is right for the cases that I ran in bg1. With 16 rings in the backpack of the first member the quest item leaves the other one and the text is `$H129` (InventoryFullItemDrop). If the first member also has no area, the item stays and there is no text.
   - Wanted: a full backpack with and without an area, with the pile and the texts, once with a line of "inventory full" in the texts of the member, once with `feedback` 0, and one critical item that is worn.

### Minor

10. **test, minor: other rules of slice 4 that can be broken without a failing test.**
    - 50 `party.blood:602`: the ability of the quick weapon is not written by `set_equipped_quick` (`Scriptable/Actor.cpp:9438`). `equipment_tests` and `party_tests` pass as whole files.
    - 40 `party.blood:286`: arrows in a quick slot stay there without their bow (`Actor.cpp:6140` to `6156`). Both files pass.
    - 72 `stats.blood:541`: an effect of a launcher is treated like any other. The case has a base of 2 attacks, and then both formulas give the same. A second refresh, or another base, shows the difference. `equipment_tests` (stars) and `stats_tests` pass.
    - 75 `stats.blood:560`: the level for `wspatck.2da` is one too high. The levels in the test are 1, 7, 13 and 40, and in its table the neighbours of these are equal. Levels 6 and 12 would show it.
    - 25 `inventory.blood:1007`: without an area, `has_room` counts only empty slots and not a stack that has room. A full backpack with a part of a stack, and an item that fits onto it, would show it.

11. **impl, minor: `refresh_attacks` reads the file of what is in the other hand at each refresh, and no comment says so.**
    - `stats.blood:531`. `is_dual_wielding` (`inventory.blood:295`) begins with an empty `ItemFiles`, and `Manager.find` keeps nothing. C++ has the item in its cache (`Scriptable/Actor.cpp:6390`, IsDualWielding with `gamedata->GetItem`).
    - It hits every player class with a shield or a second weapon, in all games but IWD2. Without a second item no file is read.
    - Measured on a busy machine with small loose files: 0.06 to 0.2 ms for the question. A whole refresh takes 0.08 to 0.15 ms without it. The numbers vary by a factor of 2 and more between runs.
    - C++ refreshes all actors of the area in each step (`GlobalTimer.cpp:171`, `Map.cpp:1579`). 60 of them with a shield would cost about 4 to 12 ms of the 66 ms of a step. Nothing in Blood calls it so often yet, so it does no harm today.
    - `refresh_armor` has a `shortcut:` comment for the same thing in IWD2 (`stats.blood:444`). Wanted: the same comment here, or the answer kept with the weapons when they are equipped.

12. **spec, minor: D876 and D895 are the same defect.** `proposal.md:65` and `:84`. Both are `RtRows.at` in `Interface.cpp:3425` with a list that is not there. Nothing outside of `proposal.md` refers to D876.
    D895 also stands for a stack of 0 (`NONE` with `WDART*0`, in the test and in `design.md`), which its text in `proposal.md` leaves out. Wanted: drop D876, and name both causes in D895.

13. **spec, minor: a difference without a number in `move_to_backpack`.** `inventory.blood:1018`. What finds no room falls to the ground in the area of the one who gets it. C++ takes the area of the one who leaves, with the place of the other (`GSUtils.cpp:659`, `:719`), and crashes if he has no area.
    So if both are in different areas, C++ lays the item into the wrong area. Blood is right. This, and that the item stays if there is no ground either, belong into the text of D897.

14. **spec, minor: D897 does not say what counts as critical.** `proposal.md:86`, `Game.cpp:383`, `Inventory.cpp:766`. Blood gives away all items with the critical flag, also worn ones and those that cannot be dropped, but never the fist (`inventory.blood:1038`).
    That is the sensible choice: the quest item of the test has both flags (`108`), and the fist has the critical flag too. But only two comments in the code say it.

15. **test, minor: an expected value typed by hand without a word about its origin.** `equipment_tests.blood:297`: `RT_ONE_L WSWORD*0/0/0:4420:0:-1:0`. The section of C++ says only "goes on", so the charges and flags are not from there.
    The lines for D897 (`:868` to `:878`) are also put together by hand. But all their parts occur in the C++ lines, and the half without return is compared with C++, so they are fine.

## Findings 1 and 7 of part A

- Finding 1 is settled. `move_to_backpack` asks for ground and room before `clear_slot`. The test compares items, exclusion, weapons, encumbrance and the effects, for an armor, a helmet and a two-handed weapon. Without the question for room it fails (R5, 24).
  An open rest is 25 in finding 10.
- Finding 7 is settled. `worn_types` is nowhere in `blood` any more.

## Wrong versions, part B

| Change | Result |
|--------|--------|
| R1 the fist also goes to the first member, 20 no text, 41 critical items in all games, 43 nobody is left | caught |
| R2 ground in the area of the giver, R4 at his place, R3 only from the backpack | **survived**, finding 9 |
| 21 always "got item", 22 text despite the option, 23 no word if full | **survived**, finding 9 |
| R5 and 24 no question for room, 26 the rest is lost | caught, by the test for D836 |
| 25 room only in empty slots | **survived**, finding 10 |
| 5 rapid shot with a melee weapon, 6 Tenser, 60 monk with armor, 65 shield and wisdom, 79 mask of the stars | caught |
| 72 effect of a launcher, 75 level for the stars | **survived**, finding 10 |
| 8 and 8b the key is taken or kept wrongly, 81 only from the first bag | caught |
| 27 order of the bags | survived, but nothing can depend on it |
| 10a, 10e, 10h random treasure, 85 random treasure in stores | caught |
| 11 and 12 best weapon, 45 equipped twice, 55 expiry an hour late, 59 the nameless one | caught |
| 14 containers are weighed once | caught by `area_loader_tests` |
| 40 arrows without a bow, 50 ability of the quick weapon | **survived**, finding 10 |
| 49 fists are found in the quick slots | survived; only a fist with another ability than 0 could show it |

38 changes, 25 caught, 13 survived, two of them (27 and 49) without a visible difference in ordinary games.
The numbers without R are those of the list of the test coder, who runs the whole list himself. The R ones are mine.

## Differences, part B

- True in C++ and answered sensibly: D876 with D895, D877, D896, D897, D898.
- Bags in bags are not searched, and a key goes from each bag of its owner: both as in C++.
- `World.load_treasure(nightmare)` has no caller yet. C++ takes the column from the option "Nightmare Mode" (`Interface.cpp:3206`). Whoever ports the options has to call it, and no comment says so.
- `respawn_nameless` does not refresh after `remove_equipping`. C++ does not either (`IniSpawn.cpp:607`).

## Checked and right, part B

- Random treasure with all its rows, dice, UP, gold and stacks; loading of creatures and containers; the first area with its order of slots; the best weapon for -1
- Attacks by weapon, stars, haste and rapid shot; armor class from dexterity and wisdom; failure of armor and shield
- Keys of the party in the order of its slots, rest, expiry of all actors in the area, the nameless one
- `has_room` agrees with `add` for the backpack: same slots, same order, same rule for merging
- Missing files: items stay or are dropped as in C++, the other hand counts as empty, a bag without a store is skipped
- The changed tests of T598, T607 to T609 and of the areas, spawns and party: the lines that were left out before are compared now. `container_tests` and `door_tests` only got files and services around the same assertions.
- The unchanged copy passes all 24 tests of `equipment_tests`. It has no changes after the review.

## Not checked, part B

- No C++ was built. The C++ side of findings 13 and 14 comes from reading.
- `blood check`, and most other test files of `blood/world`, were not run by me.
- The cost in finding 11 was not measured with archives of a real game, nor on a quiet machine.
- Only a part of the wrong versions of the test coder was tried again.
