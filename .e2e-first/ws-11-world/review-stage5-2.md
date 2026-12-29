# Review 2 of stage 5, `ws-11-world`

Verdict: one important finding holds the commit back. It has a fix of two lines, which I tried in my copy. The other findings can stay open.

Paths: Blood files are below `blood/world/` of the repository's state in `/tmp/claude-1000/s/828893521617/scratchpad/stage5-review2`, C++ files below `gemrb/core/`.
"Run" means that I ran the Blood code. The C++ side always comes from reading.

## Corrections to round 1

- Finding 8 was my mistake. `IniSpawn.h:69` and `:71` give both contexts the default `"GLOBAL"`. The code was right.
- Finding 9 was no new gap: it is D39 of `blood/AGENTS.md:140`.

## Findings

### Holds the commit back

1. **impl, important: `load_area` and `move_between_areas` do not put actors into the area as C++ does.** `party.blood:561` (`bring_back`) and `party.blood:571`. Nobody is ever in an area twice, but the order and in one case the area are wrong.
   - **a) Wrong order.** Input (run): three members and an NPC in `ar0110`, `remove_area`, then `move_party` to `ar0110`. `load_area` already enters all four, and then `move_between_areas` enters the first member again, who leaves and goes to the end. Blood has `1 2 3 0`, C++ `0 1 2 3`, as `Map::AddActor` (`Map.cpp:1719`) keeps an actor who is there. The order decides who acts and draws random numbers first.
   - **b) Members stay behind.** Input (run): two members in `AR0100`, `set_expansion(0)` with a start in `AR0110`, then `load_area("AR0110")`. `go_to_start` changes `area_name`, but `bring_back` only takes those without an area. In Blood nobody is in the new area. C++ `LoadMap` (`Game.cpp:886`) compares only `AreaName` and enters both.
   - Fix, tried in a copy: in `bring_back` use `actor.core.area != .Some(area)` instead of `actor.core.area.is_none()`, and in `move_between_areas` call `enter_area` only if the actor is not in `area` after loading. Both inputs are then right, and the tests of party, travel, game, spawns, rest and area_loader still pass.
   - After b) C++ also leaves the members in the list of the old area. Blood cannot do that with one area for each actor. This belongs in the list of differences, to be confirmed by a run.

### Can stay open

2. **test, minor: three rules of the new code have no test.** These wrong versions survive:
   - `bring_back` takes everybody who is in no area, whatever their `area_name`. Input for a test: an NPC without an area and with another name.
   - `bring_back` takes everybody with the name. This is the fix of finding 1, so its two inputs should become tests.
   - Every subarea with the song -1 becomes silent, even if the master area has a song. Input for a test: play the song twice and expect the same number.

3. **test, minor: the case "what is no point changes nothing" does not test that** (`spawns_tests.blood`, "T597 the safest place and the origin"). Without the `malformed` check it still passes, as the first point is used either way. Better input: `[400.900:1],[600.900:3],oops`, expected `600,900:3`.

4. **spec, minor: two lines of `design.md` are out of date.**
   - Line 712 leaves "members of the party who enter the area that `load_area` loads" to stage 6. `load_area` does it now.
   - Line 597 gives the experience for locks and traps to stage 5. `lock.blood` and line 712 say stage 8.

5. **spec, minor: the comment at `spawns.blood:492` says that in C++ each area has a file.** That holds only for games with SPAWN_INI, as `design.md` says correctly.

6. **spec, minor: two differences are only in the text of `design.md` and have no number.** They are the end of the repeated rests that heal nobody, and the recovery rate 0. In both cases C++ never ends or crashes, so a run cannot show a value. Fix: decide whether such cases need a number, as D37 and D38 have one.

## Findings of round 1

