# Stage 12, extra findings of round 1: defects of C++ that the port copies

Rule of the user of 2026-12-30: a defect of C++ is fixed in Blood and gets a D number, what may be intended is ported and listed.
The orchestrator read the C++ lines below `gemrb/core`. The numbers are proposed, grep before use. All are tagged `impl` and `test`: the test first, and it must fail first.

## Defects, to fix

| | C++ | Why it is a defect | Blood shall |
|---|---|---|---|
| D978 | with `PAF_AFFECT_ONE` the count is asked before it is lowered, so a count of n hits n + 1 targets (`Projectile.cpp:1279` to `1291`) | "we already got one target affected ..., this flag says that was enough", and the default count is 1 | lower the count after each target, and stop at 0 or below. With `APF_COUNT_HD` the target that uses up the count is still hit |
| D979 | a wild surge that sets the target type or takes a random target fetches the projectile twice, so the effects on the caster are applied before the change, and once more after it (`Scriptable.cpp:821` to `835`, `705`, `744`) | "jump through hoops to skip applying selftargeting spells to the caster if we'll be changing the target", "(skipped above)": the condition asks for `projectile_id` and so never skips a pure change of target | fetch only after the change for `WSTC_SETTYPE` and `WSTC_RANDOMIZE`. `WSTC_ADDTYPE` and a pure change of the projectile keep the first fetch |
| D980 | after a surge to a random target the projectile still flies to the old one, although triggers and the stored target change (`Scriptable.cpp:718` to `732`, `853`) | "change the target to a random actor" | fly to the new target, and name it in the message |
| D981 | the change of the saving throw by a surge comes after the projectile got its effects, so alone it does nothing (`Scriptable.cpp:751` to `757`) | the surge exists only for this, "change saving throw (+param1)" | change the effects of the projectile, once for each |
| D982 | `GetEffectBlock` changes the effects of the spell in place, so each further projectile of one cast, and each second fetch, gets the focus bonus and the factor for the duration once more (`Spell.cpp:228` to `262`) | a factor of 150 % becomes 225 %, a focus counts twice | start from the effects of the spell each time. The changes of targets and saving throws by a surge stay. Effects that `WSTC_ADDTYPE` applies to the caster have the bonus once |
| D983 | a touch projectile that fits its target hits without a roll, and one of the wrong kind hits if the roll is good (`Projectile.cpp:462`) | `PEF_TOUCH` is "successful to hit roll needed". Before commit 9e4c8370a the wrong kind always failed and the right kind needed the roll; the refactoring exchanged them | fail for the wrong kind without a roll, or if `PEF_TOUCH` is set and the roll misses. Without a caster who is an actor no roll is needed, as before that commit |
| D984 | one fragment with `PEF_RANDOM` moves the explosion itself, as `SpawnFragment` gets `Pos` by reference (`Projectile.cpp:1463`, `1773`) | the tiled fragments use a copy, only the fragment shall be moved | move the fragment only |
| D985 | lightning or another line without an area whose caster is gone hits only neutrals, as the flags for enemies and allies are turned around although none is set (`Projectile.cpp:965`) | nothing in the file asks for neutrals only | turn them around only if the area asks for enemies or allies |
| D986 | the clock of a projectile goes on while the game is paused or the time stands still, so it jumps ahead afterwards, often to its target (`Projectile.cpp:744` to `753`, `1315` to `1323`) | time that stands still does not pass, walking actors use the clock of the game | `step_start` moves on by the time that was frozen |
| D987 | the seven colors of smoke go to 4, 36, 68 and so on, with 12 colors each (`Projectile.cpp:667`) | the ranges of a palette have 12 colors, as `ScriptedAnimation::SetPalette` copies them. `PALSIZE` was 12 here before it became 32 for the tint | 4, 16, 28, 40, 52, 64 and 76 |
| D988 | entangle shows its overlay and takes it away again if the bit stays on (`Actor.cpp`, `pcf_entangle`) | the five functions beside it return after showing | show it as long as the bit is on |
| D989 | an overlay that starts again while the old one fades out does not come back, and is missing as long as the effect lasts (`Actor.cpp:9315`) | the effect is on and has no picture | an overlay that fades out does not count as there |
| D990 | the parts of an animation made of others are drawn at the corner of the area, without the place of the whole and without the offsets of the table (`VEFObject.cpp:160`) | the table gives an offset for each part, the area gives the place | the place of the whole and the offset of the part. The VEF field with the comment "unknown field" stays unread |
| D991 | a part gets its times in the wrong order, so its duration wraps around (`VEFObject.cpp:71`, `116`), and an animation whose parts are all over, or that has none, stays in the area for ever | `CreateCell(res, start, end)`; nothing is shown any more | the right order, and the whole ends when no part is or will be shown |
| D992 | a cone does not add its offset for targets at exactly the same height, so a cone to the east-south-east or a similar direction misses who stands right in it (`Projectile.cpp:1132` to `1141`) | "also take orientation correction factor into account" is done only for the others | add it to 0 and 180, too |
| D993 | a child that fills the area loses up to 7 of its speed in 16 bits without a sign, so one of a slow projectile gets about 65530 (`Projectile.cpp:1621`) | "a bit of difference in case crowding is needed" | at least 1. The draw stays |
| D994 | the level of a wild mage: the second question in one cast gets a modifier of 0, `SpellCast` forgets it before the cast ends, so the projectile rolls and tells another one, and that one is left for the next cast (`Actor.cpp:5276` to `5301`, `Scriptable.cpp:956`, `1036`, `1402`) | "avoid rerolling the mod, since we get called multiple times per each cast. TODO: also handle a reroll to 0" | one roll and one message for each cast, also if it is 0, and each question in the cast has it. It ends with the cast, also with one that fails or is cut off. Casts in a surge keep it, as `Scriptable.cpp:1529` says |
| D995 | one bit of `PTF_TRANS_BLEND` is enough for `BlitFlags::SRC`, which then wins over the mode of the single bit (`Projectile.cpp:1994` to `2002`; finding 7 of the review) | "blend modes are mutually exclusive" (`Sprite2D.h:30`), and `Projectile.h:177` to `180` gives each combination its own function | both bits: `SRC` only. One bit: only the mode of this bit |
| D996 | the projectile of a spell at the dead follows its target, as `GetSpellDistance` compares with 0xff000000 and never answers 0x7fffffff (`GSUtils.cpp:2050`, `Scriptable.cpp:1069`; finding 10) | "0x7fffffff means the spell doesn't need distance", which `Spell.cpp:351` gives for `TARGET_DEAD` | it is launched as `.Unfollowed`. The question for the distance stays. WS-13 takes the same answer for walking to the target |
| D997 | a negative size of a tile in a PRO file makes the loops for fragments run until 32 bits wrap (`Projectile.cpp:1480`; finding 11) | a broken file hangs the game | 0 and less is 64. Undefined in C++, so a Blood test only |
| D998 | sparks are removed if their area is updated twice within 33 ms (`Particles.cpp:247`, `Map.cpp:1101`) | "emulate 30 FPS" shall slow them down, not end them | they stay as they are until the time is over |

