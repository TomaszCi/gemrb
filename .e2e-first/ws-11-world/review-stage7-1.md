# Review 1 of stage 7 (combat, damage, death), `ws-11-world`

Verdict: not clean. Two wrong results in the code, one open decision about signs, and 45 wrong versions that no test notices.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. "Ran" means a wrong version or a small test in a copy of the tree, "read" means only the source. No C++ was built, so every C++ result below comes from reading or from the committed vectors.
The unchanged copy passes: 72 of 72 tests in `combat_tests`, `attack_tests`, `damage_tests` and `death_tests`. I did not repeat the full run of 891 tests, `blood check` or `blood lint`.

## Findings

### 1. `impl`, high: `lucky_roll` has the wrong default flags

- `combat.blood:86`: `flags: u32 = 0`. C++ `Scriptable/Actor.h:1033`: `ieDword flags = LR_CRITICAL`. `design.md` has the same mistake in the signature.
- Calls that rely on the default: mirror images (`damage.blood:113`, `Actor.cpp:4376`), disrupted spells (`damage.blood:405`, `Actor.cpp:4183`), concealment (`attack.blood:318`, `Actor.cpp:7541` and `7543`). The dice of sneak attacks pass 0 in C++ too and are right.
- Case (ran): 3 images, luck 2, seeds 1 to 100. The die is 1 in 19 of them, where C++ hits the real one. The port hits it 0 times, so an image always takes the blow.
- Correction: the default `LR_CRITICAL`, in `design.md` too. Ran: the case above is then right, and all stage 7 tests still pass. So no vector has luck at these calls. Add one for each of them.

### 2. `impl`, medium: healing is lost under the armor spell of PST

- `damage.blood:445` to `456`. A damage below 0 goes as a huge number into `lower_parameter3`. The points fall to 0, `left <= 0` returns (0, 0), and nothing heals.
- Case (ran): PST, 30 of 60 hit points, the spell with 20 points, damage -5. Without the spell the actor has 35, with it 30. The same for `Set` to 40 hit points: 30 instead of 40. C++ `Actor.cpp:7772` heals (read), as it leaves the amount alone. D913 does not cover this.
- Correction: use the points only if `damage > 0`.

### 3. `spec`, medium: products below 0 without a sign are handled in two ways

- `damage.blood:100` copies the missing sign of `Actor.cpp:4357` (MOD_PERCENT). Case (ran): -10 percent of 60 hit points does 42949666 damage and kills instead of healing 6.
- `combat.blood:774` divides with a sign, where `Actor.cpp:3252` (AdjustSaveVsSchool) does not. Case: a modifier of -60 with 50 percent for the school, so that the sum is below 0. C++ succeeds (read), the port fails (ran). No D number names this.
- Correction: list both as one difference, with a sign in both. The committed vectors reach MOD_PERCENT (d03 is killed), so the test has to undo it there.

### 4. `test`, medium: `fight_events_text` drops every message over a head

- `fights_tests.blood`, `fight_events_text`: a message with `over_head` is skipped. With another text in either WeaponIneffective message all tests pass (ran: c42 at `combat.blood:735`, d46 at `damage.blood:502`).
- Correction: one test for each place that looks at text, speaker and `over_head`, with feedback on and off.

### 5. `test`, medium: rounds and the end of an attack are not covered

- Half attacks (a05, a06, `attack.blood:98` and `100`): T602 passes if they are ignored, so no attacker there has an odd number of halves, or none at all. Wanted: 3 halves over two rounds, and an actor with a base of 0.
- States that are never set before: the second round before `stop_attack` (a04), the modal state (a09), and an effect `State:Invisible` with parameter 2 = 1 and improved invisibility (a08).
- A target in a sanctuary, which D925 covers (a16), and two calls in one tick when the next attack is long due (a13).

### 6. `test`, medium: `respawn_nameless` does not test what stage 7 added

