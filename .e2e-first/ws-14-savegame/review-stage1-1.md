# WS-14 stage 1, review

Part A (slices 1 to 3) is `git diff 072941c8e 9ad24cf51 -- blood`, and its findings 1 to 17 describe that state. Part B (slice 4 and the corrections) is further down.
All findings come from reading. Only the wrong versions in `mutants-1.txt` beside this file were run.

## High

### 1. `impl`, `spec`: one letter outside of the encoding makes saving impossible

- **State:** a member has a name or a sound folder with a letter that the encoding of the game does not have, such as "Łukasz" in a game with CP1252.
- **Blood:** `game_writer.blood:59` and `:65` pass on the error of `encode`, which fails with `EncodingError.Malformed` (`encodings.blood:20`, `iconv.c:25`). So `save_game` fails as a whole. `save_character` does the same (`actor_writer.blood:112`, `:113`).
- **C++:** `TLKStringFromString` logs an error and gives an empty text (`StringConversion.cpp:117` to `120`, `144`). `GAMImporter.cpp:977` to `979` and `1011` write that, and the game is saved.
- **The player loses:** every later save, for as long as this member is in the party or kept by the game.
- **Spec:** the design gives `save_game` the clause `fails EncodingError` (`design.md:364`) and does not say what the player gets.
- **Correction:** never fail for a name. Write an empty one as C++, or leave out only the letters that do not fit, which needs a D number. Log a line. `decoded_text` does the same when loading.
- **Test:** none saves such a name. One is needed for a name and for a sound folder.

### 2. `impl`, `spec`, `test`: who leaves the party in IWD2 loses his name and voice (D1213)

- **State:** IWD2. A member whom the player has made and named leaves the party. The game is saved and loaded.
- **Blood:** the name that the player typed is in no creature file, as its `long_name` is the number `NO_TEXT`. Only the record of a member in the GAM has the text (`game_writer.blood:45`, `:59`). D1213 writes no such record for him (`game_writer.blood:14`). His area has only his script name (`area_writer.blood:67`). After loading, `long_name` and `short_name` are empty and `sound_set`, `sound_folder` and `extra_settings` are gone. They stay so when he joins again, and the next save keeps the loss.
- **C++:** has him with his name in the running game (`Game.cpp:368`), and ends when it loads the saved one. So there is no result to compare.
- **The player loses:** the name and voice of a character of his own, for good.
- **Spec:** open point 7 names only kills, favourites and quick slots as lost. T851 says "with his name", which the reader takes for the shown one.
- **Test:** `T851 who has left is in the saved area of IWD2 (D1213)` sets `core.name` itself and looks for that. It never looks at `long_name`, and so cannot notice this.
- **Slice 4 makes it worse:** as soon as he goes with his area, he loses the name without saving and loading, and there C++ keeps it.
- **Correction:** the record of a member has to be kept somewhere. The user chose "0 others", so he has to decide where. One way is to write him as another one of the GAM with the right count and places, and to let `load_game` keep him.

### 3. `impl`: who leaves the party in IWD2 gets the upgrade of monsters in Heart of Fury (D1213 with D1208)

- **State:** IWD2 with Heart of Fury. A member leaves, and the game is saved and loaded.
- **Blood:** he comes from the area with the slot 0 (`area_loader.blood`, `load_area_actor`, calls `load_actor(own)`). `strengthen` (`stats.blood:138` to `155`) leaves out only members and those with `MC_HOF_UPGRADED`, which a member never gets. `hard_mode` is 1 again since D1208. He gets 3 times his hit points and 80 more, 10 more in each ability and 12 more levels in each of his classes. That is in his base values, so he keeps it when he joins again and in every later save.
- **C++:** has the same rule (`Actor.cpp:10641` to `10665`), but it never loads him from an area.
- **The player loses:** the true values of his character. He can also do it on purpose, once for each member.
- **Slice 4:** the same happens without a saved game, when his area goes and comes back.
- **Correction:** `leave_party`, or the writer of the area, marks who was a member, for example with `MC_HOF_UPGRADED`. This changes a byte, so it belongs to D1213.
- **Level:** it is rare and the player gains something. I call it high because it changes a character for good.
- **Test:** none has both, Heart of Fury and somebody who left.

