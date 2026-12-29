# Review 1 of the slice "books" (e3d5e8e..bfa87e7)

"Ran" means a test or a wrong version of the code in my copy. "Read" means the source only. I built no C++; the C++ results come from the vectors in `world.txt` or from the source.
My probes are in `probe_tests.blood.txt`, the wrong versions in `mutate.sh` and `more.sh`, all beside this file.

Findings 1 to 4 have one pattern: Blood repeats a defect of C++, and the vectors and the spec ("are those of C++") lock it in. By the rule of the project each needs a D number, a C++ run, a Blood test and a row in the proposal, or a written reason why it is no defect.

## Findings

### 1. `impl` `spec`, high: a bonus for one level (0x200) takes the memorized spells of the next level
- Where: `blood/world/spellbook.blood:547` (`level == parameter1`), D902 in `proposal.md`, the lines `0x200` in "bonus slots that end".
- What: the opcode counts the level from 1. `FXOpcodes.cpp:2305` and `:2770` double the slots of the page `Parameter1 - 1`. When the effect ends, `EffectQueue.cpp:1377-1381` uses the page `Parameter1`. That is an error by one in C++, and Blood repeats it.
- Input: bg2, wizard book, three levels with 2 slots, 4 with bonus and 4 memorized spells each. An item with parameter 1 = 1 and parameter 2 = 0x200 comes off.
- Result: 4, 2, 4 spells are left. Right: 2, 4, 4. The first level keeps two spells without slots, and the second loses two for which it still has slots.
- D902 describes only a symptom. "Parameter 1 is the number of levels" is the normal case of the highest level. With `Parameter1 - 1` no page is added and nothing crashes at 17. Today Blood takes nothing away in that case, which is wrong too.
- How I know: ran the probe. With `level + 1 == parameter1` only the T671 vectors fail, so the vectors hold the defect.

### 2. `impl` `spec`, medium: each spell that a paladin of IWD2 learns gives him a slot
- Where: `blood/world/spellbook.blood:366-371`, C++ `Spellbook.cpp:541`.
- What: C++ tests `type == IE_SPELL_TYPE_SONG`, which is 3. In IWD2 the book 3 is that of the paladins, and the songs are 9. The comment in Blood names this mix-up and keeps it. D956 is the same kind of mistake (a number of one list compared with another list) and was corrected.
- Input: iwd2, one slot in each level, SPPR101 and SPWI102 learned with the class mask 8, not memorized.
- Result: 3 slots. Right: 1, as for the masks 2, 4 and 16.
- How I know: ran the probe. The vectors show it as well: `SPPR101 1 18 0 -1 = 1 3/0:2:`, but `SPPR101 1 14 0 0 = 1 2/0:1:`.
- The old `World.learn` could not reach this, as it used only the books 8 and 9 in IWD2. It is new in this slice.

### 3. `impl` `spec`, medium: when bonus slots end, spells go that still have a slot
- Where: `blood/world/spellbook.blood:554-564`, C++ `RemoveMemo`, `EffectQueue.cpp:1334-1347`.
- a) A negative bonus. In C++ `size_t diff = SlotCountWithBonus - SlotCount` turns -1 into a huge number, so the whole level goes. The comment in line 558 says so ("a negative bonus takes all of them in C++"), but there is no D number. Input: 2 slots, 1 with bonus, 4 memorized, the effect (-3, mask 1) ends. Result: 0 spells. Right: at least the 2 of the own slots stay.
- b) A normal bonus. The code takes as many spells as there are bonus slots, not as many as have no slot any more. Input: 1 slot, 4 with bonus, 3 memorized, the effect (1, mask 2) ends. 3 slots stay, so all 3 spells fit. Result: 2 spells. With the effect (3, mask 2) one slot stays, but the result is 0 spells and not 1.
- How I know: ran both. The vectors have b): `bg2 0 1 2` leaves `AB'` in the second level.
- a) is surely a defect. For b) somebody has to decide whether it is a rule of the game; if yes, the design should say so.

