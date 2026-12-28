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
| D834 | the sneak attack of IWD2 works only on targets that are immune to it | works on targets that are not immune |
| D835 | an animation id below the first row of the avatars counts as a found row | there is no avatar for it |
| D836 | a worn item that cannot be used is lost if the backpack is full | the item is kept, stage 9 settles where |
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
| Games other than the demo | need installs; tables only | the tables of `gemrb/unhardcoded` for all games. No game files are committed |

- **Branch:** `blood/ws-11-world`, from `blood-migration`. It is pushed when the checks pass, as `migration/blood/README.md` says, and merged only after an explicit yes.
- **Numbers:** requirements start at R228, scenarios at T560 and differences at D830. No `blood/*` branch uses them.
- **Numbers of stage 11:** it runs at the same time as stage 6, on a branch of its own. New numbers of stage 11 start at R280, T650 and D860, and those before them (R265 to R279, T630 to T649, D848 to D859)
  are left to stage 6. Gaps that remain stay open: numbers are not moved afterwards. T612 to T615, R256 and R257 keep their numbers.
