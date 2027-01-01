# Review 2 of stage 2, `ws-12-effects`

State: the diff `612cca5ef..29f99070d` (the corrections of round 1), the code that it touches, and the rules that round 1 names as not tried, read against `FXOpcodes.cpp`, `EffectQueue.cpp`, `Inventory.cpp`, `Item.cpp`, `Interface.cpp` and `Actor.cpp`.
Nothing was built or run: all findings come from reading. The open points 30 to 73 are no findings.

Blood files without a folder are below `blood/fx/`. `FX` is `gemrb/plugins/FXOpcodes/FXOpcodes.cpp`, `EQ` is `gemrb/core/EffectQueue.cpp`.

## Findings

No finding is high, and none is medium.

### 1. `test`, low: no test has two effects with the bit against stacking whose handler refreshes the target

- `queue.blood:81` and 144, `has_to_wait`. C++ EQ:1251. The tests of the bit (`effect_queue_tests.blood:611`, 728) only use the fatigue, whose handler never refreshes.
- Since the corrections the second of two waiting effects starts inside the nested refresh of the first, see "Two effects that wait" below. By reading the result is right, but nothing holds it in place.
- For a player: nothing today.
- Right: one case with two delayed `Item:Remove` of one source with the bit and three things of the name. One is left. And a sentence under the open points.

### 2. `test`, low: the vectors of the things take the base number of attacks over from before

- `opcode_things_tests.blood:586` and 595, `has_both`. FX:3743, `Inventory.cpp:344` to 352.
- Where a magic weapon for a time ends and the off hand has a thing of the same name, the test writes the old base number of attacks into the world before it compares. The comment explains the difference, but a wrong number of Blood in this refresh would not show. All other values of the line are still compared.
- For a player: nothing known, only the coverage is missing.
- Right: ask in the case "magic" of the test of D1161 for the attacks too.

### 3. `test`, low: the refusal of a delayed magic weapon has no test

- `things.blood`, `create_magic_item`, the branch `needs_free_hand`. FX:3721 to 3729.
- The test of D1160 makes only `WSWORD` with a free hand. A delayed weapon for two hands beside a shield is made and taken again inside of a refresh. By reading it is right: the entry has ended, and `NotApplied` keeps it so.
- Right: a case with `WTWOHAN`, a shield and the timing 4: one text, no weapon, and the effect is gone.

### 4. `spec`, low: a decision says that no file can have the nested case

- `proposal.md:143`: "C++ runs the same entry again, for which no file can have been made". The row of D1161 says that it is the end of each magic weapon for a time, so usual spells reach it. The sentence fits only D1160.
- Right: correct the sentence.

### 5. `spec`, low: the text of Rule 2 describes another solution

- `design.md:663`: `create_magic_item` "ends its entry in the list with `keep`" and "takes its own timing back before `becomes`". The code calls `end_entry(…, true)`, which ends a copy. `fx` never loses its timing, and the mark `is_over` lets the entry take the new one.
- Right: correct the sentence.

## The corrections

| Number | By reading |
|---|---|
| D1158 | right. `dispel` excludes its own entry by its number, so the early end changes nothing there. Without a magic weapon, or if it stays, the entry ends with `NotApplied` as before |
| D1159 | right. `Color::FromBGRA` (`RGBAColor.h:73`) reads blue from the highest byte, then green, red and alpha. Only things with the flag for a glow use it (`Item.cpp:97`) |
| D1160 | right, also if the slot had another magic weapon, whose end refreshes as well: the entry ends before the first change |
| D1161 | right. Without a thing of the name the entry ends as before |
| D1150 | `apply_effect_item` uses the common function now and does the same as before |

- **Amount 0:** for `create_magic_item` it is the number of charges, for `remove_item` the usual sound, for `dispel` the kind 0. None of them changes the order. A delay of 0 is one tick.
- **Timings 0, 1 and 9:** the effect works before it joins the list and has the number 0, so `end_entry` finds no entry, and a nested refresh does not meet it.
- **Timing 3:** it becomes 0 before the handler. `becomes` sees this 0, as `end_entry` changes only its copy, and the entry takes the timing 4 of the removal through `is_over`.
- **Timing 4:** it becomes 1, and `becomes` gives `NotApplied`. The weapon stays for good, as in C++.
- **Timing 7:** the queue has ended the entry already. `end_entry` without the mark makes the end final, which `dispel` and `remove_item` want anyway.
- **Nested:** an inner `apply_all` copies the ended entry, does nothing with it and writes it back with its mark. `clean_up` runs only in `tick.blood`, never in a refresh, so the entry is still there for the outer one.
- **Caller of the game:** the end of a magic weapon is `Item:Remove` with the timing 4 in the refresh of the wearer. The test of D1161, case "magic", takes this way from `Item:CreateMagic` on.

