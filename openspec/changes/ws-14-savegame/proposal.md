# WS-14 Save and load

## Why

The formats of saved games can be read and written since WS-06, and the world lives since WS-11. Nothing connects the two: no function makes a world out of a saved game, and none collects the world for a file.
`World.areas` also only grows, as an area can only go after it was saved. WS-15 and WS-16 need a game that starts, is saved and is loaded. The plan of the workstream is `migration/blood/ws-14-savegame.md`.

## What Changes

- `gemrb.world` gets the way back: an actor, an area and the game become the values of `gemrb.formats` that C++ would write.
- `gemrb.world` gets the way in: a saved game with its world maps, changed files and custom strings replaces the game that runs.
- Areas that nobody needs are saved and dropped in the tick, as `Game::DelMap` does.
- The changed areas and stores stay packed in memory (`World.saved_files`) and not in a cache folder. `gemrb.res` reads an archive into such members. `unpack`, which only tests call, goes.
- Stage 2 fills `gemrb.save`: the list of saves, slots, quick saves and automatic saves, files that survive a full disk, pictures, and what is left of the inherited obligations.
- Two stages. Stage 1 is planned in slices, and only its requirements are in the specs of this change. Stage 2 adds its own before its tests.

## Known differences from C++

The C++ engine keeps these defects. Blood has the correct result. Each number gets its row in `blood/AGENTS.md` together with its section or test, not before (T625 refuses a row without one).
Only D1203 to D1208, D1211, D1213 and D1214 change the bytes that are written for the same state of the game. The user decided D1203 to D1207 himself, and that the saved game of D1213 is corrected. D1208, D1211 and the way in which D1213 is corrected follow his rule: what is lost and has a clear correction is corrected. What else would is an open point in `migration/blood/ws-14-savegame.md`.
**D1193, D1195, D1214 and those of stage 2 were only read.** No run has shown them yet. "Run" says whether C++ can show its result: the test coder runs it before believing the row.

Stage 1:

