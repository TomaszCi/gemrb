# WS-11 world model of the Blood migration

## Why

Effects (WS-12), scripts (WS-13), saved games (WS-14), the GUI (WS-10, WS-15) and the main loop (WS-16) all work on areas, actors and the game.
WS-06 can read their files, but nothing in Blood holds or advances the live state. This change adds that state, its rules and its tick.

## What Changes

- Fill `blood/world` (`gemrb.world`) with the data model, path finding, areas, scriptables, actors, items, spells, stores, the game, character animations,
  projectiles and particles (groups 11a to 11i of `migration/blood/ws-11-world.md`).
- Add the package `gemrb.testkit.world` with `with_demo_game`, which starts the demo game without window and sound. It replaces the placeholder in `gemrb.testkit`.
- Port the tests `Test_PathFinder`, `Test_Movement`, `Test_Map`, `Test_GlobalTimer`, `Test_CharAnimations` and `Test_Game`. `Test_BucketPriorityQueue` is ported already.
- Add vectors of the C++ code for the rules without tests, and per tick states of the demo areas, compared between both engines.
- Document the replacements, the interfaces for later workstreams and the known differences in `blood/AGENTS.md`.

## Known differences from C++

Blood has the correct behaviour and the C++ code keeps the defect, as before. The numbers start at D830. A difference stays on the list only if a run of the C++ code shows it, with
its line in `known_differences_world.txt` (T625). Until then it is marked "to confirm", and it is removed if the run does not show it.
A result that differs and is not on this list is a defect of the port.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D830 | taking the mark of an actor off the search map paints its neighbours again within 9 feet (144 by 108 pixels) in immediate searches, but within a circle of 144 pixels, also those outside of their schedule, in queued ones. For a waypoint, the middle of that circle is the end of the path and not the actor | 9 feet around the actor, and only scheduled neighbours, in both modes |
| D831 | `ClearActions` with 1 or 2 stops at the first action that it has to keep, and keeps all actions behind it too (the run shows 1, the loop is the same for 2) | removes every action that it does not have to keep |
| D832 | mirroring an animation in true color crashes | mirrors it like the others |
| D833 | `GetEncounterLink` never ends on some world maps | the way back ends at the area where it began, on every map |
| D834 | the sneak attack of IWD2 works only on targets that are immune to it, or to the weapon, or that dodge it (`Actor.cpp:9768`) | works on targets that are none of these |
| D835 | an animation id below the first row of the avatars counts as a found row | there is no avatar for it |
| D836 | a worn item that cannot be used is lost if the backpack is full | the item goes to the backpack, or to the ground |
| D837 | an opcode outside of the table crashes `OverrideTarget` | it has no target of its own |
| D838 | a cone of cold that fills its area crashes | it fills the area |
| D839 | smoke without an animation clears all travel flags except the one for smoke | clears only the flag for smoke |
| D840 | a wild surge that rolls again fires nothing if the target is a place | fires the new spell at the place |
| D841 | with `SaveAsOriginal` 0, the flags of the doors of IWD2 are not converted on loading | always converts them |
| D842 | an actor that a door pushes away keeps its old tile until it moves again: its mark comes back there when a neighbour leaves | its mark comes back where it stands |
| D843 | an item on a pile whose file is missing shows the picture that its place had before | it has no picture |
| D844 | the time of the game in milliseconds wraps around after 4294967 ticks, about 40 days of the game, and a text over a head that shows then vanishes and stays pending | it goes on |
| D845 | a member whose area name changes while its area is loaded is afterwards in the lists of both areas | it leaves the old area |
| D846 | resting until all are healed never ends if a rest heals nobody, for example with a lasting penalty on hit points, and closing the gaps in the party never ends if two members share a slot | both end |
| D847 | a recovery rate of 0 in `intoxcon.2da` divides by zero | it removes no intoxication |
| D848 | the experience limit of a class in IWD2 is stored by the internal index of the class and read by its number, so each class has the limit of another one (`Actor.cpp:1936` and `8228`) | each class has its own limit |
| D849 | the bonus of a negative ability is computed from the unsigned number: -4 gives 2147483641 (`Actor.cpp:10425`) | -7, as the formula says |
| D851 | a creature file with a page of spells whose level or book the game does not have crashes | the page is left out, with a line in the log |
| D852 | a group of `spawngrp.2da` without anything in it, not even a level, counts below 0 and writes outside of its list (`Map.cpp:69`) | there is no such group |
| D853 | a `skillsta.2da` whose first row lacks a value makes C++ read outside of a list for every skill (`Actor.cpp:10453`, the run gave 0 instead of 2) | the row has the default value of the table |
| D854 | until something loads the list of special spells, resting until all are healed rests only once (`Game.cpp:2079`) | the list is always there, so the party rests until all are healed |
| D855 | with the option `SaveAsOriginal` set to 0 loading an actor of IWD2 crashes (`Actor.cpp:10622`, `CREImporter.cpp:867`) | it is loaded as usual |
| D860 | a stance that the kind of animation lacks, or an unknown kind, ends the program | there is no picture, and the animation goes on with other stances |
| D861 | equipment in true color crashes | it is drawn without a palette |
| D862 | the program ends without `avatars.2da` | an error in the log, and no avatars |
| D863 | a body or equipment whose first picture is missing crashes | the part has no picture |
| D864 | more than 8 mirror images are read outside of a table | there are at most 8 |
| D865 | a paper doll without two different pictures, or in true color, crashes | there is no doll without two pictures, and none in true color with colors |
| D866 | an actor without an animation crashes the questions about its circle, warmth and visibility | it is above the ground and warm |
| D867 | "ready" that `stances.2da` maps to turning the head never ends or crashes for a creature of PST without these files | it takes the file for "ready" |
| D868 | an armor above 3 and a weapon type above 2 are read outside of their tables (the run shows the armor) | the armor counts as 3, and such a weapon type changes nothing |
| D869 | the digit of a part is written behind the end of a name of 8 letters | the digit is dropped |
| D870 | a palette from a file is shared, so a change of one animation changes the others, and a pair twice | each animation has its own |
| D871 | the box and the drawing of a scripted animation that has ended or not begun are read outside of a table | there is no picture |
| D872 | changing the palette of a scripted animation in true color crashes | nothing changes |
| D873 | drawing a scripted animation whose picture is missing crashes | it has no part |
| D874 | a VVC file that is cut off gives undefined values, and offsets or sizes of the light near the ends of `i32` overflow (the second half is to confirm) | it is refused, and these numbers are limited |
| D877 | the random treasure of a bag is drawn once, when the bag is read first | a bag that is not open is read again at each look, so the treasure can be another one until the bag opens |
| D878 | charging an item adds with 16 bits, so a counter of 65535 (old saves, see D899) becomes 0 after a rest of one hour | it is filled up |
| D879 | a store that fills up charges takes the size of a pile for charges, so 12 gems sold to it become one | the size of a pile stays |
| D880 | an item whose type is above the table of types is looked up outside of it, with a random answer | it fits into no slot |
| D881 | the average damage of a weapon overflows 32 bits | it is limited |
| D882 | a ZZ weapon that is read before any item without a proficiency of its own has its bonus against race or alignment 0 | it always has the one of zzweaps.2da |
| D883 | the glow of a weapon reads an empty list if the picture of the palettes is missing | there is no glow |
| D884 | IWD2 crashes without `itemabil.2da` | no item is in it, so level and abilities do not count |
| D885 | gold above 65535 is lost when a creature drops all it has, as a stack counts with 16 bits | it is dropped in up to 16 stacks. What is above that stays with the creature, and all of it if gold has no item |
| D886 | an item without a row in `itemdial.2da` has a dialog with the name `*` | it has none |
| D887 | taking an item without a file out of a worn slot stops the program | it is taken off like any other |
| D888 | ammunition or a thrown weapon without a launcher that fits crashes, if the fist that takes its place is missing, has no file or no ability | the weapon has no ability |
| D889 | asking for the item of a slot behind the inventory stops the program | there is no item |
| D890 | a pile bought from a store that fits only in part is given in part, and the store keeps the whole piece | it counts as bought, and what did not fit comes back |
| D891 | taking more from a bag than it has would make up pieces, but C++ itself only ever takes one | what is there is given |
| D892 | taking several of an item that is no pile out of a bag would give one and lose the others, but C++ itself only ever takes one | one is taken, and the others stay |
| D893 | taking a part of a pile out of a bag loses the rest | the rest stays as single pieces |
| D894 | a store whose entry has a trigger crashes if nobody is selected | the trigger is asked for the game |
| D895 | a random treasure crashes if its table lacks a row, if it turns into a list that does not exist, or if it is a stack of 0 | there is no item |
| D896 | a number of the equipped weapon outside of the inventory stops the program when the creature enters its first area | it fights with its fists |
| D897 | in BG1 and Icewind Dale a leaving member keeps the critical items and gives all others to the first one | the critical items go to the first one, also worn ones and those that cannot be dropped, but not the fist, and the others stay. What finds no room falls to the ground where the first one is (C++ takes the area of the one who leaves), and stays where it was if there is no ground |
| D898 | an item without a file in the other hand stops the program | the hand counts as empty |
| D899 | an item for the day that has no charges has 65535 after it is used | it stays at 0 |
| D900 | a copied spell book shares its spells with its source: when the copy casts, the spell of the source is used up (`Spellbook::CopyFrom`) | the copy has spells of its own |
| D901 | the list for the action bar keeps its old entries after `CreateSorcererMemory`, `ChargeAllSpells` and `RemoveEquippingEffects` | the list follows the book |
| D902 | when an effect that gives bonus slots to one level (parameter 2 of 0x200) ends, the memorized spells go from the next level: the opcode counts the level from 1 (`fx_bonus_wizard_spells`, `fx_bonus_priest_spells`), and `RemoveBonusMemorizations` from 0. So the level of the bonus keeps spells without slots, and for the highest level a page is added, which crashes at 17 | the spells go from the level that had the bonus |
| D903 | in IWD2, learning a known spell again crashes if its level has no page: whether it is known is asked with another level than the one where it is memorized (`Spellbook::LearnSpell`) | no crash: a spell that is known in the level of its list is not learned again, and without a slot it is not memorized |
| D908 | in IWD2, a spell whose level in the list of its class is not the one of its file, or not the one that was asked for, is learned again each time and then stands several times in the book. The cause is that of D903: `FindSpellType` corrects the level after it was taken for the question | the question uses the level of the list, so the spell stays once in the book and is only memorized |
| D904 | in BG2, learning a spell crashes if the file of a known spell of the same level is missing | a spell without a file has no name and comes last |
| D905 | bonus slots for level 17 or above crash | they are ignored |
| D906 | in IWD2, each spell that a paladin learns brings him a slot: `AddKnownSpell` compares with the number of the book of songs of the older games (3), which is the book of the paladins in IWD2 | only innate abilities (8) and songs (9) bring their own slot in IWD2 |
| D907 | when bonus slots end, spells go that still have a slot: `RemoveMemo` takes as many spells as there were bonus slots and not as many as have no slot any more, and for a negative bonus it takes all. In a book that needs no memorizing it takes copies of the last spell only, so the others keep copies without a slot | a level whose slots with bonus are not above its own slots loses nothing. In the others the effects that end are undone from the last to the first: a number is taken away, and doubled slots are halved, rounded down. The bonus for the ability is left out of this, as it is added after all effects. A level keeps as many spells as are left then, and never fewer than fit into its own slots. In a book that needs no memorizing the number counts for the copies of each spell |
| D909 | a number of a spell of -1000 or below reads in front of the table of books, except in IWD2 (`GetType` in `Spellbook.cpp`; read in the source, no run, as the answer is random) | there is no such spell |
| D910 | damage never lowers the morale at half and a quarter of the hit points, as the damage is added to what is left instead of taken away (`Actor.cpp:4532`) | the morale falls by 2 or 4 when a blow goes below them |
| D911 | damage to an actor whose highest hit points are 0 divides by zero (`Actor.cpp:4531`) | the morale stays |
| D912 | a tortoise shell with exactly as many points as the damage breaks, and the whole damage goes through as well (`Actor.cpp:4401` and `4420`) | it breaks and takes the damage, so the blow does nothing, like others that are absorbed |
| D913 | in PST the armor spell ends with the first blow, which also skips all resistances: its points are looked up with -1 for parameter 2, which no effect has (`Actor.cpp:7773`) | the points of the spell go down, and it ends when they are used up. The damage that is left goes on to the resistances |
| D914 | in IWD2 a bonus against a kind of damage is lost if the kind can be reduced, as the reduction replaces it (`Actor.cpp:7861` and `7873`) | both count |
| D915 | in the second edition a target with improved invisibility is easier to hit by 4, as a higher number is worse there (`Actor.cpp:7325`) | it is harder to hit by 4 |
| D916 | in IWD2 a bonus of the armor class against a kind of creature makes the target easier to hit (`Actor.cpp:7343`) | it makes the target harder to hit |
| D917 | with two weapons the damage bonus for the left hand counts for both hands, and twice for the left one (`Actor.cpp:6974` and `6999`). The tables of the games have 0 there | each hand has its own bonus once |
| D918 | without `ProperBackstab` (BG1, both Icewind Dales of the second edition and PST), a backstab never works unless an effect allows it (`Actor.cpp:9828`) | the position does not matter in these games, so an invisible attacker is enough |
| D919 | with the option for sneak attacks, a thief of the second edition never weakens the victim, and each hit applies a spell with the name `*` instead (`Actor.cpp:9691`) | `*` is no spell |
| D920 | in IWD2 hamstring and arterial strike work once: then the name of their spell is empty instead of `*`, so no new one is set, and later sneak attacks keep the smaller dice (`Actor.cpp:9797`) | the name is `*` again |
| D921 | the sound of dying from the tables is played only if the creature has a line for it, and not if it has none (`Actor.cpp:5652`) | it is played if there is no line |
| D922 | an attacker with a line for the attack plays the sound of the table as well (`Actor.cpp:4992`, `found` never changes) | the sound of the table comes only without a line |
| D923 | a loss of reputation that is larger than what is left gives the highest reputation, as the number has no sign (`Actor.cpp:5740` and `4512`, `Game.cpp:1396`) | it stays at the lowest |
| D924 | in IWD2 the bonus of a cleric of Bane looks at the kit of the victim (`Actor.cpp:3364`) | it looks at the kit of the cleric |
| D925 | the program ends when somebody attacks a target that is dead or cannot be seen (`Actor.cpp:7443`), has the state of a tortoise shell without its effect (`4399`), dies in no area without a killer (`5706`), or dies as no member in a game without a party (`5834`, only in the mode without a protagonist) | there is no attack, no shell, no killer, and the things are dropped |
| D926 | a product below 0 is divided by 100 without a sign, so -10 percent of the hit points are a damage of 42949666 (`Actor.cpp:4357`), and a saving throw below 0 with a percentage against its school always succeeds (`Actor.cpp:3252`) | the sign stays in both |
| D927 | in PST Dead Truce and the token make a target easier to hit by 4 and 3, as a higher number is worse there (`Actor.cpp:7331` and `7335`) | they make it harder to hit by 4 and 3, as with D915 |
| D928 | the number in the message of a healing has no sign, so -5 is 4294967291 (`Actor.cpp:4610`) | the number has its sign |
| D930 | the row of buttons of the last class that was asked for becomes the default row, so a class without a row of its own gets those of somebody else (`Actor.cpp:10030`) | the default row stays as it is |
| D931 | a magic device whose ability is missing or has no effects reads outside of a list, and a skill of 0 ends the program (`Actor.cpp:9494` and `9499`) | the level is 0, and somebody without the skill tries with 0 |
| D932 | the sounds of creatures that stand around divide by the time of the next comment, which ends the program if it is 0 (`Actor.cpp:3893`) | 0 counts as the first run |
| D933 | hiding looks at the light of the area on the screen, also for somebody in another one, and ends the program without such an area, or in IWD2 without `crelight.2da` (`Actor.cpp:11186` and `11194`) | the light is that of the own area, and without the table the race changes nothing |
| D934 | a dream that gives a power ends the program if nobody is in the party (`Game.cpp:1748`) | nobody learns it |
| D935 | with a low reputation, members who are no paladins or rangers, or whose kit is an exception, keep their happiness, as the function ends before it (`Actor.cpp:916` and `922`). So nobody but the fallen gets unhappy at the lowest steps | everybody has the happiness of the table |
| D950 | the block of effects changes the spell itself, so the durations and the bonuses for saving throws grow with each question for the same copy (`Spell::GetEffectBlock`) | each question starts from the file |
| D951 | casting a spell without an ability for the level crashes: a spell without abilities, or a level below 0 after the modifier of a wild mage or a bonus for the level (a wild mage of level 3 with the modifier -4, or anybody with a low bonus) | a level below 0 counts as 0, so the cast has the time of the first ability, as `GetCastingDistance` has its range. Without abilities the cast takes no time. The effects of the spell itself stay in both cases |
| D952 | a wild mage without columns in `lvlmodwm.2da` crashes | he has no modifier and draws nothing |
| D953 | damaged lists of the spells of IWD2: a spell in `listdomn.2da` or `listmage.2da` that `listspll.2da` does not have ends the game with an assertion; if `listdomn.2da` is missing or has only the names, `IsDomain` reads behind the end of an empty list for each row of `listspll.2da` (the run has only the names, the missing file is read from the source); if `listspll.2da` has only the names, each spell gets the book of the wizard | the row is left out; there is no domain; a spell has the book of the first class with level 0 |
| D954 | the levels of a class whose number `classes.2da` does not have, between those of others (19 and 20 in bg1), are read outside of a list | such a class casts nothing |
| D955 | the kit of a spell of IWD2 below 0x8000 gives the logarithm of 0 as a whole number, which is undefined (`CREImporter::FindSpellType`) | there is no domain |
| D956 | the modifier for the duration of songs counts for psionic spells and not for songs, as the kind of the spell is compared with the number of a book (`Spell::GetEffectBlock`) | it counts for songs only |
| D957 | a stat of `splfocus.2da` from 256 on is read behind the list of the stats (`AddSpellFocusBonus`) | such a school has no bonus |
| D958 | a BMP with a palette whose file ends before its 16 or 256 colors keeps what the memory held for the missing ones, as `BMPImporter::Import` does not look whether a read succeeded | they are opaque black, like the colors that a file does not declare (D42) |
| D959 | in IWD2 a creature whose file has the number -1 for the equipped weapon has the bonus slots for an ability twice after loading, until its next refresh: `CREImporter` reads the books before the things there, and the choice of the best weapon refreshes the actor, before `InitStatsOnLoad` adds the slots | they are there once, as in the other games |
| D960 | all projectiles of a kind share the data of their area, so a web that filled its area once makes all later webs scatter at once, and two walls share the place of the last one (`ProjectileServer.cpp:122`, `Projectile.cpp:1152` and `1711`) | each projectile has its own |
| D961 | a projectile with the number 0 that makes the one below it makes itself again without an end (`Projectile.cpp:178`) | it makes none |
| D962 | a line without a way, for example at the place of its caster, reads outside of a list (`Projectile.cpp:1051`) | it hits nobody |
| D963 | a wall whose file has no area ends the program (`Projectile.cpp:253`) | it flies like any other projectile |
| D964 | an area with dead magic lets everybody cast, as `CanCast` asks the wrong flags (`Scriptable.cpp:1110`) | nobody casts there, except for high level abilities |
| D965 | these wild surges end the program or read behind the end of a list: a code without the number behind the point (it only reads), a table without the row, a roll again whose cast fails, and a random target when nobody counts as one (`Scriptable.cpp:1472`, `1512`, `1546` and `740`) | a missing number is 0, without a row or a target the cast goes on unchanged, and after a failed cast there is none |
| D966 | casting a spell or using an item without an area ends the program (`Scriptable.cpp:1110`, `Actor.cpp:9574`) | nothing is cast or used |
| D967 | an animation made of others ends the program if an entry is neither VEF nor 2DA but says so, or if it contains itself, a file that is cut off gives undefined entries (`VEFObject.cpp:97`, `147` and `204`), and one that is not single ends it in every picture, as its walls are asked of a null pointer (`Map.cpp:1088`, `1394`) | the entry shows what was found, one inside of itself ends, the file is logged and shows nothing, like one with a wrong signature, and one that is not single has no walls |
| D968 | sparks with a color above 12 read outside of the colors, and a box without a size divides by zero (`Particles.cpp:158` and `283`) | they have the first color, and the box has no sparks |
| D969 | the sparks of a projectile appear at the wrong place when the view is not at the corner of the area, as its position is taken away twice (`Projectile.cpp:1820` and `2019`) | they appear at the projectile |
| D970 | a projectile that pops in and out, or a line, ends the program if its animation is missing (`Projectile.cpp:1850` and `1902`) | nothing is drawn |
| D971 | a spell is thrown back by name a limited number of times only if its first effect has the name of the spell as its own resource (`EffectQueue.cpp:928`) | the name of the spell counts |
| D972 | the animation in the center of an explosion is thrown away, and a new one without tint and direction shows at the corner of the area (`Projectile.cpp:1503`) | it shows at the explosion |
| D973 | the trail of a projectile is drawn before everything else and has the light of the corner of the area, as only its picture knows the place (`Projectile.cpp:677`, `Map.cpp:1085`) | it has the order and the light of its place |
| D974 | a pillar whose animation has more than 16 cycles writes behind the list of its pictures (`Projectile.cpp:91`) | it has the first 16 |
| D975 | a wall without a size ends the program, also the wall of fire that GemRB brings for BG2, `spfirewl.pro` with the number 98 (`Projectile.cpp:1184`) | it hits nobody, and ends after its time |
| D976 | a rest casts nothing and says that nobody is hurt until some spell was loaded, as only `GetSpecialSpell` reads `splspec.2da` (`Game.cpp:2079`, `GameData.cpp:724`) | the table is read when it is needed |
| D977 | the tint of a projectile, a trail or the center of an explosion is the color 16 of a gradient of `Palette32`. That is MPALETTE in all games but PST, usually with 12 columns, so C++ reads the color 4 of the next row, and behind the end of the picture for the last ones (`Interface.h:653`, `Projectile.cpp:280`, `663` and `1518`) | it is the color 6 of the gradient, which C++ means for short rows |
| D978 | an explosion with a count of targets hits one more, as the count is asked before it is lowered (`Projectile.cpp:1279` to `1291`) | it hits as many as the count says, and by levels the one who uses it up is still hit |
| D979 | a wild surge that sets the kind of target or takes a random one applies the effects on the caster before the change and once more after it (`Scriptable.cpp:821` to `835`, `705` and `744`) | they are applied once, after the change |
| D980 | after a wild surge to a random target the projectile still flies to the old one, and the message names that (`Scriptable.cpp:718` to `732` and `853`) | it flies to the new target, which the message names |
| D981 | a wild surge that changes the saving throw does nothing, as the projectile has its effects already (`Scriptable.cpp:751` to `757`) | the effects of the projectile get the change |
| D982 | each further projectile of a cast gets the bonus of a focus and the factor for the duration once more, as the effects of the spell are changed in place (`Spell.cpp:228` to `262`) | each one has them once |
| D983 | a touch hits a target of the right kind without a roll, and one of the wrong kind with a good roll (`Projectile.cpp:462`) | the wrong kind is never hit, and the right kind needs the roll, except if the caster is no actor |
| D984 | a fragment with a random place moves the explosion itself, as its place is given by reference (`Projectile.cpp:1463` and `1773`) | only the fragment has the random place |
| D985 | a line or lightning without an area hits only neutrals if its caster is gone (`Projectile.cpp:965`) | it hits all, as with its caster |
| D986 | the clock of a projectile goes on while the game is paused or the time stands still, so it jumps ahead afterwards (`Projectile.cpp:744` to `753` and `1315` to `1323`) | after a time stop it goes on from where it was, and so it does if it is updated while the game is frozen. After a pause, a dialog or a fade in which nothing updates it, it still jumps, as in C++ (open, `review-stage12-2.md`, finding 1) |
| D987 | the seven colors of a smoke are 32 places apart in its palette, although each has 12 (`Projectile.cpp:667`) | they are 12 places apart |
| D988 | the overlay of entangle is shown and taken away again if its bit stays on (`Actor.cpp`, `pcf_entangle`) | it is shown as long as the bit is on |
| D989 | an overlay that starts again while the old one fades out is missing as long as the effect lasts (`Actor.cpp:9315`) | it comes back at once |
| D990 | the parts of an animation made of others are drawn at the corner of the area (`VEFObject.cpp:160`) | they are drawn at the place of the whole, with the offsets of the table |
| D991 | a part of such an animation gets its start and its end in the wrong order, and its length is multiplied by 15 although it is in ticks already (`VEFObject.cpp:71`, `75` and `116`), and one whose parts are all over, or that has none, stays in the area for ever | the length is the end less the start, in ticks, and the whole ends when no part is or will be shown. This also holds for one inside of another, which then ends the outer one too early (open, `review-stage12-2.md`, finding 2) |
| D992 | a cone that crosses the direction 0 misses or wrongly hits those at exactly its height, as its offset does not count for them (`Projectile.cpp:1132` to `1141`) | the offset counts for all |
| D993 | the flames of a slow projectile that fill its area can get a speed of about 65530, as up to 7 are taken away without a sign (`Projectile.cpp:1621`) | the speed is at least 1, also for a projectile of speed 0, whose flames should be there at once (open, `review-stage12-2.md`, finding 3) |
| D994 | a wild mage has several levels in one cast: a second question gets no modifier, a roll of 0 is rolled again, and the end of the cast rolls and tells another one, which is left for the next cast (`Actor.cpp:5276` to `5301`, `Scriptable.cpp:956`, `1036` and `1402`) | one roll and at most one message for each cast, also if it is 0, which end with the cast |
| D995 | one of the two bits for blending a projectile also sets the flag for both, which wins (`Projectile.cpp:1994` to `2002`) | each combination has only its own mode |
| D996 | the projectile of a spell for the dead follows its target, as the distance is compared with another number than the one that means none (`GSUtils.cpp:2050`, `Scriptable.cpp:1069`). One that does not follow gets no goal, so it stays at its start, and explodes there (`Projectile.cpp:845` to `849`) | it flies to the place where the target is at the launch, does not follow it afterwards, and still hits it on arrival |
| D997 | a negative size of a tile in a PRO file makes the loops for fragments run until their numbers wrap around (`Projectile.cpp:1480`) | 0 or less is 64 |
| D998 | sparks are removed if their area is updated twice within 33 ms (`Particles.cpp:247`, `Map.cpp:1101`) | they stay as they are until the time is over |
| D999 | rain and snow end within moments after each new hour: if the roll says that it goes on raining, the mark for "asked in this hour" stays off, so C++ rolls again in each picture until the answer is no (`Game.cpp:1445`, `2387` to `2400`; seen in the run of 2.13.3) | one roll in each hour, and what falls goes on if it says so |
| D1000 | an actor that leaves an area through an exit still sets off the traps behind the exit in the list of the old area in the same tick, if its new place lies in one of them (`Map.cpp:584` to `592`; seen in the run) | whoever has left the area is skipped, as in the loop for the scripts (`Map.cpp:488`) |
| D1001 | when the last member leaves the party, `LeaveParty` selects `PCs[0]` of the empty list and reads behind its end (`Game.cpp:354`; read, not run) | nobody is selected |
| D1002 | the view does not center on an actor who stands exactly at its upper left corner, as `MoveViewportTo` compares his place with the corner before it takes half of the view away (`GameControl.cpp:1782`; read, not run) | it centers |
| D1003 | `DrawMap` lets all actors of the last queues rest, also one who has gone to another area since the tick: his place is looked up in the area that he left, so he can become idle in view, or lose the mark that he has caused a pause (`Map.cpp:1026` to `1049`; read, not run) | whoever has left the area is skipped |

