# Review 2 of the slice "books" (ec83ae7)

"Ran" means a test, a probe or a wrong version of the code in my copy. "Read" means the source only. I built no C++. The C++ results come from the vectors, or from the source where I say so.
The probe is `probe2.blood`, the wrong versions are in `mut2.py` and their results in `mut2.out`, all beside this file.

## Findings

### 1. `impl` `test` `spec`, major: a sorcerer loses all spells but one when bonus slots end
- Where: `blood/world/spellbook.blood`, `take_bonus`, `let kept = max(slots, left + bonus)` and `truncate(kept)` (lines 570 to 572). D907 in `proposal.md:73`.
- What: a book that needs no memorizing holds each known spell once for each slot (`fill`, line 321), so 3 known spells with 3 slots are 9 memorized ones, in the order AAA BBB CCC. `take_bonus` compares the slots of the level with the number of all 9 spells and keeps only the first ones. They are all the same spell.
- Input: bg2, wizard book with `sorcerer = 2`, 2 own slots and 1 bonus slot, SPWI101, SPWI102 and SPWI103 known, then `recharge_all`. The effect (parameter 1 = 1, parameter 2 = 1) ends.
- Result in Blood: 2 memorized spells, SPWI103 twice. SPWI102 and SPWI101 cannot be cast any more until the next rest.
- Right: 6 spells, each of the three twice. A rest without the item gives just that.
- C++: `RemoveMemo` takes min(3 - 2, 1) = 1 spell, so 8 stay and all three can be cast (from the source).
- A doubling is the same: 3 own slots, doubled to 6, 18 spells. When (1, 0) ends, 3 copies of one spell stay. Right is 9. C++ takes 3 and keeps 15.
- So the rule of D907 makes this case much worse than C++. It is the usual case of a sorcerer or a bard of IWD2 who takes off an item with bonus slots. Until now only `respawn_nameless` calls the function, but the slots of the inventory will.
- No test, vector or line of the design has a book without memorizing for T671. The text of D907 ("a level keeps as many spells as are left then") does not name it either.
- How I know: ran the Blood side of both, read the C++ side.

### 2. `impl` `test` `spec`, minor: a level that got no bonus slot loses its spells
- Where: `blood/world/spellbook.blood`, `take_bonus`; in the tests `FEW_LEFT` (`"0 1 ff"`, `"0 2 ff"`, `"0 4 ff"` and the same for book 1), and the comment "the spell goes only if a number is taken away" in the third D907 test.
- What: the opcode gives nothing to a level with 0 own slots (`add_slots` returns, as `SetMemorizableSpellsCount` in C++). `take_bonus` takes the number away all the same: `left` is 0 - 1 = -1, which is below 0, so all spells of the level go. C++ stops at `diff == 0`.
- Input: bg2, a level with 0 slots, 0 with bonus and 3 memorized spells, as a creature file can have it. The effect (1, mask of this level) ends.
- Result: 0 spells. Right, and C++ (`[bonus slots with few of them left]`, line `0 1 ff`, fourth level): all 3 stay.
- The code does not agree with itself: if a doubling (9, 0) ends for the same level, all 3 stay.
- The same cause: 2 slots, 2 with bonus, 4 memorized, (1, mask) ends. Blood keeps 2, and C++ keeps 4, as there is no bonus. The level 17 (index 16) too: the opcodes stop before it (`j < MAX_SPELL_LEVEL`, 16), but `take_bonus` does not. There it matters only if the level has more spells than slots.
- The tests list these lines as D907, but D907 is "spells go that still have a slot". Here it is Blood that takes spells and C++ that does not. So the exception hides another difference, which has no D number. Either the level is left alone, or proposal and design have to name this case with a reason.
- How I know: ran the probe, and compared with the vectors.

### 3. `test`, minor: no test sees that a chosen list ends in `take_bonus`
- Where: `blood/world/spellbook.blood:573` (`book.chosen = []`), `spellbook_tests.blood`, the D901 test and "a chosen list and changes of the book".
- What: without this line all 49 tests of `spellbook_tests.blood` pass. The D901 test asks `spell_list` without a chosen list, which is made anew each time and cannot be old. The test of the chosen list has 19 changes, but not `RemoveEquippingEffects`.
- Input for a test: SPWI101 and SPWI102 memorized in 1 own slot and 1 bonus slot, `choose_spells([SPPR101])`, then the effect (1, 1) ends. Right: the list is [SPWI101]. With the wrong version it is still [SPPR101].
- How I know: ran the wrong version `list_stays`. The input is thought out, not run.