| Finding | State |
|---|---|
| 1 healing on rest | resolved, with tests |
| 2 `add_npc` in IWD2 | resolved, with a test |
| 3 song of the last master area, silent areas | resolved, with tests; one gap in finding 2 above |
| 4 missing functions | resolved. All are ported, public fields, or have a stage in `design.md`. `load_area` see finding 1 |
| 5 test gaps | resolved. All 27 wrong versions are caught now, and the six functions without a test have one |
| 6 mark in `leave_area` | resolved, the wrong version is caught now |
| 7 detox | resolved, with a test |
| 8, 9 | withdrawn, see above |
| 10, 11 projectiles, length of a tick | resolved by comments and `design.md` (stage 12, WS-16) |
| 12 point at 0.0 | resolved, with a test; see finding 3 above |
| 13 `respawn_nameless` | resolved by a comment and `design.md` (stage 6) |
| 14 comments | resolved |
| 15 `load_area` | resolved except for finding 1 above |

## New code compared with C++ and found right

- **Guard in `rest_party`**: it stops only if a whole rest changes the modified hit points of no living member while somebody still needs healing. Nothing would change in the next rest either, so it never stops a rest that C++ would finish. The rest that heals nobody is not counted in the message.
- `detox_of`: multiplies first, limit 100, 25 for each hour without the table.
- `play_area_song`: order of the checks, -2 before -1, the place in the list kept for the master area, 19 if the area does not load, silent areas asked first. 0xFFFFFFFF is a line that no list has, so the music ends as with `End()`. No caller keeps an index of an area over the loading.
- `add_npc`: order of the three checks.
- `consolidate_party`: slots as in C++. It stops only where C++ never ends.
- `place_persistents`: NPCs after the members. The missing replacement by `npclevel.2da` is marked for WS-14.
- `set_control_status`: all five operations, and no event for an unknown one.
- `set_expansion`: only bigger values, event before the change of places, `PlayMode` 2. The order of the members makes no difference.
- `remaining_time_stop` (sign as in C++) and `is_time_stopped`.
- `random_encounter`: no roll without a table or a row, one roll otherwise, first 4 characters and `10`. C++ also changes the name if it returns false, but its only caller does not use it then.
- `choose_spot` with `malformed`: a point at 0.0 leaves its orientation and resets the earlier one.

## New tests checked by hand against C++

All of these expectations are right:
1. Rests until all are healed, all five rows. C++ asks after the last member only, so the first one needs one more rest.
2. Rests that heal nobody: base 20, modified 15.
3. Sober after a part of a rest: rate 24 for CON 19 in `intoxcon.2da`
4. The end of the game, nine rows, and those who have just died
5. Songs of the last master area: 7, 1, 19, and the silent area
6. A battle with the song of the hour
7. Bits of the control
8. Slots without gaps, three rows
9. Characters that the game keeps, BG2 and IWD2
10. Limit of experience: 2000000 for FIGHTER, 2001000 for RANGER in `xpcap.2da`
11. Encounters by reputation
12. The safest place and the origin, four rows
13. Where the variables of spawns are
14. How long the time stands still

## Wrong versions of the new code

16 tried, each against one test file: 12 caught, 4 survived.

- **Caught**: guard with the condition turned around, guard that never renews its values, detox that divides first, time stop without the sign, silent area not remembered, song of the master area always that of the day, event for an unknown operation, `add_npc` allowed in IWD2, `consolidate_party` with one step only, members after NPCs, expansion with `>` instead of `>=`, encounter with `>=`
- **Survived**: the two of `bring_back`, every subarea silent (finding 2), `malformed` ignored (finding 3)

I also ran 28 survivors of round 1 again (the 27 rules and the mark). All are caught now. Three needed another form or another test file, as code and tests have moved.

## Wanted vectors

- `MovePCs` back into an area that was unloaded, with members and NPCs: order of the actors
- `SetExpansion(0)` and then loading the start area: actors of both areas
- those of round 1, except `save_selected_*` without a scope

## Not checked

- No C++ was built or run.
- I did not run the whole suite (893 tests). I ran the test files of game, party, rest, timer, journal, world_map, spawns and paths with the wrong versions, and those named in finding 1 with its fix.
- The numbers of "T592 comments on the area" and "T592 the view moves to a place" I only read and did not calculate.
- Probes: `/tmp/claude-1000/s/828893521617/scratchpad/stage5-review2-c/blood/world/probe6_tests.blood`, in a copy that has the fix. The second one still fails there, only because I left the old area out of the expected text.