## Out of scope

- Any change of the C++ engine, and exports for it.
- The opcodes, and how effects are applied, timed, resisted and dispelled (WS-12). The list of effects and the questions to it are in scope.
- Parsing and running scripts, triggers, actions and dialogs (WS-13). The queue of actions, the triggers of a scriptable and its timing are in scope.
- Collecting the state for a saved game (WS-14), windows and scripts of the GUI (WS-10, WS-15).
- The main loop, the configuration, and everything that draws pixels of the viewport (WS-16). What to draw, where and in which order is in scope.
- The full list of functions that are left out, with the workstream that takes each, is in `design.md` under "Boundaries".

## Decisions

The user approved the recommended option for every doubt about the requirements, and the plan itself, in advance. The planner took the
following under that preapproval. They were not asked one by one, so each lists the options.

| Doubt | Options | Taken |
|---|---|---|
| Size of the change | one change with stages; one change per group | one change with stages, each with its own commit, as the user asked for tasks of the whole workstream |
| Owner of actors | `Map` owns them, as `01-strategy.md` draws it; one arena in `World` | the arena. Party members and other persistent characters exist without an area and move between areas. Areas hold ids in the order of C++ |
| Ids | index into a `Vec`; index with a generation; the global id of C++ | the global id: scripts, effects and saved games already use it, and it is never given twice |
| Id of something that is gone | trap; `.None` | `.None`, as `GetActorByGlobalID` gives null |
| Effects without WS-12 | leave out everything that asks for effects; port the list and its questions here | port the list. The formulas of combat, saving throws and stats need them, and they need no opcode |
| Calls to later workstreams | stored function pointers; services | services with a layer `Off`. A service may take `mut World` (probed) |
| Messages, sounds and windows | call the packages; a list of events | a list of events in `World`, in the order of C++. The world then needs neither audio nor a window |
| Path finder threads | tasks with snapshots; only the main thread | only the main thread, in the modes `immediate` and `queued` of C++. Threads give no fixed order, and differential tests turn them off. The time of a search is measured (T572) |
| Tests that are `DISABLED_` in C++ | leave out; port as expected failures | expected failures: the test keeps its name and asserts that the wanted result does not hold, so that a fix is noticed |
| `with_demo_game` in `gemrb.testkit` | there; a new package | a new package `gemrb.testkit.world`. Otherwise every package that uses the testkit would need the capabilities and FFI of the world |
| Tests that wait for the clock (`Test_GlobalTimer`) | sleep; give the time as a parameter | a parameter. The assertions stay the same |
| Lights, reverb, bucket queue | port again; use what is there | `gemrb.host.light`, `gemrb.audio.reverb_of` and `gemrb.collections.CellQueue` are the ports |
| Bridge to C++ | flip modules; none | none, as this is phase B of `01-strategy.md` |
| C++ builds | per stage; once | all C++ code of the vectors is written first and compiled once. A later change of it is collected and compiled once per round |
| Reviews | up to 5; 2 | 2 rounds, and more only for critical findings, as the user said |
| Lines of committed sections that a difference changes (stage 7) | leave the defect in; other sections; undo the difference in the test | undo it in the test, in one place for each number. The C++ engine does not change, and the hashes of the sections stay useful |
| D897 in `[damage in how]` (stage 7) | call it a defect of the port; other vectors; undo it in the test | undo it as a sixth correction, in `give_like_cpp` of `damage_tests.blood`. D897 is an approved difference of stage 6, and a leaving member reaches it in this section |
| The projectile of an attack before stage 12 | only its name and effects as text; the struct of stage 1 | the struct, filled but not moved. Stage 12 then launches it without another form |
| `UseItem` for weapons | wait for stage 12; the part for weapons now | the part for weapons, as T602 needs the projectile. The rest is stage 12 |
| Sounds of creatures from 2DA and INI files in a fight | stage 7; stage 8 | stage 8, as `design.md` says. Stage 7 calls a function that gives none, so D921 and D922 get their test with T606 |
| Personal critical hits of PST, which C++ never shows (stage 7) | show them; leave them out | left out, as nobody knows when they should show. The number in the effect of the attack is there |
| When the armor spell of PST ends (stage 7, D913) | at the first blow that its points do not cover; as soon as they are used up | as soon as they are used up, also at exactly 0. An effect without points ends alone if another one of the spell still has some, and with the last one all effects of the spell end |
| The second parameter when effects apply other files (`EffectQueue.cpp:2036`) | call it a difference; keep it | kept as in C++, without a number: 0 takes only effects that have 0, and any other value takes all of them |
| Size of stage 8 (decided by the planner under the approval of the user, as all rows of stage 8) | one slice; four; one for each file of the stage table | four: speech, modal, learning, stance. Skills exist already (`skill_of`), and hiding and magic devices belong to the modal states, so there is no `skills.blood` |
| Actions of a panic (stage 8) | give `Scripts` to all callers of `change_base`; find the number of the action by its name when the rules load | the number by its name. A stat can change nearly everywhere, and only a panic needs an action. A name that is missing gives no action, as the vectors show |
| Sound of the armor (stage 8) | give files to `set_stance` and `face`; keep the letters of the armor in `Figure` | the letters in `Figure`. All walks go through `set_stance` |
| Files for `update_scriptable` (stage 8) | move the sounds of idle creatures to another place of the tick; ask for the files | ask for the files, as the order of the random draws stays that of C++. 26 blocks of older tests get an empty manager |
| A lingering song is applied with the area of the state that is now on (stage 8, `Actor.cpp:8046`) | call it a difference; keep it | kept without a number: the committed vectors of C++ stay the measure, and nobody knows what the original does |
| Somebody who is seen fails to hide and still goes on (stage 8, `Actor.cpp:11181`) | end there; keep it | kept without a number, as `[modal states in ...]` shows it |
| Sound sets renumber twice, and can choose a line without a file (stage 8, `Actor.cpp:3597` to `3600`) | call it a difference; keep it | kept without a number. The host plays nothing for a missing file, as in C++ |
| Lines that wait for the one before (`DS_QUEUE`, stage 8) | a queue in the world; leave it to the host | to the host (WS-16), as the world does not know how long a sound is. Each sound names its speaker |
| Live creatures in T585 (stage 8) | all 24 tests with files; five | five, and all of T586. The other tests ask about paths, and files make them slower without checking more |
| Buttons of a class (stage 8) | leave them to WS-15; keep them as data | data in `PersonalStats`, as `check_quick_slots` walks them. The row on the screen is WS-15 |
| Size of stage 12 (decided by the planner under the approval of the user, as all rows of stage 12) | one slice for each scenario; four | four: projectile, explosion, casting, pictures. Use of items goes with casting, and overlays go with the particles, as both only need `ScriptedAnimation` |
| How a projectile changes while it is in the list of its area (stage 12) | change it in place through a closure, as actors; take it out and leave a stand-in | the stand-in. Children are in no list and take the same steps, and a projectile adds others while it moves |
| Who the caster of `Effects.apply_spell` is (stage 12) | an actor; any scriptable | any scriptable, as doors cast in IWD2 and the vectors have them. About 15 calls and 8 layers of tests change |
| Drawing moves the frames, sparks and traps (stage 12) | move them in the tick; one call for each picture that also gives the parts | the call, as in C++. A trap that waits for its frame 30 depends on it. `draw_list` still only reads |
| `VEFObject` (stage 12) | leave it out, as no table named it; port it | ported, in `compound_animation.blood`. Trails, centers of explosions and portals are made of it |
| Odd behavior of C++ in stage 12 (rule of the user of 2026-12-30) | copy it; fix what is plainly wrong | fixed, D978 to D998, see `review-stage12-1-defects.md`. What may be intended is ported and listed there |
| Findings of review round 2 of stage 12 (rule of the user of 2026-12-30) | correct all; correct only high ones | only high ones are corrected, the rest is documented in `review-stage12-2.md` and stays open |
| Traps of an area after loading (stage 12) | the state that waits, as the vectors have it; the new state | the new state. Only the mode for tests of C++ sets the other one |
| The weather (stage 12) | here with the particles; stage 13 | stage 13, as `design.md` says. The particles are ready for it |
| Size of stage 13 (decided by the planner under the approval of the user, as all rows of stage 13) | one slice; four | four: area, game, traces, checks. The traces have no new code, but can show defects in all files |
| Ticks that differ because Blood corrected a defect (stage 13) | bring the defect back; compare only until there; undo it in the test | undo it in the test between two steps, as in stages 7 and 8. The table is in "Stage 13" of `design.md` |
| Areas that nobody needs (stage 13) | drop them as `DelMap` does; leave it to WS-14 | WS-14, as they have to be saved first. The trace drops `ar0110` itself |
| Where the queues of an area are (stage 13) | make them again for each question; keep them in `Area` | in `Area`: whoever rests in a picture is decided by the queues of the last tick |
| Who asks for spawns and lets actors rest (stage 13) | the tick; the picture | the picture, as in C++. `begin_picture` needs more services for it, and three files of tests change |
| Rain after a new hour (stage 13, D999) | copy it; correct `start_weather`; correct its caller | the caller, so that the vectors of `start_weather` stay |
| List of the differences for T625 (stage 13) | `proposal.md`; `blood/AGENTS.md`; a list in the test | `blood/AGENTS.md`, as the change is archived later. The rows that are only here are copied there first |
| Differences without a run of C++ (stage 13, T625) | add runs for all; name them in the test | named in the test, with a reason and the file of the Blood test. Many cannot run without an end of the program or a random answer |
| How T626 knows that a section is used (stage 13) | count the calls while the tests run; read the sources | read the sources, as tests run apart from each other |
| Games other than the demo | need installs; tables only | the tables of `gemrb/unhardcoded` for all games. No game files are committed |

