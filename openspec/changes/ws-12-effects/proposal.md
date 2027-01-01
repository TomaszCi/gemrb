# WS-12 Effects and opcodes

## Why

The world of Blood refreshes its actors, fights, casts and wears things, but no effect does anything: the service `Effects` of `gemrb.world` has only the layer `Effects.Off`.
WS-13 (scripts), WS-15 (GUI scripts) and WS-16 (main loop) need spells and magic items that work. The plan of the workstream is `migration/blood/ws-12-effects.md`.

## What Changes

- `gemrb.fx` gets the effect queue and the opcodes as plain functions. They take `mut World` and an id, and name the services they need, also `Effects` itself.
- `gemrb.world` gets the names of all opcodes (an enum, filled by name from `effects.ids`), a number for each effect in a list, and the questions and removals of `EffectList` that are missing.
- `gemrb.formats` gets the reader for the lists of texts of PST (`SrcMgr.*`).
- Seven stages, one after the other: the queue; `FXOpcodes.cpp` in three parts; `IWDOpcodes.cpp`; `PSTOpcodes.cpp` with what WS-11 left; the ticks with effects and the tests with game files.
- Only stage 1 is planned in slices, and only its requirements are in the specs of this change. Each later stage adds its own before its tests.

## Known differences from C++

The C++ engine keeps these defects. Blood has the correct result, and each number gets its row in `blood/AGENTS.md` together with its section or test, not before (T625 refuses a row without one).
Lines are those of `gemrb/core/EffectQueue.cpp` if no file is named.

Stage 1, found by reading all of `Effect.*`, `EffectQueue.*`, `EffectMgr.h` and `SrcMgr.*`. "Run" says whether C++ can show its result.