### 4. `spec`, minor: "None is lost" in the design is not true for the known limits
- Where: `openspec/changes/ws-11-world/design.md:1103` ("Known limit").
- What: the first limit does lose spells that still have a slot. 2 own slots, doubled to 4 by item 4, and 2 more by a later item 5, 6 spells. Item 4 ends: 3 spells stay, but the next refresh counts 4 slots.
- The second limit names only an item that raises the ability. One that lowers it goes the other way: 2 own slots, 1 from the item, and 1 for the lowered wisdom instead of 2, so 4 slots and 4 spells. It ends: 3 stay, but the next refresh counts 4.
- The limits themselves are decided. Only the sentence is wrong, or it has to say that it means the second limit with a higher ability.
- How I know: ran the first, calculated the second.

### 5. `test`, minor: an old comment, and fields that nothing reads
- Where: `spellbook_tests.blood:50 to 54`.
- What: the comment at `world_texts` says "The world has only the bytes so far and not the encoding, so `text` is not used yet (finding 5 of the first review)". It is the other way round: the function returns `text`, and nothing reads `kind` and `bytes`.
- So the tests for CP1250, SJIS, missing texts, line feeds and tags check only the order of texts that the test itself wrote down as decoded. Decoding, tags, line feed and the bit of the kind are not tested here. The design leaves them to WS-16, which is fine, but the names of the tests and the comment say more.
- How I know: read.

## The findings of round 1

| Finding | State |
|---|---|
| 1 (D902) | settled. Code, both C++ runs, test and row agree |
| 2 (D906) | settled. `learn_like_cpp` sets the slots by itself and could hide a return of the defect, but three other tests fail then (ran) |
| 3 (D907) | settled for books that memorize. New with the fix: findings 1 and 2 |
| 4 (D908) | settled, also for a spell of level 0 |
| 5 (names) | settled as decided, with the old comment of finding 5 |
| 6 | stays, as decided |
| 7 (`respawn_nameless`) | settled: the old line fails T597 now |
| 8 a) to f) | settled: a), b), c), d) and f) fail now with a wrong version (ran), e) has the vectors "counts of slots that wrap" (read) |
| 9 (order in BG2) | settled: a wrong order fails T600 now |
| 10 (`innate`) | settled, the field is gone |
| 11 (short rest) | noted under "Open points", with a comment in `rest.blood` |

## Checked and right

- `blood test blood/world/spellbook_tests.blood`: 49 of 49 pass.
- 20 wrong versions, one at a time. 19 fail in at least one test; `list_stays` passes (finding 3). Those for the bonus slots: undoing from the first to the last, halving the bonus for the ability too, the bonus for the ability in a level without slots, a mask with 0 that does not double, no lower limit of the own slots, and `bonus_at` without the question for the first level.
- The rule for one item and a book that memorizes: undoing from last to first is the exact opposite of the opcodes, also with negative numbers and several effects, if the level has own slots. Halving is exact then, as the slots were doubled before. Rounding matters only for the known limit.
- Both books of IWD2: 0 belongs to the bards and 1 to the clerics, each with its own ability, and no two classes share a book.
- `assert_but` asks that each named line exists once and really differs, and compares all others in full. The two lines of D901 in T610 are checked too. The only lines with a wrong reason are those of finding 2.
- `ApplyClabEntry` and `Actor::LearnSpell` against `use_ability`: GA_, FA_, FS_, RA_ and AP_, given and taken away.
- `learn_spell`, `add_known`, the order of names, copies, numbers of spells, casting and recharging against `Spellbook.cpp`, branch by branch. The value 128 for spells that are not copied is `NoClone`.
- D900 to D908 have a row, a C++ run and a test each.

## Not checked

- The C++ generator was read, but not built or run.
- The whole suite, and `blood check` and `blood lint` for all files. Of `levels_tests`, `rest_tests`, `stats_tests` and `spawns_tests` I ran one or two wrong versions each and read only the diff.
- `actor_loader_tests` was not run. The D958 change in `bmp_tests.blood` was only read.
- The opcodes themselves (WS-12) and real game files.

## Decisions after this round

This was the last round. The fixes are checked with tests and wrong versions, not with another review.

- Finding 1: a book that needs no memorizing (the mask `sorcerer`) keeps for each spell as many copies as the level has slots left, the first ones. Part of D907.
- Finding 2: a level whose slots with bonus are not above its own slots has nothing from the item, so nothing is taken. C++ also stops when both are equal. This covers a level without any slot, a negative bonus and level 17.
- Finding 3: a test for the chosen list of the action bar.
- Finding 4: the text on the known limits says that a spell that has a slot can go in both cases.
- Finding 5: the comment is corrected, and the fields that nothing reads go.