### 4. `impl` `spec`, medium: in IWD2 a known spell is learned again if its list has another level than its file
- Where: `blood/world/spellbook.blood:398-399`, C++ `Spellbook.cpp:475-480`.
- What: `FindSpellType` corrects the level, but the question whether the spell is known uses the level from before. The comment in C++ says what is meant: "only add memo and bail out if spell is already known". D903 has the same cause and repairs only the crash.
- Input: iwd2 with the lists of T670, SPWI201 (level 2 in the file, level 3 in the list) learned three times with the classes 0x60.
- Result: it is in the book 5, level 2, three times. Right: once.
- How I know: ran the probe. Vectors: `SPWI201 1 60 0 -1 = ... again 2 5/2:1:SPWI201.2.5,SPWI201.2.5,`, also `SPWI102 1 60 0 1` and `SPPR201 1 6 8000 0`.
- It needs a mask with several classes, as a mask with one bit does not ask the list.

### 5. `impl`, medium: BG2 sorts by the bytes of the names, C++ by the decoded text
- Where: `blood/world/spellbook.blood:428` and `:433-440`.
- a) `Tlk.entry` gives the bytes "in the encoding of the game". C++ compares `std::u16string` after `StringFromTLK`. The order differs in every encoding whose bytes are not in the order of Unicode: cp1250, and also SJIS, GBK and EUC-KR, for which the engine has files in `unhardcoded/shared`. Input: cp1250, SPWI101 has the name "Śa" (8C 61) and SPWI102 "Ła" (A3 61), learned in this order. Blood: SPWI102, SPWI101. C++: SPWI101, SPWI102, as U+015A is above U+0141.
- b) A text without the bit 1 in its kind is empty in C++ (`TLKImporter.cpp:390`). `Tlk.entry` still gives its bytes, and `name_text` does not look at `kind`. Input: SPWI101 "Aa", SPWI102 "Ba" with kind 0. Blood: SPWI102 first. C++: SPWI102 last.
- How I know: ran the Blood side of both, read the C++ side. The tests have only texts like "$36", so they cannot see it.
- The package has `gemrb.strings.decode`. If a) is to wait for WS-16, a `shortcut:` comment is missing.

### 6. `impl`, low: a creature file can make a rest allocate a lot of memory
- Where: `blood/world/spellbook.blood:317-330` (`fill`).
- What: the number of slots comes from the file (up to 65535) and is multiplied by the number of known spells, for a book that needs no memorizing.
- Input: a sorcerer with 65535 slots and 100 known spells in one level (1200 bytes of the file). `recharge_all` makes 6553500 memorized spells. With 2000 known spells it would be 131 million.
- How I know: ran it with 100, calculated 2000. C++ and the old `Spellbook.charge` do the same, so this is not new, but the brief asks for no such allocation.

### 7. `test`, medium: no test sees that `respawn_nameless` takes the bonus spells
- Where: `blood/world/spawns.blood:510`, `spawns_tests.blood` (T597).
- What: this is the only caller of `World.remove_equipping_effects`. With the old line `a.effects.remove_equipping(.None)` all 25 tests of `spawns_tests.blood` pass. The change of this caller is therefore not covered.
- How I know: ran it.

### 8. `test`, low: more wrong versions that all tests pass
I ran each with `spellbook_tests.blood`; a) and c) also with `levels_tests.blood`.
- a) `levels.blood:494`: `GA_` with a song in IWD2 goes to the innate book. The code is right (book 9, slot 1), but no test gives a song with `GA_` in IWD2.
- b) `spellbook.blood:382`: learning a spell without a file answers 1 and not 0.
- c) `levels.blood:510`: `RA_` does nothing when the abilities are taken away. In the vectors `GA_` has removed everything by then.
- d) `spellbook.blood:398`: a spell of level 0 is not found among the known ones. D903 has two such cases, but with both versions of the code they give the same result. A case that tells them apart: SPWI105 (level 0) in `listspll.2da`, classes 0x21, learned twice. Right is one known spell, and I saw that the code does it.
- e) `spellbook.blood`, `set_slots`: adding without wrapping at 16 bits. No vector has a negative or a very large count, neither for `set_slots` nor for `add_slots`, though effects with a negative parameter 1 reach them.
- f) `spellbook.blood:559`: a negative bonus takes nothing. No vector has one (see 3a).

### 9. `test`, low: an old comment, and the order in BG2 is still left out
- Where: `blood/world/levels_tests.blood:133`.
- What: it says that sorting by name is "stage 8, so only the content is compared". The slice has the sorting now. `in_order` still sorts the names in the five lines "two" of "kits", so a wrong order there stays hidden. With `world.texts` set they could be compared as they are.
- How I know: read.