| Id | C++ behaviour | Blood behaviour | Run |
|---|---|---|---|
| D1190 | the loop over the areas goes on with the next number after an area has gone, so the area behind it is passed over until the next tick (`Game.cpp:1641` to 1645, 820) | each area is looked at once in a tick | yes, seen in slice 4 with three areas |
| D1191 | the spawns for leaving an area run again after each 15 ticks for an area that stays beside the current one, as they come before the questions whether it goes (`Game.cpp:766`, `IniSpawn.cpp:538`) | they run once, when the area goes | yes, seen in slice 4 |
| D1192 | a familiar in an area that goes takes the place of the first member, which ends the program without a party (`Game.cpp:796`) | without a party it stays where it is | yes, seen in slice 4: it ends C++ |
| D1193 | a saved game that cannot be read ends the program, after parts of the running game have gone (`Interface.cpp:2527` to 2641) | everything is read and checked first. On a failure the running game goes on. Of the areas only the one that the game enters has to be good | it ends C++ |
| D1194 | a member whose creature cannot be read is a null pointer that joins the party (`GAMImporter.cpp:459` to 485, 177, 195) | he is left out, with a line in the log | yes, seen in slice 3: it ends C++ if the creature is missing. One with a wrong signature is loaded |
| D1195 | the areas that were not visited since loading are read from the folder of the loaded game while it is played. If the player deletes or replaces that game, or a copy fails, they are lost (`SaveGameAREExtractor.cpp`) | the members are in memory from loading on. An area that cannot be unpacked is kept as it is, with a line in the log, and only its visit is an error | no, files of a user |
| D1203 | a creature with a local variable beside an effect with the opcode 187 that waits and stores another one: fewer effects are counted than written (`CREImporter.cpp:1919` to 1932, 2560, 2722) | the right number | yes, seen in slice 1 |
| D1204 | an exported character of BG1 or PST with a local variable, or with an effect of the opcode 187, has short effects and a size in its header that counts long ones. The variable is lost (`CREImporter.cpp:508`, 519, 529) | effects of version 2, as the same creature has in a saved game, and the right size | yes, seen in slice 1 |
| D1205 | in IWD2 the recovery of morale is cut to a byte before it is divided by 60, so 7 is saved as 2 (`CREImporter.cpp:2226`) | it is divided first | yes, seen in slice 1 |
| D1206 | the traps of a loaded area are only saved after some updates, when they wait again. An area that is saved before, or that is never the current one, loses them (`AREImporter.cpp:2436` to 2476, `Map.cpp:851` to 884) | they are saved | yes, seen in slice 2 |
| D1207 | somebody whom an area of IWD2 enables in spite of his difficulty is saved with his margin but without the flag, so he goes away when the saved area is loaded (`AREImporter.cpp:1136` to 1146, 2226) | the margin that has no meaning any more is saved as 0, and he stays | yes, seen in slice 2 |
| D1208 | the mode Heart of Fury of IWD2 is lost by saving (`GAMImporter.cpp:139`, 656, 816) | it is saved | yes, seen in slice 3 |
| D1209 | a saved game with more places for the way back than members plus one ends C++ (`GAMImporter.cpp:292`, 301, `Game.cpp:1142` to 1180) | all places are loaded | yes, seen in slice 3 |
| D1210 | the variable `DICTIONARY_GITHZERAI_HJACKNIR` of PST has a space in its name after loading, so no script finds it (`GAMImporter.cpp:213` to 219, 751) | the space is taken out again | yes, seen in slice 3 |
| D1211 | a thing that was sold to a store of PST is saved with 56 random bytes (`Store.h:87`, `STOImporter.cpp:330`) | they are 0 | yes, seen in slice 3 |
| D1212 | the real time of PST is written but not read, so timers of scripts that use it end much too late, or never (`GAMImporter.cpp:119`, 833, `Triggers.cpp:785` to 805) | it is read back | yes, seen in slice 3 |
| D1213 | somebody who left the party in IWD2 is counted in the saved game but not written, and C++ ends when it loads it (`GAMImporter.cpp:613` to 618, 1054). His area does not have him either (`Game.cpp:368`, `Map.cpp:178`) | he is written among the others as in all other games, and loaded again, without the upgrade of the Heart of Fury mode. The original IWD2 cannot read such a file (the comment at 1056), but the file of C++ is broken in the same case | yes: the game seen in slice 3, the area in slice 4 |
| D1214 | somebody outside of the party who is selected when his area goes keeps his flag `Selected` but is not on the list any more, so he cannot be added to the selected ones when he is back, and is saved as selected (`Game.cpp:812`, 606, 612, `GAMImporter.cpp:858`) | the flag goes too | read, a vector would need a build of the generator |

Stage 2, to be confirmed by its planner:

| Id | C++ behaviour | Blood behaviour | Run |
|---|---|---|---|
| D1196 | the older save is deleted before the new one is written, and the quick saves are moved on and deleted even before the question whether the game may be saved (`SaveGameIterator.cpp:583` to 609, 648 to 656) | the older save goes last, after the new one is complete on the disk | yes |
| D1197 | no result of writing is checked, so a full disk gives a damaged save and the message that it was saved (`DoSaveGame` 385 to 453, `Interface.cpp:3752` to 3783, 3808 to 3965) | every write is checked. A failure leaves the older save and tells the player | no |
| D1198 | the loop that moves quick saves on reads behind the end of its list and never the first entry (`SaveGameIterator.cpp:374` to 382) | each one moves on by one, the oldest first | undefined |
| D1199 | the path of a quick save has no separator between `SavePath` and its folder, so it only works if `SavePath` ends with one (344) | the path is joined | yes |
| D1200 | the name of a save goes into the path as it is, so `/` and `..` lead out of the folder (565, 637) | see "Files of the user" in `design.md` | no |
| D1201 | the picture behind the last one counts as there (`SaveGame::GetPortrait`, 132) | there is none | read |
| D1202 | the replacement of NPCs by stronger ones divides by the size of an empty party (`CheckForReplacementActor`) | nobody is replaced | it ends C++ |

