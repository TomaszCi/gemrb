# Review 1 of stage 5, `ws-11-world`

Verdict: not clean. No critical finding. 6 important and 9 minor ones.

Paths: Blood files are below `blood/world/` of `/tmp/claude-1000/s/828893521617/scratchpad/stage5`, C++ files below `gemrb/core/`.
"Run" means that I ran the Blood code with this input. The C++ side always comes from reading, as C++ builds were not allowed.

## Findings

### Important

1. **impl, important: "Heal Party on Rest" rests too long with a bonus on the hit points.**
   - Blood `rest.blood:459-468` subtracts the base hit points from the modified maximum. C++ `Game.cpp:2054` (`MissingHP`) subtracts the modified ones.
   - Input (run, BG2): base 20, modified 28 of 28, the option on, `rest_party(0, .None, 1)`. Blood rests 56 hours. C++ needs no healing after the first 8.
   - The comment "as a rest cannot heal those" hints at a deviation, but the list D830 to D844 does not have it.
   - Fix: use `actor.stat(IE_HITPOINTS)`. If a penalty on the hit points then makes an endless loop, keep the guard only for that case and give it a D number after a run of C++.

2. **impl, important: IWD2 takes NPCs that C++ refuses.**
   - Blood `party.blood:348`. C++ `Game.cpp:969` returns -1 with `RULES_3ED` and `SaveAsOriginal`, which is 1 by default (`InterfaceConfig.h:99`).
   - Input (run): game files of `iwd2`, any creature, `add_npc`. Blood returns a place, C++ -1.
   - Fix: return `.None` with `RULES_3ED`, after the two checks for known members. No test calls `add_npc`.

3. **impl, important: wrong song in a subarea when the last master area is not loaded.**
   - Blood `game.blood:110` (`play_area_song`) looks only through `world.areas`. C++ `Map.cpp:2233` calls `GetMap(LastMasterArea, false)`, which loads the area.
   - Input (run, BG1): current area is no master area, its song is -1, `last_master_area` is `AR0110` and not loaded. Blood plays 19, C++ the song of `AR0110`.
   - Fix: load the area, or at least read its songs. Otherwise mark it with `shortcut:` and an owner.
   - Related: `silentAreas` (`Map.cpp:2207`), which stops C++ from loading the area again and again, is missing too.

4. **spec, important: functions of `Game` are missing without a mark or an owner.** `design.md:87` gives all of `Game.*` to stage 5. These names occur neither in `design.md` nor in `blood/world`:
   - `DelMap` (`Game.cpp:750`) and unloading areas with `MAX_MAPS_LOADED`, with `ExitSpawn` and the familiar who comes to the protagonist
   - `PlacePersistents` (831), `SetMasterArea` (730), `ConsolidateParty` (307)
   - `PartyMemberDied` (1342), `ReactToDeath` (1373), `SetFamiliar` (1187)
   - saved and plane locations (1137, 1162), `SetControlStatus` (1408), `SetExpansion` (2443)
   - `RemainingTimestop` and `IsTimestopActive` (2514, 2520), `RandomEncounter` (2525), `ResetPartyCommentTimes` (2539)
   - Fix: port each one, or name its stage in the boundaries of `design.md`.

5. **test, important: rules that can be broken without a failing test.** Each line is a wrong version that survived the test file of its module:
   - `is_game_over`: Team treated like Yes, and No ends the game too. The rule itself is right (probe P7).
   - T597: `count_of_kind < total_quantity` with `<=`, interval `>=` with `>`, chance `>` with `>=`
   - spawns: modes `i` and `e`, both directions of `find_safest_point`, `KAPUTZ`, `NO_NEW_VARIABLES`
   - songs: -1 (last master area) and -2 (song of the hour)
   - infravision, two versions, one of which switches it off completely
   - T592: frequency of the banter, chance of comments about the area, limit of the boredom
   - rest: familiars do not rest, a familiar in a forbidden area, the roll of the text dream, repeated rests, the constitution bonus column (`hpconbon`)
   - journal: the limit of experience. World map: `nearest_area` stops at a full 100 instead of 1000.
   - `add_npc` without the check for members. `respawn_nameless` without giving back the hit points.
   - No test calls `add_npc`, `move_viewport`, `reverse_party`, `send_hot_key`, `is_targeted` or `only_npcs_selected`.