### Two effects that wait

A and B have one source, one opcode and the bit, and both begin in the same refresh. A ends its entry before it changes things. The nested refresh passes over A, `has_to_wait` finds no live effect before B, and B works there.

- Without the nesting B works as well, in the same refresh: A has ended (`Item:Remove`, `DispelEffects`, `ApplyEffectItem`) or has another opcode (`Item:CreateMagic` with an end) when the outer loop comes to B. The same holds in C++ (EQ:1251 and 1267).
- So B works once in both cases, only earlier. The outer loop then finds it ended, or as a removal that waits.
- `Item:CreateMagic`: B takes the slot while A puts its weapon on. A goes on with what is in the slot then, and its removal waits beside that of B, as it does one after the other.
- `DispelEffects`: B rolls before A, so the random numbers change places. Both roll for the same effects.

Right as it is.

## Do the tests undo or leave out too much?

- **D1158**, `dispelled_twice`: only with the timing 4, a weapon that has gone and a refresh, and it asks first that Blood has rolled once for each effect. The test with the 40 cases calculates its wanted lines from a copy of the dice.
- **D1159:** each line has to hold the wrong color of C++ before it is replaced. The colors come from the picture.
- **D1161:** the loop takes one more thing only for each one that refreshes its wearer, and asks first that Blood took no more things than there are effects. Finding 2 is the one place that hides a value.
- **Lasting states with a delay:** the transparency is left out, as it counts the refreshes. The vectors without a delay compare it.
- **Permanent slowness with haste:** the test compares with somebody without haste, and asks for the speed and the attacks in numbers.

## Rules of round 1 that were not tried

Read again, no finding:

- **T772:** `set_modal` takes the spell back only if the new state is none, the old one was another, and a live `ModalStateCheck` is there (`Actor.cpp:6603` to 6613). The six cases of the test have each of these.
- **T773:** `add_equipping` begins with the base and without spell states (`Actor.cpp:2669` to 2699, 2705). It does not reset the armor class, the chance to hit, the icons and the bonus slots, but the refresh behind it does, and no handler leaves a trace of them in the base or in its effect.
- **T774:** `is_kept` is asked again for each one.
- D1020, D1023, D1025 to D1029, D1031, D1035, D1037 to D1039, D1041, D1042, D1153 to D1157.
- The seven eyes, all cures, damage, the kinds of death, raising, special healing, turning, the dice of blindness, luck and charisma, morale, lore, spell failure, alchemy, spell duration, the immunities.
- Sex, ids, names, experience, and the sides, the limit and the mark of summoned creatures.

## Wrong versions

15, not run: `.e2e-first/ws-12-effects/mutants-stage2-2.txt`. Each old text occurs once in its file at `29f99070d`, each name of a first test exists, and none has the old text of one of round 1.
By reading the tests should catch all. The least certain is `c10` (a body that may not fall apart): it shows only if a line of the deaths has the kind of damage or the pieces.

There is none for `Item:CreateMagic` without an early end (D1160): it has no end and could fill the memory. `c03` tries the other half of that correction.

Rules without a wrong version:

- D1020, D1027 to D1029 (but for the invisibility), D1031, D1039, D1041, D1042, D1044, D1153 to D1157
- all cures but that of the invisibility, petrification in IWD2
- damage (fists, invulnerable, the trigger), raising in another area, turning
- the dice of a blindness, of luck and of charisma, morale, lore, spell failure, alchemy, spell duration, the immunities
- sparkles, sex, ids, names, portraits, scripts, experience, `put_away`, the sides and the arrival of summoned creatures, `unsummon`

## Not checked

- Whether the wrong versions compile, and which ones the tests catch.
- The corrections in a run of C++ or Blood, and the new vectors against a new run of the generator.
- `SetColor`, sparkles, portraits, scripts in a slot (D1044), `Actor::Turn`, `World.damage` and `World.die` were not compared with C++ again.

## Verdict

Clean for this stage: nothing high. The five findings are gaps in tests and two sentences, for the open points.

## The run of the wrong versions

Added by the orchestrator: 14 of 15 caught. `c08` survived, against the expectation above.