## Out of scope

- The fields and files of the enhanced editions (`HAS_EE_EFFECTS`): the world map inside of the SAV, `ares.blb`, their replacement by level in `GAM`. Comment `// not ported: EE (<file>:<line>)`, no D number.
- The windows for saving and loading, and their functions for Python (WS-15). The main loop, the question when to load, and filling `World.texts` and `World.note_labels` from the TLK (WS-16).
- Saving from other threads. C++ does not either.

## Decisions

Mode auto, so the recommended option was taken each time.

| Question | Options | Taken, and why |
|---|---|---|
| How many stages | 2; 3 with the disk and the slots apart | 2. The writers of the formats exist, so stage 1 is the world both ways (about 4.0k lines of C++ with much that is only layout), and stage 2 the files (about 1.1k) |
| Order | the list of saves first; the live world first | the live world. WS-13 and WS-16 need dropping areas, loading and `change_map`. Nobody waits for slots |
| Changed areas and stores | a cache folder as in C++; packed in memory | in memory. No half written cache, no file of a loaded save is needed later (D1195), and `SaveGameAREExtractor` is not needed. All 161 members of the save of BG1 in the fixtures are 482 KB packed |
| `gemrb.res.unpack` | keep it beside the new function; replace it | replace it. Only tests call it. R32 changes with T102 and T104 |
| Order of the members in a SAV | the order of the folder; sorted by name | sorted, custom strings last. The order of C++ is that of `readdir` and of a hash table, so nothing can depend on it |
| Where the collectors live | `gemrb.save`; `gemrb.world` | `gemrb.world`, as they read fields that only this package sees |
| How the coders of stage 1 compare bytes | hashes; the files | the files that C++ wrote, committed. A failing test can then name the field. They are small, as they come from the demo and the fixtures |
| D60 to D73 | leave out the fields; give Blood's value the defect before comparing | the second. So all other bytes of the same record are compared |
| Encoding of names | the world keeps the raw bytes; loading and saving a game need `Iconv` | the second. Neither runs in the tick. An area has no such names except the notes of PST, which keep their raw bytes |
| Variables beside unprocessed effects, open point 8 | the wrong count of C++; the right count | the right count, decided by the user on 2027-01-01 (D1203), as nobody can read what C++ writes. All other open points stayed as in C++ at first: the prompt of the user says that a correction which changes the written bytes is not made but listed. So does the number of places in open point 5 |
| Open points 9 and 10, and what slice 2 finds | as in C++ until asked; the recommendation | the recommendation, decided by the user on 2027-01-01 without further questions. What C++ loses and what has a clear correction gets a number (D1204 to D1207). What is unsure stays as in C++, as an open point |
| Open points 4 and 7 | as in C++; the recommended options | the recommended options, chosen by the user on 2027-01-01: the real time of PST is read back (D1212), and a saved game of IWD2 that somebody left can be loaded (D1213). At first it had 0 others, and he was saved with his area. The review found that he lost his name, his voice and his statistics there, and got the upgrade of monsters in Heart of Fury. So since 2027-01-02 he is among the others of the game |
| A damaged area in a SAV | refuse the saved game; load it without that area | load it, after the review (finding 18), as C++ does: the player would lose the whole game for an area that he may never visit again. Only the area that the game enters is checked (finding 20), as the running game has gone when `enter_game` fails. A damaged store is refused as in C++ (`SAVImporter.cpp:54`) |
| D1190 and D1191 | port as they are, as they change when things happen; correct them | correct them. They change the course of the game, as other corrected defects do, and not how a state is written |