6. **test, important: the new cleaning of the search map in `leave_area` has no test.**
   - `world.blood:251` (`clear_mark_of`) can go, and all 17 tests of `paths_tests.blood` still pass, "T573 no mark is left in an area that the actor has left" too. That test compares the map with a copy made after the move.
   - The code is right (`Map.cpp:2574`). Fix: compare with the map before the actor was painted.

### Minor

7. **impl, minor: a short rest removes too little intoxication.**
   - Blood `rest.blood:413` and `:436` divide first. C++ `Scriptable/Actor.cpp:9358` (`Actor::Rest`) has `hours * hour_sec / rate`.
   - Input: CON 19 (rate 24), rest of 2 hours, intoxication 70. Blood leaves 46 (run), C++ 45. Outside IWD, more than one hour before an interruption needs a missing creature file.
   - Fix: `hours * 300 / rate`. The case of rate 0, where C++ divides by zero, is only in a comment and not in the list.

8. **impl/spec, minor: `save_selected_point` and `save_selected_facing` without a scope.**
   - Blood `formats/spawn.blood:224` writes to GLOBAL. C++ `IniSpawn.cpp:458-476` leaves the context empty, and `GSUtils.cpp` (`SetVariable`) then takes the first 6 characters as the scope. `MyPoint` becomes the variable `t` of the area `MyPoin`, so nothing is stored.
   - Fix: do the same, or add it to the entry about `GLOBAL::x`.

9. **spec, minor: `GLOBAL::x` still has no number** (`design.md:697`, "to confirm"). `spawned_line` in `spawns_tests.blood:111` removes the variables, so the vectors do not show the difference. Fix: run C++ and give it a number.

10. **impl, minor: `UpdateProjectiles` is missing in `update_timer`** (`timer.blood`, C++ `GlobalTimer.cpp:159` and `:172`), without `shortcut:`. Fix: a comment that names stage 12.

11. **impl, minor: the length of a tick is constant** (`timer.blood:37`). C++ takes half of "Maximum Frame Rate" (`Interface.cpp:481-483`). Input: the option at 60. Fix: a setting, or a comment with an owner.

12. **impl, minor: `find_safest_point` skips points at 0.0** (`spawns.blood:328-336`, C++ `IniSpawn.cpp:164-175`). C++ takes over their orientation, and such a point also resets one found earlier. Input: `[100.100:1],[0.0:2]`, both out of sight. Fix: skip only malformed points.

13. **impl, minor: `respawn_nameless` does nothing without a spawn file** (`spawns.blood`, `let .Some(file) = map.spawn_file`). In C++ `LoadIniSpawn` (`Map.cpp:2789`) always makes the object, so he comes back where he is. Fix: note for stage 6 that every area gets at least `SpawnFile.empty`.

14. **impl, minor: two comments are not true.**
    - `lock.blood:230` says "until stage 5 has share_experience". It is there now, but still not called.
    - `game.blood:27` says that `npclevel` only replaces members with character files. C++ also replaces NPCs with creature files when an area loads.

15. **spec, minor: `load_area` leaves out the actors who come with the party** (`PlacePersistents`). The comment at `area_loader.blood:54` says so but names no stage. Fix together with 4.

## Scenarios