D839, D969, D971, D972, D973, D976 and D977 were found like this before and are fixed already.

How to compare with the committed lines, which show C++: list the lines that differ as known differences, or let the helper of the test do what C++ does (as `step_like_cpp` does), for example forget the modifier between two steps for D994. Never in the code of the port.

## Perhaps intended, ported as it is, for the user

1. A surge that only changes the projectile applies the effects on the caster to him and also puts them on the projectile (`Scriptable.cpp:760` to `775`).
2. The effects of a projectile that are not for the target ask for immunity a second time, so a counted protection can go down twice (`Interface.cpp:3716`).
3. A projectile that is thrown back hits its caster in the same tick, and does not ask for his immunity (`Projectile.cpp:363`).
4. An area projectile whose caster is gone turns enemies and allies around, if its file asks for one of them (`Projectile.cpp:965`).
5. The first part of a composed animation that ends, ends all (`VEFObject.cpp:154`).
6. A magic device that fails costs its charge and the aura (`Actor.cpp:9559`).
7. `CanCast` lets a spell of another kind than wizard, priest or innate always fail (`Scriptable.cpp:1146`).
8. A spell with a casting time of 0 keeps its caster invisible, also a hostile one, and nobody recognizes it (`Scriptable.cpp:1291`, `1334`).
9. `CastSpell` at a region or a door only keeps its place, and `CastSpellEnd` then casts nothing. The comment says "use its position" (`Scriptable.cpp:1298`). It depends on which end the scripts of WS-13 call.
10. An item used at a place keeps `PSF_FLYING`, one used at an actor loses it (`Actor.cpp:9927`).

## After the corrections
- D996 is wider than the comparison: `SetTarget(tar, fake)` returns before it sets a goal (`Projectile.cpp:845` to `849`), so such a projectile stays at its start, although the comment in `CastSpellEnd` says "if the projectile doesn't need to follow the target, then use the target position". Blood: `.Unfollowed` flies to the place where the target is at the launch, does not follow it afterwards, and still hits it. A target that is not there leaves the projectile where it is, as before.
- Open point 11: hiding an overlay also restarts the end of one with the same name that is already fading (`Actor.cpp`, `RemoveVVCells`). With D989 two of a name can exist at once, so its closing sound can be heard twice.
