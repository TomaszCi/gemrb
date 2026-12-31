# Review 1 of stage 13 (tick of an area, tick of the game with weather, traces, checks), `ws-11-world`

State: all four slices are read (`a7664fc0d..e1acea2a1`). The wrong versions have not run, so there is no verdict yet.

Paths: Blood files are below `blood/world/`, C++ files below `gemrb/core/`. All findings come from reading and from the committed vectors. Nothing was built or run.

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
- Without a test, a list that is copied before the loop passes. Wrong version `b3` tries it.
- Right: a test of `update_scripts` with an exit to an area that is not loaded, once as a master area and once not, with the ticks of both areas.

### 3. `test`, low: nothing shows that a tick gives back spawn points

- `tick.blood:72`, C++ `Map.cpp:620`. The vectors of T721 and T722 have no spawn points among their facts, the test of the order (`tick_tests.blood:601`) sees only calls of services, and T564 too.
- Without this call, a spawn point works once and never again. Wrong version `a23` tries it.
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

40 are prepared and not run yet. `h1` is the one for `combat_details`. Slice 4 changes no code of the port, so it brings none. The list still fits `e1acea2a1`: each old text occurs once.