- `spawns.blood:487` and `506`. Without `die` (o10) and without `resurrect` (o11) all of `spawns_tests`, `equipment_tests` and `death_tests` pass.
- Wanted: the final fight with `Transcendent_Final_Speech` set, and a nameless one who is dead by his stats.

### 7. `test`, medium: rules of a death without a test

- A killer in another area (x04, D925 `death.blood:92`). The D925 test has the dead in no area, not the hitter elsewhere.
- The body where nobody sees it (x17), things that vanish on core difficulty (x21: the vectors have the options 3 and 4, the limit is at 2), a dead actor with a current action (x25, x38), the flag IF_FROMGAME after a resurrection (x33).
- The controllable as killers (x16), pieces of somebody with exactly EA_GOODCUTOFF (x20), more than one line of an Icewind Dale (x37), a dying silenced actor with a line (o04), a talk that is over (x26).

### 8. `test`, low: other wrong versions that pass

- Attack values: IE_DAMAGELUCK (c02), a target under the ground (c08), magical armor and shield (c13, c14), the feat for shields (c15), a weapon of kind 6 (c17), a shield against a weapon that ignores armor (c18), a ranger in medium armor (c22), an enchantment equal to the limit (c28), the option for sneak attacks without `sneakatt.2da` (c38).
- Attacks: favourite weapons at the same count and at 65535 (a10, a11), the die for a weapon that breaks (a31), a projectile number that is too high (a37), a weapon without charges for the day (a41).
- Damage: a second hitter (d12), a shell without its state (d22), base and modified hit points that differ when a blow stuns (d24), a spell name that is left over (d33), iron skins against +5 (d41).
- Earlier files: two rows for one kind of damage (o06), two names for one projectile (o07), base and modified bits that differ in `change_base_bits` (o09).

### 9. `impl`, low: an armor spell that is used up exactly stays

- `damage.blood:453`: `if left > 0`. D913 says that the spell ends when its points are used up. With 20 points and a damage of 20 it stays with 0 points until the next blow. The test for D913 expects this (`armor_effect(0)`). A shell that breaks exactly (D912) ends at once.
- Correction: end it at 0 points, or say so in D913.

### 10. `impl`, low: one WeaponIneffective message has no speaker

- `damage.blood:501` has none, `combat.blood:734` has the attacker. C++ calls the same function on the attacker in both (`Actor.cpp:9719` and `7835`). `events.blood` says that PST chooses its text by the speaker. Read only. Correction: add the speaker.

### 11. `spec`, low: Dead Truce and the token of PST make the target easier to hit

- `combat.blood:318` and `321` add 4 and 3 to an armor class where a higher number is worse, as `Actor.cpp:7331` and `7335` do. This is the reason for D915, but these two are not listed. Read only. Decide: list them, or say that they are kept.

### 12. `impl`, low: two small differences without a number (read only)

- `attack.blood:179`: a swing count of -2 plays nothing, where C++ plays the first attack sound again. Silent until stage 8 has the sounds.
- `damage.blood:302`: a healing shows its amount with the sign, where C++ prints it as an unsigned number. The port is the better one, so an entry in the list is enough.

## The 35 failures of the first run

I agree that they were defects of the tests, for the causes that I could check:

- `area.pro` really has a shake of 16573, PTF_TIMELESS and PEF_NO_TRAVEL (bytes read). `with_its_file` hides no wrong `timeless` in general: a35 and a36 are killed.
- `GetFist` keeps FIST after one game without the table (`GameData.cpp:793`), and `AddAction` sets IF_ACTIVE (`Scriptable.cpp:384`).
- The rules behind the undone differences are still tested: c30 (D918), c31 to c33 (D834), c19 (D915), c36 (D919), and d25 to d27 (D910) are all killed.
- `with_missing_cures` adds text only for an opcode that the game does not know.
- Not checked against C++ line by line: `give_like_cpp` (D897) and the options of `defaults.ini`. The one helper that hides too much is `fight_events_text` (finding 4), which is not among those causes.

## The two candidates in C++