| Id | C++ behaviour | Blood behaviour | Run |
|---|---|---|---|
| D1004 | taking back a permanent change uses `0xffffffff - p`, which is `-p - 1`: undoing +3 takes 4 away (1467) | it takes back `p` | yes. Committed lines have this result, the tests undo it |
| D1005 | a saving throw halves the first parameter without a sign, so half of -10 is 2147483643 (1064, 1071, 1075) | half of -10 is -5 | yes |
| D1006 | of two effects in a list that must not stack, each sees the other, so neither works (1251) | the first one works. A new one waits as long as there is any | yes |
| D1007 | the text of an effect that does not work because of D1006's rule is shown, with its sound, in each refresh (1244) | the text comes when the effect starts to work | yes |
| D1008 | a protection from a text is compared with the first parameter of the effect and not with the text, and a parameter of 0 fits any protection (1245) | the text that would be shown is compared | yes |
| D1009 | the effects that start again after loading start again in each refresh: they are resisted again, a delayed one never comes, one with a delay and a length gets a length far too long (437, 1145) | they only get `first_apply`. Resistances, hostility and durations are done once | yes |
| D1010 | a creature summoned by an effect with a delay practically never vanishes, as the end is taken for a length (397) | it vanishes when the effect ends | yes |
| D1011 | in PST a summoned creature vanishes 15 times too early, as its time in seconds is counted as ticks (397, 1187) | it vanishes at the right time | yes |
| D1012 | removing "only the first spell" a second time before the next clean up finds the spell that has ended already, and removes nothing (1661) | effects that have ended are passed over | yes |
| D1013 | a dispel at the same level works in 49 of 100 cases, and the comment says 50 (1730) | 50 of 100. A 1 always fails and a 100 always works, as before | yes |
| D1014 | the evasion of `splprot.2da` asks for the saving throw against polymorph, that is will, where the comment says reflex (2464) | reflex | yes |
| D1015 | the weights of a list of texts are shifted by one: the first text comes for only one number, and the end of the list ends the program. Weights whose sum is the length of the list are ignored (`SrcMgr.cpp:47`) | each text has its own weight. An empty list, or weights of 0, give no text | in part |
| D1016 | these end the program or read outside of a list: an opcode of 512 or more in a list (437, 696, 715, 1451, 2340, 2360), a timing that does not exist (1226), an effect without a target that must not stack (1251), no caster, no target or no area for the target kinds (494 to 640), somebody who leaves during the loop over an area or the party, an unsummon effect where `effects.ids` does not have it (396), a stat outside of the list, a target without an area or a row that names itself in `splprot.2da` (2418, 2426, 2450, 2504) | the effect ends or nobody is met. The loops take their ids before they start and skip who is gone | no |
| D1017 | a very long duration wraps in 32 bits, so the effect ends at once (`Effect.cpp:183`, 1194) | it stays at the highest number | yes |
| D1018 | the malus of a sneak attack without a spell of its own, which the victim shall have according to the comment, hits the attacker (`Actor.cpp:9701` to 9709) | the victim has it | no |
| D1019 | a row of `splprot.2da` for the moral alignment compares the whole true neutral alignment of nobody (0x22) with the part for good and evil of the target (2425), so without a person as owner the target never has the same | nobody counts as neutral, so a neutral target has the same | yes |
| D1145 | "half damage after a failed save" and improved evasion also halve if the effect has no saving throw (1070 to 1077) | they halve only after a saving throw that failed | yes |
| D1146 | with "only the first spell" an effect without a source does not stop the search, so the next spell ends too (1666, 1681) | such an effect is a spell of its own | yes |
| D1147 | a sequencer of BG2 that is resisted tells "magic resisted", but it works (989, 1109) | it works without the text | yes |
| D1148 | an effect whose number has no name in `effects.ids` ends the program when it is resisted or saved against, as the log writes a null name (755, 759, 990, 1067) | it is resisted like any other | it ends C++ |
| D1149 | the effects of a thing that somebody puts on count twice until his next refresh, as `Actor::AddEffects` applies them and then refreshes without a reset (`Actor.cpp:2702` to 2718) | they count once | yes |
| D1150 | an effect that casts a spell when somebody has a thing is still alive while it casts, so a spell that refreshes him makes it cast again without an end (`FXOpcodes.cpp:5469` to 5471, 1255) | it has ended before it casts | it ends C++ |
| D1151 | a school above 26 shifts the bit of the kit by 32 or more, which gives the bonus of another school (`Actor.cpp:617`) | such a school has no specialists, also in the saving throws of IWD2 and when a spell is learned | undefined |
| D1152 | a specialist learns the spells of his own school worse and all others better: the 15 is added to a roll that fails if it is too high (`Actor.cpp:6458` to 6467) | his own school is 15 easier, all others are 15 harder | yes |
| D1020 | a poison or disease of a percentage divides by 0 with less than a second left, and wraps for an effect without an end (`FXOpcodes.cpp:958` to 968) | it counts at least one second. Without an end the part of a second is 0, so poison does 1 point each time until its total is reached, and a disease nothing | read. It can end C++ |
| D1021 | the limit of 18 for the spell strength of Heart of Winter never works, and neither does the exceptional strength, as the kind is overwritten before both tests (2346 to 2371) | both work. The die is rolled once, and a strength that is above 18 already is not lowered | yes |
| D1022 | in the third edition bonuses of different size for one ability add up, as only effects with the same number are counted, and one that was set aside does not come back when the better one ends (895 to 932) | only the highest bonus and the lowest malus count, in each refresh anew. Permanent ones are not touched | yes |
| D1023 | the dispel of a magic weapon has its two levels swapped, so a stronger dispeller has less chance (2661) | the level of the dispeller counts for him | yes |
| D1024 | the die for the length of a blindness in the enhanced editions is 65536 times too large, as its high word is not shifted, and it is rolled in each refresh (3083 to 3086) | the sides are the high word, rolled once | yes |
| D1025 | of two equal diseases neither works (3157) | the last one works | yes |
| D1026 | with an ended or another poison in the list, two equal ones can both work or both rest, as one number counts effects of the same size and the other one all of them (1936) | the last one works | yes |
| D1027 | the penalties of a disease to the armor class and to hit are lost in the same refresh, as the sums are written over (3213, 3214) | they are part of the sums | yes |
| D1028 | the icon of a disease and of regeneration, and the state "diseased", show only in the ticks that do something (3151 to 3259, 3491 to 3535) | they show in each refresh in which the effect works | yes for the icons, the state read |
| D1029 | permanent effects that stay in the list change the base again in each refresh: the bonus of exceptional strength (3470), the saving throws of an improved invisibility (1773 to 1779), blindness (3097 to 3101), and the constitution of an envenomed blade (2003) | the strength bonus changes the base once and is done. The other three change the modified stats, so that a cure takes them away | yes |
| D1030 | removing the curse of a named thing uses a null pointer for an empty slot (2042) | empty slots are passed over | yes. It ends C++ |
| D1031 | a percentage of a base below 0 gives about 42949672 for the chance to hit, as D926 (2570) | the percentage has a sign | yes |
| D1032 | bonus slots of a wizard with 0x200 double one level and then also add to the tenth level (2303 to 2316) | they double this level and nothing else | yes |
| D1033 | the same of a priest adds its own number of the level instead of doubling, and the number 0 changes a level far outside (2769 to 2773) | as D1032 | yes, without the 0 |
| D1034 | in PST the charm of a mage and the blur take away all other effects of their spell in each refresh (1269 to 1276, 2816 to 2823). Of the blur only if there is another one | only when they start | yes |
| D1035 | a permanent slow lasts one refresh (2247 to 2271) | it stays until it is cured | yes |
| D1036 | in the refresh in which an older charm ends, a newer one does not work, as one count has the ended ones and the other not (1167) | it works. Only live charms count | yes |
| D1037 | a permanent invisibility puts its bonus of 4 to hit into the base, where it stays after the end of the invisibility (1745) | the bonus is there as long as the invisibility | yes |
| D1038 | of a permanent haste only the bit stays after one refresh: speed, kind and icon are gone (1548 to 1589) | it stays until it is cured, as D1035 | yes |
| D1039 | whether a weapon for two hands forbids a bonus is asked of the first weapon slot and not of the weapon in use (989 to 994) | the weapon in use | yes |
| D1040 | after a sleep in PST the sleeper stands up 15 times too early, as seconds are counted as ticks. After a sleep without an end the time wraps (2219 to 2221) | he stands up when the sleep ends, and not after one without an end | yes |
| D1041 | turning around an alignment without its part for law reads outside of a table (2620) | such an alignment does not change | undefined |
| D1042 | a protection from a spell level below 0 shifts by a negative number (3576) | it does nothing | undefined |
| D1043 | a loss of more reputation than there is gives the highest reputation in the enhanced editions, as D923 (3666) | the lowest one | yes |
| D1044 | a script for a slot of 8 or more ends the program (3312, `Scriptable.cpp:122`) | nothing changes | it ends C++ |
| D1153 | raising somebody by an effect without a caster and without an owner uses a null pointer (944 to 948) | he is raised where he is | it ends C++ |
| D1154 | in PST a permanent charm from a spell takes back its own spell, which applies the same effect again, without end (1269 to 1276, `EffectQueue.cpp:1424` to 1473) | a permanent one does not take its spell back | read. It ends C++ |
| D1155 | the bonus to the most hit points also works on somebody with hit points below 0, as the test compares without a sign (1655) | it does nothing for him, as with 0 | yes |
| D1156 | thawing somebody with hit points below 0 leaves them below 0, as the test compares without a sign (1518) | he gets 1, as with 0 | yes |
| D1157 | an effect that turns undead with a level of its own, but without an owner, ends the program (3689) | it does nothing, as without a level | read. It ends C++ |
| D1158 | a dispelling with a delay that takes a magic weapon works twice, as taking the weapon refreshes the target while the effect is still live in the list (2645 to 2683, `Inventory.cpp:352`) | once | yes |
| D1159 | the color of a weapon's glow is packed in another order than the handler reads, so blue is lost and red shows as green (`Item.cpp:238`, 1329) | the color of the palette | yes |
| D1160 | a delayed Item:CreateMagic of a weapon with equipping effects puts the weapon on again and again, until the stack is full (3713 to 3738, `Inventory.cpp:1360`) | once | read. It ends C++ |
| D1161 | a delayed Item:Remove of a worn thing with equipping effects or of the weapon in use, which is also the end of each magic weapon for a time, takes further things of the same name (3743, `Inventory.cpp:344` to 352) | one thing | yes |
| D1045 | a permanent confusion lasts one refresh, as the test asks for a timing that the queue has changed before (4196) | it stays until it is cured, as D1035 | yes |
| D1046 | the glow of a cast writes the picture of the hit into the shared table, so later glows of this number are wrong (4565 to 4568) | only this one effect has the other picture | yes |
| D1047 | the protection from weapons of the kind 13, without the chosen flags, never looks at the flags, as its mask is 0 (3968 to 3974) | the kind 12 protects from weapons with all of these flags, the kind 13 from those with none of them | yes |
| D1048 | a stone skin with dice in the enhanced editions rolls its skins in each refresh from its last result, and the test for 0 comes before the roll (6278 to 6296) | one roll, before the test | yes |
| D1049 | a bit that is set with `STAT_BIT_OR_PCF` starts from the base, so each bounce and the minor globe delete the bits of the ones before (5041, 5809 to 6426, `EffectQueue.h:93`) | the bits add up | yes |
| D1050 | in IWD2 disabled casting of mages stops clerics, and that of clerics stops mages (4710) | as its comment says | yes |
| D1051 | detecting an alignment reads outside of its table from the kind 6 on (3795) | nothing happens | read |
| D1052 | making one of several things can choose an empty name, if the second one is missing. At the end of the effect everything that the target carries then goes (3996 to 4011, 4021) | one of the names that exist | yes |
| D1053 | finding traps without an area ends the program (4883) | nothing happens | read |
| D1054 | the polymorph of the look alone takes the number 23 of a table that has 23 rows in IWD2 (4449) | the row of the animation | read |
| D1055 | permanent aid, bless and level drain change the base again in each refresh (4227 to 4234, 4258, 6222 to 6226) | only the modified stats change, as D1029 | yes |
| D1056 | the change of a level drain to the number to hit is written over before each attack, and in the second edition it would help (6229) | hitting becomes harder in all games | yes |
| D1057 | the protection from weapons starts again in each refresh, and the kinds 12 and 13 then read a parameter that the first one has written over (3922 to 3980) | it is translated once. Filled parameters 3 or 4, or the first parameter -1 with the kinds 12 and 13, count as translated | yes |
| D1058 | an Item:Equip with a delay puts the thing on again and again, as this refreshes the target while the effect is still live (3763 to 3776) | once, as D1160 | read |
| D1059 | an Item:RemoveInventory that waited runs again inside of the refresh that it causes, and tells of the lost things twice (4015) | once | yes |
| D1060 | a polymorph with a delay ends itself with the other polymorphs, and is gone after one refresh (4412) | it ends only the others | yes |
| D1061 | a spell cast by an effect that waited runs the same effect again if the spell refreshes the target (5478 to 5486, 4771 to 4779, 4816 to 4824) | once, as D1150 | read |
| D1062 | the same of ApplyEffect, if its inner effect refreshes the target (5378 to 5457) | once | read |
| D1063 | an imprisonment tells of a death in each refresh, and each time the morale of the neighbours changes (6050) | only when it starts | yes |
| D1064 | a sanctuary writes over the overlays of other effects, as they share the stat, and its cure takes them all away (5008, 5114) | it sets and takes only its own | yes |
| D1065 | whoever finds an illusion asks for the levels 0 to 8 one after the other, so the text of the school comes up to nine times, and effects of the power 9 stay (4910 to 4914, `EffectQueue.cpp:1658`) | one question for all levels | yes |
| D1066 | a level drain lowers skills below 0, where a test without a sign takes them for very high ones, and with no hit points left its limit wraps (6214 to 6217, 6232 to 6235) | a skill falls to 0 at most, as the comment says | yes |
| D1067 | the owner of a familiar is never noted, as its marker is cast by the familiar itself (5795 to 5798) | the caster if they are in the party, otherwise the summoner | yes |
| D1068 | a missing owner, area, target or first member ends the program (4002 to 4005, 4036, 4047, 4064, 4750, 4773 to 4779, 4807, 5647 to 5649, 6031, 6044) | nothing happens | read |
| D1069 | an unknown kind of a dimension door moves the target to the free place nearest to the corner of the area (4029 to 4056) | nobody moves | yes |
| D1162 | a PowerWordStun that looks at the stat 1 or 2 hands this number on as the kind of the stun, which then rolls its own end (6022) | the rolled end counts, as for the sleep | yes |
| D1163 | a button from 16 on turns off all buttons, as the stat is cut to 65535, and from 32 on the shift is undefined (4683, 4685) | such a button does nothing | yes |
| D1164 | the stat of the immunities is cut to 255, so a protection that counts sets all plain bits and loses its own (5853, 5932, 6355, 6398, `Actor.cpp:1504`) | no limit. The protections themselves work in both, as the queue looks for the effects | yes |
| D1165 | a picture of a damage from the number 19 on is read outside of its table (5244, `Actor.cpp:2442` to 2448) | there is no picture | read |
| D1166 | the maze takes the number of its dice for their sides and the sides for the number (6079, 6080, `Interface.cpp:3989`) | as the header of the table says | yes |
| D1167 | a movement that falls below 0 shows the icon of haste, as the comparison has no sign (4115, 4123) | no icon | yes |
| D1168 | in the enhanced editions an overlay with a picture of its own stays on the person after its effect has ended, as the name of this picture is asked of the effect, which is already over (`Actor.cpp:1289` to 1322, 9300) | the picture goes | yes |
| D1169 | a cure of a sanctuary that works at once takes its bit without the reaction, so the next refresh sees no change and the picture stays for good (5114, `Actor.cpp:2871`) | the picture goes with the cure, as in `CureSanctuary` (`Actor.cpp:10997`) | yes |
| D1170 | a type of thing that was worn once counts as worn for good, as its bit is never cleared (`Inventory.cpp:184`, 251). ApplyEffectItemType asks for it | it counts while a thing of this type is in use. Ammunition of IWD2 counts until it is taken off, as its mark stays | yes |
| D1171 | a member who leaves the party by a petrification or a replacement after a delay, and loses a worn critical thing with it, is refreshed inside of the handler, and the effect works a second time (4341, 4984, `Game.cpp:382`) | once | yes |
| D1070 | RemoveProjectile looks only at the first projectile of the area, as the loop never goes on (7486) | each one that fits | yes |
| D1071 | the conditions 16 to 18 of a contingency (a death, a turning) never hold, as what they found is written over (6662) | they hold, with the same limit of half a second | yes |
| D1072 | "somebody within 4 or 10 feet" measures to the target of the spell and not to the nearest one (6573, 6578) | to the nearest one | yes |
| D1073 | the names of variables are cut after 9 bytes (7320, 7954) | the whole name, up to 24 letters in three parts. As in C++ it ends behind the first part that has fewer than 8 letters | yes |
| D1074 | the variable for an empty name is `RETURN_TO` and not `RETURN_TO_LONELYWOOD`, by the same cut (7317) | the whole name | yes |
| D1075 | a shaking without an end compares its timing with a result, so nothing shakes (7365) | one round | yes |
| D1076 | the end of a thing that lasts for days is a number of ticks, cut to 16 bits, where an hour is meant (7156, `Inventory.cpp:2229`) | the hour in which the effect ends. Without an end the thing stays | yes |
| D1077 | the concealment is masked with `0x64` instead of held below 100, so 20 percent give 4, and as a malus it is cut to 255, which is none (8081, `Actor.cpp:7540`, 1504) | the percentage itself, 0 to 100, in the opcode and in the attack, without the limit of the stat | yes |
| D1078 | a bonus to hit (0x116) for good is gone after one refresh, as it changes only the modified stat (7583) | it stays in the list | yes |
| D1079 | a dodge never has its special bits, as the stat is cut to 255, and a new number would lose them too, as they are not shifted back (8103, 8111, `Actor.cpp:1504`) | no limit, and they stay | yes |
| D1080 | a dodge stays after its end, as it reads the value of the refresh before (8102) | it starts from the value of this refresh | read, D1079 hides it in the run |
| D1081 | the search for a wish casts the row at which it stops without a test, and can ask for the row -1 (7994 to 8005) | each row is asked once. If none fits, nothing is cast | yes |
| D1082 | the mark of a thing that may not be used is never taken back (8197) | it is written in each application | yes |
| D1083 | without `smtables.2da` a null pointer is used (8445) | no monster comes | read |
| D1084 | a random enemy of an area without neighbours is read outside of a list (`Map.cpp:3480`) | there is none | read |
| D1085 | in the second edition more skill makes tracking worse, as the comparison is the wrong way round (`Map.cpp:3398`) | 1d100 and the difficulty must not be more than the skill | yes |
| D1086 | slow poison makes poison stronger: seven times the damage for a longer time, or several points instead of one (8370 to 8391). In the enhanced editions the amount of a poison per round is lost too | less damage in the same time (decided by the user). Every kind that hurts by the frequency in the parameter 4 comes 8 times less often, and per round becomes per turn | yes |
| D1087 | a thing for a familiar without a member 1 uses a null pointer (7153) | nobody gets it | read |
| D1088 | giving back spells of all books finds none, as the mask leaves all books out (`Actor.cpp:9346`). So a short rest gives back nothing | all books count, wizard before priest | yes |
| D1089 | giving back spells asks for the highest level each time (`Actor.cpp:9349`) | it goes down level by level | yes |
| D1090 | in IWD2 the kind for wizards gives back only the spells of a cleric, and the kind for priests only those of a bard (`Actor.cpp:9339`, 9342, `Spellbook.cpp:819`) | the books of all wizards, and those of all priests | yes |
| D1091 | "the origin sees the enemy" asks whether the enemy sees the origin (`GSUtils.cpp:1973`, 2009). Contingencies and traps use it | the sight of the origin counts. For a trap both must see each other | yes |
| D1092 | StaticCharge hands its kind of saving throw on as the critical bonus of the damage, as D1119 in PST (8521). Outside of PST this bonus is set to 0 (`Actor.cpp:4337`), so the value is lost, and no blow is critical | it goes into the flags of the blow, as for the opcode of damage. There is no new roll | yes |
| D1093 | a contingency or a fire shield whose spell refreshes its caster casts without end, as the effect is in the list, and its marker comes after the cast (6698 to 6710) | once for the entry itself. What stands behind it works twice, as in C++ (open point 137) | read |
| D1094 | an image gets each effect of its master for the first time again: hit points are added twice, dice are rolled anew, delays count from a time and not from a length, and effects for the party reach it again. An image with a delay, or by the inner effect of a delayed ApplyEffect, a curse or a repetition, copies itself without end (6840, `Actor.cpp:2702`, 10760) | the copy has the same effects with the same numbers and times, but none that makes images and none that is working while the copy is made. One image each time | yes |
| D1172 | Sequencer:Activate ends the stored sequencer only after its casts, so a spell that refreshes the caster starts it again, and the pointer to the stored one can be gone (7213 to 7227) | both end before the casts | read |
| D1173 | the range of an answer to a hit is turned from feet into pixels twice, so it is never too far (6686 to 6691, `GSUtils.cpp:2060`, `Core.cpp:213`) | in feet | yes |
| D1174 | conditions for low hit points compare without a sign, so hit points below 0 are never low (6547 to 6555, 6627, 6631) | they are | yes |
| D1175 | effects that waited work again inside of the refresh that they cause: ApplyEffectCurse, ApplyEffectRepeat, StaticCharge, GenerateWish, ApplyEffectsList, SetTrap and DropWeapon (7070, 7284, 7421, 7627, 7975, 8282, 8467), as D1061 and D1062 | once | DropWeapon yes, the others read |
| D1176 | a missing owner, area or weapon, or a table without rows ends the program (6511, 6648, 6677, 7130, 7141, 7478, 7852, 7885, 7991, 8291, 8579). Without an area the notes, projectiles and animations are safe in C++ | nothing happens. A cast on a condition stays and casts nothing, and a critical bonus stays too (D1180). MassRaiseDead raises the members where they are, as D1153 | read |
| D1177 | the malus of the blind in IWD2, 50 above the low byte, is cut to 255 (3109, `Actor.cpp:1504`). So they have a concealment of 99 percent and no malus | half of their own blows miss, and they have no concealment by it | yes |
| D1178 | a swap of hit points compares them without a sign, so whoever is below 0 has more than anybody above (8632 to 8634) | with their sign | yes |
| D1179 | TeleportToTarget without a living enemy asks for a random number from 1 to 0, as the list of the targets is empty and never null (7540, `Matching.cpp:251`, `RNG.h:55`). With asserts the program ends, without them one number is drawn | nothing happens, and nothing is drawn | read |
| D1180 | CriticalHitModifier ends for good when its owner changes to a weapon that it does not fit (7853) | it stays, adds nothing meanwhile, and works again with its weapon from the next refresh on (open point 139) | yes |