| Scenario | Caught at least one wrong version | Gap |
|---|---|---|
| T590 | yes | end of the game, songs |
| T591 | yes | infravision, `add_npc` |
| T592 | yes, fades | banter, comments, boredom |
| T593 | yes | familiars, text dreams, repeated rests |
| T594 | yes | none found |
| T595 | yes | limit of experience |
| T596 | yes | `nearest_area` |
| T597 | yes | quantity, interval, chance, modes `i` and `e`, safest point, scopes |

## Wrong versions

52 tried, each against one test file. 22 caught, 29 survived, 1 not valid. The copy was equal to the original again afterwards.

**Caught (22)**
- party, game: dead members counted, `party_overflows` with `>=`, `leave_party` keeps the slots
- timer: fade one step too far
- rest: day until 21, movies of day and night swapped, map does not change with the day, doors of BG1 stay, day map fallback
- journal: highest reputation 199, lowest reputation ignored, gold without the limit
- calendar: months of one day counted. World map: encounter with `>=`. Travel: cutoff of NPCs at exits
- spawns: party stays at the entrance, deadline, visible points, mode `r` without a draw, difficulty, locals
- paths: path stays when the actor leaves (T573)

**Survived (29)**
- the 27 of finding 5: game over 2, songs 2, infravision 2, timer 3, rest 5, journal 1, world map 1, `add_npc` 1, respawn 1, spawns 9
- the mark of finding 6
- healing by modified hit points, which is the C++ rule of finding 1. No test decides between the two.

**Not valid (1)**: detox, as my change computed a third value. The probe for finding 7 replaces it.

## Compared and found right

- `advance_time`: order, weather bit, songs, change of the map and the movie. Like C++, it reports no ambients. Probe P5 agrees for 5, 6, 7, 12, 20, 21 and 23 o'clock.
- `change_area_map` with its fallback, `start_weather`, `rest_refusal`, `pass_hours`, order of `rest_once`, time after repeated rests, draws of the text dream
- `is_game_over` for No, Yes and Team with the first, the second and both members dead (probe P7)
- Spawns: draws and their order, interval and hours, groups, `KAPUTZ`, `NO_NEW_VARIABLES`. Modes `i` and `e` and the safest point also with probe P6.
- join, leave, swap, select, infravision, start position, `party_overflows`
- journal, chapter, reputation, gold, `share_experience`, bonus for the difficulty
- timer: fades, shaking, viewport, draws of banter, comments and boredom
- calendar, world map with D833, encounters
- `UseExit`, `MoveToNewArea`, `ClearTrap`, `SeeSpellCast`, `Shout`
- `move_actor` and `remove_actor`: path and mark as in `Map::RemoveActor`. After `remove_area`, `search_paths` drops the requests of actors without an area.
- Conversions between signed and unsigned numbers wrap and do not trap (probe). I found no endless loop and no trap on bad data in stage 5.

## Wanted vectors

- rest with modified hit points above and below the base, with "Heal Party on Rest"
- interrupted rest of 2 to 7 hours with a missing creature file and CON 19
- `AddNPC` in IWD2
- songs -1 and -2, with the last master area loaded and not loaded
- modes `i` and `e`, `find_safest_point` with a point at 0.0, `KAPUTZ`, `NO_NEW_VARIABLES`
- `GLOBAL::x`, and `save_selected_*` without a scope
- `EveryoneDead` for the three modes, infravision, familiars at rest

## Not checked

- No C++ was built or run.
- I read only the names of the tests in `world_map_tests.blood` and `calendar_tests.blood`, and not the end of `travel_tests.blood`.
- No wrong versions for the `DisableRest` effect, the regeneration effect, `UseExit` rolls or experience of PST classes.
- I ran the nine test files of stage 5 and `paths_tests.blood`, and `blood check` passes. I did not run the whole suite (865 tests) again.
- Probes: `/tmp/claude-1000/s/828893521617/scratchpad/stage5-review/blood/world/probe5_tests.blood`. They fail on purpose to show the values. For P5 I copied the day files of `AR0100` in that copy as night files.