- **Branch:** `blood/ws-11-world`, from `blood-migration`. It is pushed when the checks pass, as `migration/blood/README.md` says, and merged only after an explicit yes.
- **Numbers:** requirements start at R228, scenarios at T560 and differences at D830. No `blood/*` branch uses them.
- **Numbers of stage 11:** it runs at the same time as stage 6, on a branch of its own. New numbers of stage 11 start at R280, T650 and D860, and those before them (R265 to R279, T630 to T649, D848 to D859)
  are left to stage 6. Gaps that remain stay open: numbers are not moved afterwards. T612 to T615, R256 and R257 keep their numbers.
- **Numbers of stage 9:** it runs at the same time as stage 10, on a branch of its own. New numbers of stage 9 start at R290, T660 and D880. At most 2 rounds of review, and the recommended option in every doubt, as the user said. D878 and D879 were free and are of stage 9 as well.
- **Buying more than there is:** `buy_from_shop` gives one piece too many if the count is above the stock, also with a stock of 0, as C++ does. The store window (WS-15) has to limit the count.
- **Numbers of stage 7:** requirements R304 to R307 (R308 and R309 stay free for it), scenarios T680 to T689, differences D910 to D928 (D929 stays free for it). R310 to R319, T690 to T699 and D930 to D949 are left to stage 8.
- **Numbers of stage 8:** requirements R310 to R315, scenarios T690 to T699, differences D930 to D935. R316 to R319 and D936 to D949 stay free for it. T585, T586, T604 to T606 and T625 keep their numbers.
- **Numbers of stage 10:** it runs at the same time as stage 9, on a branch of its own. New numbers of stage 10 start at R302, T670 and D900, as `blood-migration` took R300 and R301 for removing the bridge at the same time.
- **Numbers of stage 12:** requirements R320 to R325, scenarios T710 to T719, differences D960 to D998. R326 to R329 stay free for it. T616 to T620 and T625 keep their numbers, and D838 to D840 get their Blood tests here.
- **Numbers of stage 13:** requirements R326 to R328, scenarios T720 to T725, differences D999 to D1003. R329 stays free. T561, T564, T593 and T625 to T629 keep their numbers. T625, T626 and T628 have a new wording: differences without a run of C++, the third file, and corrections that a trace undoes.
- **Decided by the user on 2026-12-31:** defects are fixed only in Blood, the C++ engine is not changed. So both engines do not give equal ticks without help from the tests: these undo D910, which the trace of T628 reaches in tick 252, and later D921, D922, D842 and D845 where a fight or a journey reaches them. The unsure points of C++ are at the end of "Stage 13" in `design.md`, and stay open.