Lines without a file are those of `FXOpcodes.cpp`. The test coder writes "yes" when a run has shown them.

Reserved for the later stages. They come from the surveys and were only read. The planner of the stage confirms each one, its test coder shows it in a run, and one that proves wrong is dropped with a line here.
Numbers without a description are free.

| Stage | Numbers | Used so far | Where they are described |
|---|---|---|---|
| 1 | D1004 to D1019 | to D1019 | above |
| 2 | D1020 to D1044, D1153 to D1161 | all | above |
| 3 | D1045 to D1069, D1162 to D1171 | all | above |
| 4 | D1070 to D1094, D1172 to D1180 | all | above |
| 5 | D1095 to D1114 | to D1102 | `design.md`, "Stage 5" |
| 6 | D1115 to D1134 | to D1123 | `design.md`, "Stage 6" |
| 7 | D1135 to D1144 | none | |
| 1, more | D1145 to D1152 | all | above |
| free for any stage | from D1181 | none | |

## Out of scope

- A live layer of `Effects`. Effects, scripts and GUI scripts need each other in a circle, which Blood refuses, so WS-16 ties them in one place.
- GameScript (WS-13) and Python (WS-15). Opcodes use `Scripts` and `GuiRules` through their services.
- Changes of the C++ engine, except for tests and vectors.
- Icewind Dale, Icewind Dale II and Planescape: Torment are ported, not verified with game data.