- `EffectQueue.cpp:2036`: **keep, without a number.** An effect with 0 is for all melee weapons and one with 4 for fists, so a monk's fist should get both, and ranged weapons ask for no kind. A strict comparison also breaks a committed vector (o01 is killed).
- `Actor.cpp:4357`: **list as a difference**, with a sign, together with finding 3.

## Not checked

- `CopySelf` was compared with `copy_actor` by reading, but not the constructor of `Actor`.
- `ID_Alignment` and `ID_ClassMask` were compared by reading. Names longer than 32 bytes were not looked at beyond the vectors.
- The sounds of D921 and D922 are silent until stage 8, so nothing here tests them.
- 24 versions of the prepared list (d29 to d31, d35, d40, d42, d43, d48 to d50, x01, x02, x05, x10, x13, x18, x19, x22, x28 to x30, x36, x39, o14) were not run, to save time. Round 2 can take them from `list.py`.

## Wrong versions

166 ran, one at a time: 116 killed, 50 survived, of which 5 are equivalent and 45 need a test. All of them compile. Survivors of the four new files ran against further test files too: those of `combat`, `attack` and `damage` against all four, those of `death` against `death_tests` and `damage_tests`.

| Name | Wrong version | Result |
|---|---|---|
| c02 | combat: the luck of damage does not count | **survived** |
| c03 | combat: luck can make a critical hit | killed |
| c04 | combat: only ones are no 1 with luck | killed |
| c05 | combat: behind: one step to each side | killed |
| c06 | combat: range without the circle of the attacker | killed |
| c07 | combat: the improved invisibility does not count | killed |
| c08 | combat: who is under the ground can be seen | **survived** |
| c09 | combat: matches_ids: the dead are not GEN_DEAD by their state | killed |
| c10 | combat: bonus_against: half an alignment is enough | killed |
| c11 | combat: bonus_against: no default of 2 | killed |
| c12 | combat: further hated races count one too much | killed |
| c13 | combat: magical armor has the full penalty | **survived** |
| c14 | combat: a magical shield has the full penalty | **survived** |
| c15 | combat: the feat for shields does not help | **survived** |
| c16 | combat: the second kind if both are resisted alike | killed |
| c17 | combat: kind 6 is crushing or slashing | **survived** |
| c18 | combat: a bypass of armor leaves the shield | **survived** |
| c19 | combat: D915: the wrong sign of C++ | killed |
| c20 | combat: D916: the wrong sign of C++ | killed |
| c21 | combat: dexterity is lost without a backstab multiplier | killed |
| c22 | combat: a ranger fights with two weapons in medium armor | **survived** |
| c23 | combat: D917: the bonus of the right hand also for the left | killed |
| c24 | combat: a magic weapon needs stars | killed |
| c25 | combat: the state for better critical hits of PST gives 2 | killed |
| c26 | combat: rapid shot: the later attacks are not better | killed |
| c27 | combat: the hands of an enchantment are exchanged | killed |
| c28 | combat: an enchantment bonus for equal enchantments is lost | **survived** |
| c29 | combat: a backstab from everywhere (place rule out) | killed |
| c30 | combat: D918: the place matters without the feature | killed |
| c31 | combat: D834: five levels more are needed | killed |
| c32 | combat: D834: nobody dodges | killed |
| c33 | combat: D834: the immune are hurt | killed |
| c34 | combat: the costs of the special attacks are exchanged | killed |
| c35 | combat: D920: the spell stays | killed |
| c36 | combat: D919: * is a spell | killed |
| c37 | combat: the malus of a sneak attack one level early | killed |
| c38 | combat: a sneak attack without a table has one die less | **survived** |
| c39 | combat: no spell for dirty fighting | killed |
| c40 | combat: critical hits multiply the dice of sneak attacks | killed |
| c41 | combat: no pause for a weapon that does nothing | killed |
| c42 | combat: another text for a weapon that does nothing | **survived** |
| c43 | combat: saves are rolled again each time | killed |
| c44 | combat: the kind of the last throw does not matter for the message | killed |
| c45b | combat: the litany also for opcode 45 | killed |
| c46 | combat: a silenced paladin helps | killed |
| c47 | combat: D924: the kit of the target | killed |
| c48 | combat: dwarves: only resistance 0 | killed |
| c49 | combat: taming needs 10 | killed |
| a01 | attack: a pause during a pause | killed |
| a02 | attack: the pause does not select the member | killed |
| a03 | attack: a member remembers its attacker | killed |
| a04 | attack: stop_attack keeps the second round | **survived** |
| a05 | attack: half attacks never count | **survived** |
| a06 | attack: rats attack too | **survived** |
| a07 | attack: the trigger comes also if he stays invisible | killed |
| a08 | attack: the improved invisibility is not weakened | **survived** |
| a09 | attack: an attacker keeps the modal state | **survived** |
| a10 | attack: favourites change places at the same count | **survived** |
| a11 | attack: the count of a favourite has no limit | **survived** |
| a12 | attack: a round ends one tick early | killed |
| a13 | attack: two attacks in one tick | **survived** |
| a14 | attack: IF_STOPATTACK does not stop | killed |
| a15 | attack: an attack on the party is none | killed |
| a16 | attack: D925: a sanctuary can be attacked | **survived** |
| a17 | attack: IWD2: the left hand has the attack before the last | killed |
| a18 | attack: the check of a berserk after 2 | killed |
| a19 | attack: luck makes the initiative slower | killed |
| a20 | attack: the wrong round between two attacks | killed |
| a21 | attack: the illusion of kind 2 hits | killed |
| a22 | attack: smite evil stays | killed |
| a23 | attack: blind fight does not help | killed |
| a24 | attack: the critical bonus of the style is lost | killed |
| a25 | attack: IWD2: criticals in spite of SPECF_CRITIMMUNITY | killed |
| a26 | attack: large creatures: the other damage bonus is lost | killed |
| a27 | attack: a 1 can hit | killed |
| a28 | attack: equality hits | killed |
| a29 | attack: the eye of the sword allows a critical miss | killed |
| a30 | attack: the threshold of a critical miss one lower | killed |
| a31 | attack: two of ten weapons break | **survived** |
| a32 | attack: no new weapon after one broke | equivalent: `break_item` has chosen the best melee weapon already (`inventory.blood:927`) |
| a33 | attack: the invulnerable of IWD2 are hurt | killed |
| a34 | attack: the power 0 of a weapon effect stays | killed |
| a35 | attack: the wrong projectiles are timeless | killed |
| a36 | attack: all projectiles are timeless (thrown weapons too) | killed |
| a37 | attack: a projectile number that is too high has no name | **survived** |
| a38 | attack: the immobile use their weapon | killed |
| a39 | attack: monk fists get no effects of their own | killed |
| a40 | attack: the screen shakes for strangers | killed |
| a41 | attack: a weapon without charges for the day works | **survived** |
| d01 | damage: bodies fall apart in spite of DISABLECHUNKING | killed |
| d02 | damage: members burst on normal difficulty | killed |
| d03 | damage: percent with a sign (candidate of a defect of C++) | killed |
| d04 | damage: the bonus against creatures also for set and percent | killed |
| d05 | damage: the last kinds of damage do not add up | killed |
| d06 | damage: poison never finds mirror images with the flag | killed |
| d07 | damage: mirror images the other way round | killed |
| d08 | damage: less damage on easy is suppressed too | killed |
| d09 | damage: poison bursts bodies | killed |
| d10 | damage: bursting starts one point later | killed |
| d11 | damage: members burst at 19 | killed |
| d12 | damage: the last hitter is always replaced | **survived** |
| d13 | damage: a drain does not stop at the least hit points | killed |
| d14b | damage: a reversed drain gives to the hitter | killed |
| d15 | damage: a blow kills at equality | killed |
| d16 | damage: the flag 0x400 wakes sleepers | killed |
| d17 | damage: a blow ends every stun of SS_AWAKE | killed |
| d18 | damage: the pause for the wounded looks at the new hit points | killed |
| d19 | damage: D923: the reputation falls below 0 | killed |
| d20 | damage: D912: a shell that breaks holds | killed |
| d21 | damage: D912: a broken shell takes nothing off | killed |
| d22 | damage: the shell works without its state | **survived** |
| d23 | damage: 15 seconds less of sleep | killed |
| d24 | damage: stun: the base hit points are left | **survived** |
| d25 | damage: D910: 4 of morale already at a quarter | killed |
| d26 | damage: D910: from exactly a half | killed |
| d27 | damage: D910: also those without morale lose it | killed |
| d28 | damage: the critical picture one point earlier | equivalent: a living actor never has -10 hit points before a blow |
| d32 | damage: SS_NOAWAKE does not keep the sleep | killed |
| d33 | damage: spells are disrupted that nobody casts | **survived** |
| d34 | damage: IWD2: equality saves the spell | killed |
| d36 | damage: cleave once in a round for everybody | killed |
| d37 | damage: the mantle makes the save easier | killed |
| d38 | damage: D913: the spell ends with the first blow | killed |
| d39 | damage: D913: the used up spell stays | killed |
| d41 | damage: iron skins against +5 | **survived** |
| d44 | damage: a resistance above the highest counts | killed |
| d45 | damage: traps are reduced as weapons | killed |
| d46 | damage: another text for a blow that does nothing | **survived** |
| d47 | damage: resistance over 100 never heals | killed |
| x03 | death: who lies falls again | equivalent: `set_stance` refuses to leave DYING once IF_REALLYDIED is set |
| x04 | death: D925: a killer in another area | **survived** |
| x06 | death: enemies get the trigger for a dead member | killed |
| x07 | death: experience also if there is none to give | killed |
| x08 | death: PM_KILLED for strangers | killed |
| x09 | death: EXTRACOUNT goes below 0 | killed |
| x11 | death: 30 of allegiance make enemies | killed |
| x12 | death: all of one side lose courage | killed |
| x14 | death: the first of two equal kills is the best | killed |
| x15 | death: familiars bring no experience | killed |
| x16 | death: the controllable are not judged | **survived** |
| x17 | death: bodies burst where nobody sees it | **survived** |
| x20 | death: pieces of EA_GOODCUTOFF are neutral | **survived** |
| x21 | death: things vanish on core difficulty | **survived** |
| x23 | death: D925: every first member keeps the things | killed |
| x24 | death: every dead goes by the time | killed |
| x25 | death: the dead with an action are counted at once | **survived** |
| x26 | death: the dead of a dialog outside of one | **survived** |
| x27 | death: PST removes corpses by the flag | killed |
| x31 | death: PST gets new variables | killed |
| x32 | death: a resurrection clears the count of PST | killed |
| x33 | death: the raised forgets that it is from the game | **survived** |
| x34 | death: the area of the death stays | killed |
| x35 | death: members in other areas speak | killed |
| x37 | death: only one line of an Icewind Dale | **survived** |
| x38 | death: the dead keeps its action | **survived** |
| o01 | earlier files: weapon effects only with their own number (candidate of a defect of C++) | killed |
| o02 | earlier files: levels above the sum count | equivalent: differs only if IE_CLASSLEVELSUM does not fit the levels |
| o03 | earlier files: the monk always as a thief | equivalent: differs only if IE_CLASSLEVELSUM does not fit the levels |
| o04 | earlier files: the silenced do not cry when they die | **survived** |
| o05 | earlier files: PST shows the notes of its makers | killed |
| o06 | earlier files: the last row of a kind of damage counts | **survived** |
| o07 | earlier files: the last name of a projectile counts | **survived** |
| o09 | earlier files: a base bit takes the modified value | **survived** |
| o10 | earlier files: the final fight does not kill the nameless one | **survived** |
| o11 | earlier files: the nameless one is not raised | **survived** |
| o12 | earlier files: GA_NO_HIDDEN also for the improved invisibility | killed |
