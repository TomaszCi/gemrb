# Review 1 of stage 13 (tick of an area, tick of the game with weather, traces, checks), `ws-11-world`

State: all four slices are read (`a7664fc0d..e1acea2a1`). The wrong versions ran on `b80e62b33`, which only moved sections of the vector files.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. All findings come from reading and from the committed vectors. Only the wrong versions were run, in a copy.

## Findings

### 1. `impl`, low: who leaves the area in his own turn still takes a step in this turn

- `tick.blood:94` to `97`: `run_actor` calls `advance_actor` after the scripts, wherever the actor is by then. `movement.blood:475` does not ask for the area.
- C++ `Map.cpp:659`: `DoStepForActor` returns for `actor->GetCurrentArea() != this` ("actors in another map can't walk here"). Only the backoff before it (`Map.cpp:530`) counts on.
- `LeaveArea` does not block, so with `LeaveArea` and `MoveToPoint` in the queue both run in one turn, and the actor walks when `advance_actor` comes. If the new area is before the old one in the list, it has had its turn, and the actor is a step ahead of C++. If it comes later, the step happens before the others there have moved, and the second one of this tick is refused by `step_start`.
- A player hardly sees it. A comparison with C++ (WS-16) differs from this tick on, and bumping draws random numbers.
- Right: without a backoff, no step if the actor is not in the area that runs. Test: `a%acts=91` to `ar0110` and then `23`, with `ar0110` before and behind `ar0100`.

### 2. `test`, low: no test loads an area during a tick

- `tick.blood:39` to `44`. All cases that leave `ar0100` have `:Elsewhere=1`, which loads `ar0110` before the ticks, and T628 travels between two ticks.
- C++ `Game.cpp:1615` asks for `Maps.size()` in each pass, so a loaded area runs in the same tick. A master area goes to the front (`Game.cpp:739`), and the one that loaded it runs twice (point 4 under "Unsure").
- Without a test, a list that is copied before the loop passes. Wrong version `b3` does this and survives.
- Right: a test of `update_scripts` with an exit to an area that is not loaded, once as a master area and once not, with the ticks of both areas.

### 3. `test`, low: nothing shows that a tick gives back spawn points

- `tick.blood:72`, C++ `Map.cpp:620`. The vectors of T721 and T722 have no spawn points among their facts, the test of the order (`tick_tests.blood:601`) sees only calls of services, and T564 too.
- Without this call, a spawn point works once and never again. Wrong version `a23` leaves it out and survives.
- Right: one point that waits, out of sight, with its time over: free after one `update_area`.

### 4. `test`, low: who says that nobody can leave is not compared

- `tick_tests.blood:339` to `343`: the test takes the speaker out of the message and only asks that it is some actor. The reason (C++ writes the line over his head) explains why the vectors do not name him, not why the test does not.
- In the cases `dialog:1` both `a` and `b` are on the way, so the test can name them: `a`, then `b`, in the order of the queue.
- The code is right (`tick.blood:225`).

### 5. `impl`, low: `leave_area` is visible in the package for nobody

- `world.blood:265` lost its `priv`, as "Who else changes" in `design.md` asks for. `delete_actor` uses `move_actor` and `remove_actor` instead, and the only callers are in `world.blood`.
- Right: `priv` again, and the sentence in `design.md` goes.

### 6. `spec`, low: nobody is told to call `change_map` with `forced` when a game begins

- C++ `Interface.cpp:877` to `880` calls `ChangeMap(actor, true)` when a game is entered. The tick only compares names (`spawns.blood:526`), so a game that is read with `current_area` set and `current` empty never gets a current area: `update_timer` ends early (`timer.blood:39`), and its time stands still.
- `change_map` is not `pub`, and the table "Where stage 13 ends" does not name it for WS-14 or WS-16.
- Right: a row in this table. Whoever starts a game makes it `pub`.

### 7. `spec`, low: two sentences of `proposal.md` are out of date

- Line 256 names D999 and D1000 as the differences of stage 13. D1001 and D1002 are missing.
- Line 257 speaks of six unsure points at the end of "Stage 13". There are 13.

### 8. `test`, low: the check of the remembered numbers in T629 can hardly fail

- `tick_tests.blood:1135`, end of `check_remembered`: for each number of `last`, projectiles and paths, the test asks `world.find(id)` and then whether `core(who).id` is `id`. `find` (`world.blood:240`) makes its answer from `id` itself, so for doors, regions, containers, areas and the game this is always true. For actors it fails only if the `Arena` mixes up its slots.
- So the part "every id in the state is known or gives `.None`" (`specs/blood-world-comparison/spec.md:44`) is not shown by this loop. The checks of party, NPCs, selected ones, queues and the lists of the areas before it are real.
- Right: say in the comment that it checks the `Arena`, or ask something that can be wrong. Examples: who waits for a path is a living entry of `world.actors`, and no two objects have the same number.

### 9. `test`, low: nobody is taken out of the area before his turn