### 10. `impl`, low: a field without a use
- Where: `blood/world/actor.blood:99`, `Spellbook.innate`.
- What: nothing reads or writes it. `BookRules.innate` has its task now.
- How I know: searched all `.blood` files.

### 11. `spec`, low, older than this slice: a short rest gives no spells back
- Where: `blood/world/rest.blood:421`.
- What: the comment says "as C++ finds none". That is a defect of C++: `Actor.cpp:9346` means "allow any (including innates)" and sets the mask `~0`, but a set bit forbids a book. Blood keeps the result without a D number. `Spellbook.find_used` now exists, so it can be done right.
- How I know: read. It is outside of the diff, so decide whether it belongs here.

## Checked and right
- D900, D901, D903, D904 and D905 are real defects of C++, and the choices are sensible. For D903 see also 4, for D902 see 1.
- T610 with D901: the two lines 851 and 852 are compared in full, with one entry added after a check that Blood does not have it. I printed the lines 850 to 853: step 851 fills the innate book, which knows nothing, 852 only asks, and 853 changes a book. The exception hides nothing else.
- The vectors with a hash for each 100 lines still cover every line. The 35 cases of "learning spells in iwd2" are read from the file, and their number is checked.
- Line by line against C++: books and masks for numbers of spells in all games, the order of the search, limits of `memorize`, `spend` with `DepleteLevel`, `use_up_highest`, `find_used`, `recharge*`, `fill_from_known`, `forget*`, `clear_bonus_slots`, `add_ability_slots`, the header for the action bar, shared entries, and when a chosen list ends.
- Kinds of spells and their books, level 0, kinds above 5, songs in games without a book for them.
- The callers in `stats`, `rest`, `actor_loader`, `levels` and `spawns` use the new functions, and I found no other old path. `FS_` no longer forces an innate spell to be memorized, which changes nothing, as it is forgotten at once.
- The `shortcut:` comment about `FA_` and `FS_` is right: only the message is missing.
- Missing books, levels, indexes, spell files and actors give 0, false or nothing. I found no endless loop.
- No file of stage 9 was changed.
- All 18 tests of `spellbook_tests.blood` pass, also `levels_tests` (12) and `spawns_tests` (25) with the wrong versions named above.

## Not checked
- The C++ generator was not built or run, so I trust that the vectors come from it.
- The whole suite, `blood check` for everything, and `rest_tests`, `stats_tests` and `actor_loader_tests`, which I only read in part.
- `spells.blood`, except `book_of_spell` where the books use it.
- Real game files.

## Decisions after this round

- Finding 1: the level of 0x200 counts from 1 when the effect ends, as when it is applied. This replaces the text of D902.
- Finding 2: in IWD2 only the innate abilities and the songs (book 9) bring their own slot. New D number.
- Finding 3: when bonus slots end, a level keeps as many spells as it has slots without them, and never fewer than fit into its own slots. A negative bonus takes nothing. An effect with a mask gives back `parameter1` slots, one that doubles all bonus slots of the level, and effects that end together are added up first. `RemoveMemo` stops when the spells fit into the own slots, so this is what C++ wants. New D number.
- Finding 4: whether a spell is known is asked with the level from the list. New D number, with the same cause as D903.
- Finding 5: names are compared as decoded text, and a text without the bit 1 of its kind is empty.
- Finding 6: stays as in C++. It needs a broken file, and is an accepted limit.
- Findings 7, 8 and 9 go to the tests. Finding 10: the field goes.
- Finding 11 (short rest) is older than this stage and not changed here. The user decided on a separate change, noted under "Open points" in `migration/blood/ws-11-world.md`.
- Finding 3, corrected after the fix: a doubling that ends halves the slots of the level instead of taking all bonus slots, as a priest would lose the spells of the bonus for wisdom too. The effects that end are undone from the last to the first.
- For WS-12: `fx_bonus_priest_spells` with 0x200 adds parameter 1, although its comment says that it doubles, and `fx_bonus_wizard_spells` with 0x200 has no `return` and also adds to the tenth level. Both are defects of the opcodes. Blood doubles the one level.
- Finding 3, corrected again before the code: the bonus for the ability is added after all effects (`Actor.cpp:2767` and `:2875`), so it is taken off before the effects are undone and added again afterwards. Accepted limit: if a doubling ends and a later effect of another item stays, the half is too small by a part of that effect.