## Decisions

The user switched to the mode `auto` on 2026-12-31: there is no stop after the plan, and in doubt the recommended option is taken and written here.

- **Order of the stages:** as the user gave it. No helper of the opcodes forces a boundary to move.
- **Moved to an earlier stage:** what WS-11 left goes to the stage in which its opcode exists, and not to stage 6: `modal.blood` to stage 2, `actor_loader.blood` to stage 3, `death.blood` and `stats.blood` to stage 4. Stage 6 only checks that nothing is left.
- **Helpers before IWD:** summoning, the lists from 2DA files, `HandleFxBonus`, the setters for spell states and for projectile immunity come with their first user in the base plugin (stages 2 to 4).
- **Level drain** (`FXOpcodes.cpp:6229`), stage 3: it makes hitting harder in all games. Both the lost change and the sign are corrected (D1056). In the second edition a hit is roll + defense > tohit, so a lower number is
  better there, and C++ lowers it. Saving throws and skills get penalties in the same function, so a bonus cannot be meant. The recommended option was taken for the user. It can be taken back in stage 3.
- **Concealment** (`FXOpcodes.cpp:8081`, `Actor.cpp:7540`, copied in `attack.blood:352`), stage 4, one number for both places (D1077): the value is a percentage from 0 to 100, not a mask with `0x64`. Stage 4 has the opcode that writes the stat first.
- **Opcodes:** an enum with all 513 names and a `match`, not a table of functions. The number of an opcode belongs to the game and the name to the handler: 117 of 415 numbers have different names in different games.
- **Opcodes that are not ported yet** stay in the list and change nothing. A `shortcut:` marks the one arm for them, and stage 6 removes it.
- **Effects are values:** a handler gets a copy with a number, and the queue writes it back. Before a nested call that could reach the same effect, the handler writes back itself and takes the effect again after it.
- **Proof of the pattern:** `ApplyEffectItem` (`FXOpcodes.cpp:5466`), as it casts a spell through the service while the queue runs. `FatigueModifier` (3424) and `Protection:Creature` (3556) come with the queue: one gives
  `Permanent` and can be taken back, the other stays. Without them neither the timing nor `undo_spell` could be compared with C++.