- `tick.blood:62`, C++ `Map.cpp:488`: whoever is no longer in the area is skipped. Wrong version `a6` leaves the check out and survives.
- In all cases an actor leaves in his own turn or through an exit, which comes after the turns. The check only counts for one whom an earlier actor of the same queue has moved away.
- Without it he would run in the old area too, and twice in this tick if the new one comes later in the list.
- Right: two actors in the queue, and the turn of the first moves the second to `ar0110`. The second has no turn in `ar0100`, and one in `ar0110` if that comes later.

### 10. `test`, low: no roll of the weather equals its chance

- `rest.blood:270`, C++ `Map.cpp:3281`: `Rain >= Roll(1, 100)`. Wrong version `e1` has `>` and survives. The vectors have only the chances 0, 1, 50, 99 and 100, and no case shows a roll for rain that equals one of them.
- With `>`, an area with the chance 100 would stay dry in one of 100 hours, and one with the chance 1 always. The roll for snow would then also be drawn.
- The same holds for lightning (`Map.cpp:3282`) and snow (`3287`), which I did not try.
- Right: read the roll from a copy of the random numbers, and use it as the chance: it rains. With one less it does not. The same for lightning and snow.

### 11. `test`, low: the cutscene case of T723 cannot show what it is for

- `spawns.blood:538`, C++ `GameControl.cpp:2780`: a change of the area does not center the view during a cutscene. Wrong version `f1` always centers and survives.
- The case `a%selected=0 :Cutscene=1` (`WorldVectorsTick.h:742`) starts with `CenterOnActor` set, as each case without `:Centers=0` does. So the view moves anyway, to `320,720`.
- A player would see the view jump away from the scene.
- Right: a case `:Cutscene=1 :Centers=0`, whose view stays, and the same with `:Dialog=1`.

## "Unsure" in `design.md`: which are plain

- **9 stays open.** `Game.cpp:2403` sets `WeatherBits = w | WB_HASWEATHER`, and line 2405 asks the new bits whether it is "already raining". But nobody in C++ sets `WB_INCREASESTORM`, so asking the old bits would change nothing, and what was meant is unclear.
- **10, plain.** It is the same mistake as D1000: an actor who has left is judged by the old area. Whoever is in another area can be skipped in `hibernate`. It becomes D1003 and gets corrected (decision of the orchestrator).
- **3, no defect with the data of PST.** Its avatars have the numbers 0x00 to 0x63 without a gap, so the row is the id. Only the three rows from 0x2000 on differ.
- **1, no effect to see.** Only one who is not active is asked, and once he is awake nothing puts him back. He wakes up a tick earlier or later.
- The others stay unsure for me.

## Do the tests undo or filter too much?

- **`trace_events`: no.** It adds lines and takes none away, and the hash then compares them. It adds the cures wherever Blood reports a roll or a death, so it does not show that Blood asks for them. That is WS-12.
- **`DrawingScripts`: no.** It draws for each script that Blood runs, so a script too many or too few changes the draws. `demo_area` empties the scripts only at the start, as `Isolate` does, and the area that comes back in tick 1100 has its own.
- **D910: no.** `morale_taken` is the difference between the two rules, from the hit points before the damage, and runs only after a wound.
- **Ambient sounds and fades** (`tick_tests.blood:375`): a change of the area without `.Ambients` passes in T723. `spawns_tests.blood:169` has it for the same function, so it is covered.
- **The speaker:** finding 4.
- **The changed filters of older tests:** the one of T712 is gone, which is right. `draws` counts to 100000 now, which hides nothing.

- **T626** counts each literal in a test file, also one in a message, as the design asks. A search with a script over the lines with whole titles found none that stands only in such a place. Titles that a pattern fits were not checked one by one.
- **T625** is content if the number is anywhere in the text of the named file, also in a comment. The design asks for no more.
- **`known(...) == [...]` in the older tests** compares a committed section with a copy of it in the test. It keeps the two together, and shows nothing about Blood. What Blood does has to be asserted beside it, which I saw in the parts that the diff shows, not in each test.
- **The rows from D830 on** in `blood/AGENTS.md` are equal to those of `proposal.md`, none is missing or there twice.

## Compared with C++ by reading, without a finding

- `update_area`: members before the queues, the end without members after them, the freeze, the owner of the stop, bodies, doors, containers, portals, regions.
- `run_actor` up to the step, and the backoff. `update_queues`, `is_check_due` with 0 and with a wrap, `notice_enemy`, `spot_beast`, `delete_actor`.
- `update_regions` and `try_exit`: flags, sound, number of the trap, order of the conditions, D1000.
- `tick`, `first_selected_member` with an empty party, `update_scripts`, `update_game`, `change_map` with and without `forced`, `freeze_timer` before the first tick and after a long pause, `advance_view` with a large `now`.
- `begin_picture`, `hibernate`, `may_rest` in both rule sets. `has_weather`, `roll_weather`, `advance_weather`, D999, a view without a size.
- `combat_details`: `SetBase` from the base stats, except in IWD2.