### 4. `test`: nothing tests what loading over a running game throws away

- **State:** a game runs, with its areas, stores and changed files, and the player loads another one.
- **Rule:** `clear_game` (`game_loader.blood:79`) removes areas, actors, stores, paths, sounds, events and changed files, and `finish_game` replaces maps and custom strings.
- **Test:** each test of `load_game` begins with a world without areas, stores and changed files, or loads the same game again. All give `maps: [], files: []` and empty strings. So a line missing in `clear_game` fails no test.
- **What it would cost:** `load_area` takes an area that is there already. The old game's chests, doors and dead would be in the loaded game and in its next save.
- **The code is right.** Only the test is missing. One test with an area, a store and a saved file in the running game is enough, and it can also check that maps, files and strings of the loaded game arrive.
- The wrong versions g06, g07 and g08 show it. I expect all three to survive.
- T850, T853 and T858 of slice 4 may close it. I look at this again in part B.

## Medium

5. `impl`: a thing with a number of days (`expired` up to 255, only from files of the original games) takes the hour of the old running game while the members load (`game_loader.blood:54`), and `resolve_expiry` does nothing afterwards. So it can break at once or much too late. C++ does the same (`Interface.cpp:3249`). Copied on purpose, but without a D number or open point.
6. `impl`: a member of IWD2 who is deleted (`tick.blood`, `delete_actor`) stays in `game.npcs` without an area, and since D1213 he is in neither file. C++ counts him and ends at loading.
7. `impl`: the others of a saved game of IWD2 from another program are dropped without a line in the log, as `add_npc` refuses all of them. C++ does so too with its default option.
8. `impl`: the others, and members without a creature of their own, are made with the Heart of Fury mode of the running game and not with that of the saved one (`game_loader.blood:56`, `:68`). C++ has the same order.
9. `test`: D1194 leaves out the last of two members and looks only at the numbers. Nobody in the middle is missing, and slots, selection and the viewed one are not looked at. By reading, `enter_game` closes the gap.
10. `test`: the test gives the name from `world.texts` itself if Blood has none (`put_text` in `saved_games_tests.blood`). Only the second member of the changed games of IWD and IWD2 tests the rule.
11. `test`: no creature has more than one variable in `core.locals`, and no area or creature has the script "None".
12. `test`: `familiar.2da`, `startare.2da` with 9 rows and `PlayMode`, saved games of IWD with places, and the magic bit of things in containers have no test. By reading they are as in C++.

## Low

13. `impl`: modal states above 5 become 0 (`game_loader.blood:165`, `game_writer.blood:58`). C++ keeps the number.
14. `impl`: who left in IWD2 after his game was loaded has the home 0,0 in his area, which then is also his destination. `Map.cpp:2050` ignores a home of 0,0.
15. `impl`: a member without a creature of his own is made with the slot 0. C++ passes `PartyOrder` (`GAMImporter.cpp:484`), so only the first one is. No known saved game has one.
16. `impl`: `consolidate_party` ends early, before the refresh, if two members have the same slot. C++ never ends there.
17. `impl`: the area of an encounter is saved with the map if the game is saved during it, and cannot be removed after loading. C++ relies on saving being forbidden there (`WorldMap.cpp:473`), which is the rule of a later stage.

Medium: 8 (5 to 12). Low: 5 (13 to 17).

# Part B: slice 4, at f10baea5d

## Findings of part A

- 1 is right now: an empty name as in C++, and nothing fails. `T851 a name with a letter that is not in the encoding` shows it for the GAM and the exported character, with the name and the folder.
- 2 is right now: he is among the others of the GAM and is kept after loading. The tests of D1213 compare his names, sounds, statistics, levels and things, with his area loaded and gone.
- 3 is right now: loading the others of IWD2 switches the mode off, and his area does not have him any more. Tested with Heart of Fury on.
- 4 is closed by `T848 a game that is loaded over a running one`.
- Also settled by the changes: 6, 7 and 14, and of 12 all but the magic bit of things in containers.
- A damaged creature inside of a GAM costs only its character. Tested for the first and the second of two members, and that the file of his name does not replace him. `enter_game` closes the gap in the slots.