- **Where the tests are:** in `blood/world`, with `gemrb.fx` in its `test_deps`, and the sections in `world.txt` and `known_differences_world.txt`. The fixtures of the world, T625 and T626 then work as they are.
- **Numbers of stage 1:** requirements R329 to R338, scenarios T726 to T747, differences D1004 to D1019 and D1145 to D1152.
- **Findings 5 and 6 of stage 12 of WS-11** (tests for D989, D991 and D994) are done in stage 3, before the first opcode that casts for a wild mage, as D994 changes the random draws.
- **SlowPoison** (`FXOpcodes.cpp:8385`, D1086), stage 4, decided by the user on 2026-12-31: it makes poison weaker, with less damage in the same time.
- **Short rest** (`migration/blood/ws-11-world.md`), stage 4, decided by the user on 2026-12-31: the lowest level comes back first, and wizard before priest.
- **Unsure results of the queue**, decided by the user on 2026-12-31, with the numbers of `migration/blood/ws-12-effects.md`: 8, 13 and 17 are corrected in Blood (D1145 to D1147, tests T745 to T747, together with slice 3).
  7 stays as in C++: antimagic also skips immunity, magic resistance and saving throws. 14 stays too: a dispel rolls for each effect. 5 stays as well: any value in `IsVariable` adds the caster level to the dice, also for damage.