## Wrong versions

40 were tried: 35 caught, 5 survived. The tests passed without a change. None of the survivors is equivalent, each needs a test. Slice 4 changes no code of the port, so it brings none.

| Name | File | What | Result |
|---|---|---|---|
| a1 | `tick.blood` | with the same y the last of the area runs first | caught |
| a2 | `tick.blood` | any area with actors runs without members | caught |
| a3 | `tick.blood` | the script of an area without members runs | caught |
| a4 | `tick.blood` | frozen scripts stop the actors only in the next tick | caught |
| a5 | `tick.blood` | the owner of a stop of the time stays after its end | caught |
| a6 | `tick.blood` | who left the area still runs there | **survived**, finding 9 |
| a7 | `tick.blood` | effects end for those for whom the time stands still | caught |
| a8 | `tick.blood` | a helpless one needs both overrides to run | caught |
| a9 | `tick.blood` | a keg of IWD2 does not run | caught |
| a10 | `tick.blood` | effects of bodies are not cleaned up | caught |
| a11 | `tick.blood` | an active body without IF_IDLE is only shown | caught |
| a12 | `tick.blood` | who is out of his schedule runs | caught |
| a13 | `tick.blood` | an unseen one waits for a difference of 4 | caught |
| a14 | `tick.blood` | the check also counts out of the schedule | caught |
| a15 | `tick.blood` | an enemy in view pauses again and again | caught |
| a16 | `tick.blood` | a second enemy pauses too | caught |
| a17 | `tick.blood` | a dead or resting enemy pauses | caught |
| a18 | `tick.blood` | a member who is deleted does not stay as an NPC | caught |
| a19 | `tick.blood` | the sound of a trap comes for each one in it | caught |
| a20 | `tick.blood` | who is on the way to the world map uses an exit | caught |
| a21 | `tick.blood` | in a dialog only those at the exit get the message | caught |
| a22 | `tick.blood` | who has left sets off a trap (D1000) | caught |
| a23 | `tick.blood` | spawn points never come back | **survived**, finding 3 |
| a24 | `tick.blood` | the queues are not made again at the end of a tick | caught |
| a25 | `tick.blood` | a fight never ends, as party_attack stays | caught |
| b1 | `tick.blood` | the view does not follow the party in a pause | caught |
| b2 | `tick.blood` | the first selected member of the list counts, not the lowest slot | caught |
| b3 | `tick.blood` | an area that is loaded in a tick runs only in the next one | **survived**, finding 2 |
| c1 | `timer.blood` | a pause does not count as real time | caught |
| c2 | `timer.blood` | a tick applies effects without the rest of RefreshEffects | caught |
| d1 | `draw_list.blood` | pictures bring no creatures of the file | caught |
| d2 | `draw_list.blood` | who goes out of sight does not pause the game again | caught |
| d3 | `draw_list.blood` | who casts at a place may rest | caught |
| e1 | `rest.blood` | a roll that equals the chance brings no rain | **survived**, finding 10 |
| e2 | `rest.blood` | lightning is rolled without rain too | caught |
| e3 | `rest.blood` | confirmed rain is asked for again in each picture (D999) | caught |
| e4 | `rest.blood` | it rains indoors | caught |
| f1 | `spawns.blood` | a change of the area moves the view in a cutscene | **survived**, finding 11 |
| g1 | `game.blood` | paths are not searched at the end of a tick | caught |
| h1 | `combat.blood` | the chance to hit keeps its old base | caught |

**Rules of `design.md` that were not tried**

- 1: the lowest `y` runs first. Only the order with the same `y` was tried (`a1`).
- 22: a trap that is switched off does not work, an exit does.
- 23: `in_trap` is the index plus 1.
- 25, one half: an exit needs its own id. Only the flags were tried (`a20`).
- 28: regions run after containers, and spawns last.
- 29: `game.core.ticks` goes up before the areas.
- 35, one half: who has a target does not rest. Only the one who aims at a place was tried (`d3`).
- 37, one half: snow is rolled only without rain.

**Other rules that were not tried:** `IF_JUSTDIED` of a helpless one; slot 1 if no member is selected; the row of the bestiary with `ONE_BYTE_ANIMID`; `MC_ENABLED` of an enemy in IWD2; bodies in `hibernate`; the other reasons in `may_rest`; the option "Weather"; the fade without rain; `WB_INCREASE_STORM`; `>=` for lightning and snow; that `combat_details` keeps the old way in IWD2.

## Verdict

Not clean yet: 11 findings, all low. The only one that says the port acts differently from C++ is 1. Finding 5 is a needless visibility, 2, 3, 4, 8, 9, 10 and 11 are missing or weak tests, 6 and 7 are texts. D1003 comes on top.

Round 2 has to look at the corrections, run `a6`, `a23`, `b3`, `e1` and `f1` again, and can take its own wrong versions from the rules that were not tried.