## High

### 18. `spec`, `impl`: one damaged area makes the whole saved game unusable

- **State:** one area in the SAV cannot be unpacked, or its size is another one than the archive says. All other files are good.
- **Blood:** `read_members` (`saved_areas.blood:145`) unpacks each member, and `read_saved_world` refuses the whole game.
- **C++:** passes over the packed areas when it loads (`SAVImporter.cpp:46` to `49`) and unpacks one only for the visit (`SaveGameAREExtractor.cpp`, `extractARE`). It never compares the size. So the game is loaded, and only that area cannot be visited. A damaged store does end loading in C++ (`SAVImporter.cpp:54`).
- **The player loses:** the whole saved game, for an area that he may never visit again.
- **Spec:** the text of D1193 and the cases `ar0110.are no zlib` and `ar0110.are other size` of T850 want the refusal. The row of D1193 says that C++ ends there, which is not so for an area. T850 in the specification names only cut files.
- **Correction:** keep the area as it is, with a line in the log. D1195 has the error at the visit already. Loading then treats it like an area that can be unpacked but not parsed.
- **Level:** high by the measure "a saved game cannot be loaded". It needs a damaged file, so it is rare. The user can also confirm the refusal.

## Medium

19. `impl`: a party that comes back to an area that was kept after its spawns for leaving came does not get them when it leaves again. `used[1]` stays until the area is loaded anew (`spawns.blood`, `has_exit_spawned`). C++ makes them again. To correct it, `used[1]` has to be 0 again when the area becomes the current one. This belongs to D1191, and no test has this way.
20. `impl`: if the area that the party stands in can be unpacked but not parsed, `load_game` succeeds and `enter_game` fails, after the running game has gone. This breaks the promise of D1193 for that one area. C++ cannot go on there either. Checking the area of the first selected member in `read_saved_world` would be enough.
21. `impl`: one creature in an area that cannot be read still refuses the whole area (`formats/area.blood:731`), while in a GAM it costs only its character. C++ reads on. The things in that area are lost for the player then.

## Low

22. `test`: nothing saves twice without loading in between. By reading, both saves are the same.
23. `impl`: who left the party in IWD2 and is then replaced by somebody of the same name (`replace_namesake`) belongs to his area again, and gets the upgrade of Heart of Fury when that is loaded.

Part B: 1 high (18), 3 medium (19 to 21), 2 low (22, 23).

## Answers to the questions

- **An area that cannot be parsed when it is visited:** right for a way out of the current area. `move_to_new_area` loads it first, and if that fails the party stays and can go elsewhere. The damaged file is kept and saved again, so nothing more is lost. Only finding 20 has no way out.
- **Other files of a SAV:** C++ unpacks them into its cache, and saves of them only `.wmp` and `.blb` (`Interface.cpp:3065`). The only saved game of an original engine in the repository, the one of BG1, has none. I had no saved games of the other four, so for them this is open.
- **What an area loses:** what goes through the file is as in C++ (part A, and `left.are`). Kept NPCs stay with the name of their area and come back. Familiars come along, and summoned ones stay in the file. The actor of a cutscene keeps the area. References by number find nobody afterwards, as numbers are not given twice. Waiting paths, sounds and the selection are cleared. Projectiles on their way go, except traps, as in C++.
- **`save_all`:** it changes only what C++ changes too: the stores are closed, empty piles go, and an area with NO_SAVE loses its changed file.

## Wrong versions

Run once at f10baea5d: 39 caught, 0 survived, 0 not run. So there is none whose level has to be decided.
The list of part A had 28. Three were taken out: a01 and a03, as the code of the first D1213 is gone, and c08 (the order of the known spells) to stay below 40. So c08 was never run. Fourteen are new, for slice 4 and the corrections. a02 and g01 were rewritten for the new D1213, and g06 to g08 now name the new test.

# Reading of part A

## Read and found right

Header, stats, effects, variables, things and books of creatures; exported characters; all lists of an area; header, members, variables, maze, familiars and places of a game; maps (`GetAreaStatus(true)` included) and stores; D1203 to D1212. In the other games nobody falls between the game and the area.

Not checked: the code that only the enhanced editions reach, and the C++ generator of the vectors.