- **Findings of the review, round 1:** the table at the end of `.e2e-first/ws-12-effects/review-stage1-1.md` says what happens with each one.
- **Numbers of stage 2:** requirements R339 to R345, scenarios T748 to T774, differences D1020 to D1044 and D1153 to D1161, open points 30 to 73. D1036 to D1044 and D1153 were found while planning, and D1154 to D1161 later in the stage. None of D1020 to D1035 was dropped.
- **Slices of stage 2:** stats, states, harm, things. The first is the largest in C++, but half of its handlers are one call of one function.
- **A new timing from a handler** (T748): the queue marks an entry that it ended itself for its time, and only such an entry takes a live timing back. Whatever else ends an entry during the handler wins. In C++ the last one who writes wins, but no handler of this stage has both.
- **Lasting states** (D1029, D1035, D1037, D1038): a state with numbers or icons next to its bit stays in the list and changes only the modified stats, whatever its timing. The alternative, to write everything into the base once, could not be cured.
- **Permanent berserk, panic and blur** lose their icon and spell states in the same way, but their bit does the work and stays. They are kept as in C++ (open point 31).
- **The limit of the spell strength** (D1021) never lowers a strength above 18, though the formula of C++ would.
- **No limit of the spell strength in IWD2** (D1021): `IWD_MAP_DIMENSIONS` is set there too, but the comment in C++ names only Heart of Winter, and the third edition has strengths above 18 and no exceptional strength.
- **The exceptional strength of the spell** (D1021) never lowers one that is higher already. C++ would set it, but its line is never reached.
- **Slice 1 is done in two parts:** first the new timing with the stun (T748, T749), test first, then the rest. All later slices use the same line form and the same queue.
- **A percentage without an end** (D1020) has a part of 0 for each second, and not the whole damage at once.
- **The vectors of the opcodes** have a header of their own, `WorldVectorsOpcodes.h`, and one line form that prints every stat that changed.
- **A permanent slowness on somebody with haste** (review 1, finding 6) ends the haste and then slows him until it is cured. In C++ it only ends the haste, as it lasts one refresh (D1035), but a slowness for a time does both there too.
- **Effects that refresh their own target** (D1158, D1160, D1161): the handler ends its entry in the list before it takes or puts a thing, as D1150 does. C++ runs the same entry again. With D1160 this has no end, so no file can need it. D1161 happens at the end of each magic weapon for a time, and then takes things that the player wants to keep.
- **Joining the party during a loop** (finding 1) comes in slice 2, with the cure of a petrified member in IWD2. The place after a teleport (28, `u11`) stays with stage 3.
- **Numbers of stage 3:** requirements R346 to R352, scenarios T775 to T802, differences D1045 to D1069 and D1162 to D1166, open points 74 to 97, seeds 7701 to 7745. None of D1045 to D1056 was dropped. All were read and not run. The tests of slice 1 added D1167 and open point 98, those of slice 2 D1168, D1169 and the open points 99 and 100, those of slice 3 D1170. Review 1 added D1171, T803 and the open points 101 to 103.
- **Slices of stage 3:** five, numbers, protections, bodies, places and spells, as slice 4 of stage 2 was too mixed. Each has at most 20 handlers with code of their own.
- **Stand-ins of stage 2:** the old sections keep their stand-ins for `Icon:Display`, `AnimationStateChange`, `State:HoldNoIcon` and `Cure:Hold`, and the Blood tests get the same through `stay_in_list`. New sections run the real handlers. So no committed line changes.
- **The place of the target after a move** (open point 28): as in C++, each effect of a block gets the place where the target is then. The queue knows it by comparing the place with that of the target at the start, so the callers do not change. A place that is the same by chance follows the target too.
- **Protection from weapons** (D1047): the kind 12 is "with the flags" and 13 "without them", as all other pairs of the table are with and without.
- **A stone skin with dice** (D1048) is rolled before the test for 0, so that dice without a fixed number work too.
- **Aid, bless, confusion and level drain for good** (D1045, D1055) stay in the list and change the modified stats, as decided for D1029 and D1035. The hit points that aid gives and level drain takes change the base once, as there is only one number for them.
- **Level drain** (D1056) stays as planned: it harms in all games.
- **Skills under a level drain** (D1066) fall to 0 at most. One that is below 0 already stays as it is.
- **Sanctuary** (D1064) shares its stat with other overlays, so it adds and takes only its own bits.
- **Effects of this stage that refresh their own target** (D1058, D1059, D1061, D1062) end their entry first, as decided for D1158. ApplyEffect gives its timing back after it, as it goes on.
- **The owner of a familiar** (D1067) is the caster of its marker if they are in the party, otherwise its summoner. After the upgrade to Throne of Bhaal, which has no summoner, the number of before stays.
- **Review 1 of stage 3:** the table at the end of `.e2e-first/ws-12-effects/review-stage3-1.md` says what happens with each finding.
- **The books of IWD2** (T802) are read before the things, as in C++, and those of the other games after them.
- **The upgrade of Blood to 0.0.30** (`openspec/changes/blood-0-0-30`) comes after WS-12, decided by the user on 2027-01-01. The stages 4 to 7 run with 0.0.23.
- **Experience of summoned creatures** (open point 68): as in C++, which has a comment that doubts it.
- **The seven eyes** and the other stand-ins (`AvatarRemovalModifier`, `DeathWard`, `ApplyEffectCurse`, `Icon:Remove`, `Cure:CasterHold`) stay for the stages that port them.
- **Numbers of stage 4:** requirements R353 to R358, scenarios T804 to T826, differences D1070 to D1094 and D1172 to D1180, open points 104 to 143. None of D1070 to D1090 was dropped. D1091 to D1094 and D1172 to D1176 were found while planning, D1177 to D1179 by the test coders, D1180 and the open points 137 and 138 in the first review.
- **Slices of stage 4:** numbers, contingencies, copies, effects, area. Five, as the contingencies are a slice of their own and four would give slices of more than 20 handlers with code of their own.
- **An effect whose handler goes on after a nested call** (open point 101), stage 4, slice 2: its entry stays live with the mark `is_working`, and a nested refresh passes it over. So what ends it meanwhile wins, as in C++. The alternative, to compare the entry after the call with what it was, does not work: an entry that has ended already cannot be ended again, so nothing would show.
- **An image takes the list of its master as it is** (D1094). The alternative, to apply each effect again and correct only the delays, would still add hit points twice.
- **SlowPoison in numbers** (D1086): 8 times less often. 8 is the factor by which C++ makes the time longer. Poison per round becomes poison per turn as in C++, which is 10 times less. All other kinds that hurt by the frequency get it 8 times less often, also a percentage and a poison per turn. A snake bite and an envenomed blade do not hurt by it and stay (open point 122).
- **Books for RestoreSpells** (D1088 to D1090): within a kind the level counts before the book. "All" means wizards, then priests, then innate spells, songs and shapes, which follows the order that the user gave for a short rest.
- **The level of a short rest:** it stops when its 10 levels for each hour are used up, and the last spell may have a higher level than what is left, as the loop of C++ does.
- **Somebody dead finds nobody** (D1091): C++ gets this from the swapped question, as nobody sees a dead one. With the question the right way round Blood asks it of its own, so a contingency of a dead one for "an enemy is near" does not cast.
- **CutScene2** adds the action StartCutScene to the game and does not run the script at once, as scripts come with WS-13. The cutscene mode and the locations of the party are set at once.
- **Resource4** (open point 20) stays without a field. Contingencies and sequencers have three spells, as neither a file nor the window fills the fourth.
- **A refused answer to a death or a turning** (D1071) keeps its marker, unlike the other conditions, as Died has no mark for what was seen.

## Open points for the user

1. BG1 and BG2 are not in this container (`/game` is absent). Stage 7 needs both: the recipe `blood-dev-box-game` mounts one folder, and `migration/blood/README.md` says that BG2 is not mounted yet.
