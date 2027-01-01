# WS-13 GameScript and dialogs

**Depends on:** WS-11, WS-12 (stages 1 to 4 and 7) · **Unblocks:** 15, 16

It is [phase 1](03-phases.md#what-moved-out-of-phase-1) as a whole: the actions and triggers of all games are mixed in the same
files. The planner reads `action.ids` and `trigger.ids` of demo, BG1 and BG2. Functions that none of them names may form a last
stage that waits for phase 3, if that is a stage or more. What is ported for IWD, PST and IWD2 is not verified with game data.
What only the enhanced editions reach is [not ported](03-phases.md#the-enhanced-editions-are-not-ported).

## Scope

| Source | Lines |
|---|---|
| `GameScript/GameScript.*`, `ParseBCS.cpp`, `ParseText.cpp` | ~3k |
| `GameScript/Triggers.cpp` | 4.9k |
| `GameScript/Actions.cpp` | 8k |
| `GameScript/GSUtils.*`, `Objects.cpp`, `Matching.*`, `Targets.*` | ~6k |
| `Dialog.*`, `DialogHandler.*`, `DialogMgr.h` | ~0.6k |
| `Variables` / globals handling | small |

## Design notes

- Triggers and actions are plain functions that take `mut World` and an id, not `mut Engine`, with `needs` for the services that they use.
  Two `match`es over the IDS id (`trigger.ids`, `action.ids`) call them. A table of `fn` cannot hold functions that need services, which
  the compiler refuses ([report of the spike](python-spike/REPORT.md#4-what-follows)). Keep the table of flags (instant, blocking, ...), as it holds only data.
- Never keep a view of the world across a call of `Effects`, `Scripts` or `GuiRules`. The compiler refuses it.
- Blocking actions and the per-scriptable action queue: model as state machines
  in `ScriptCore`, not as tasks — tick order must match the C++ engine.
- Object selection (`[PC]`, `LastAttackerOf`, ...) operates on ids.

## Tests

New: parse every BCS/DLG in `demo/`, BG1 and BG2 (tag `game`)
and compare parse trees (dump) with C++; trigger unit tests on a scripted test
map; differential traces of demo scripted scenes.

## Split

Parser → object matching → triggers (by IDS range) → actions (by IDS range) →
dialogs.

## Inherited obligations

Earlier workstreams left these to this one. The planner of this workstream reads the sources again, as the lists
grow until WS-11 is merged, and gives each item a requirement or a reason why it is dropped:

- `git grep -n 'shortcut:.*WS-13' -- blood` lists the places in the code that wait for this workstream. At the end
  of the workstream it gives nothing.
- The service `Scripts` of `gemrb.world` has only the layer `Scripts.Off`. This workstream writes plain functions that do its work and
  name the services they need, and no layer that needs another live one, as in [WS-12](ws-12-effects.md#inherited-obligations).
  [WS-16](ws-16-interface-core.md#design-notes) ties the layers. The functions are for `run`, `execute`, `compile`, `check` ("Interfaces to later workstreams" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md)). `Action`, `Trigger`
  and the queue of `ScriptCore` exist, and the parser fills them. The world calls `run` in `update_scriptable` and `execute` in
  `process_actions`, for the game, areas, actors, doors, containers and regions, in the order of C++ (`world/tick.blood`).
- The end of a dialog when the current area changes (`EndDialog`, `GameControl.cpp:2770`): `change_map` in `world/spawns.blood` does not do it.
- The differential ticks of WS-11 run without scripts ("Isolation" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md)). This workstream turns them on, with
  the scripts of the demo areas, which also draw random numbers.
- From the code: the script of the dream after a rest (`world/rest.blood`), the classes 202 to 209 of spawns
  (`world/spawns.blood`), the action `Interact` (`world/speech.blood`), waiting for the end of a sound
  (`world/death.blood`), whether a song plays (`world/game_state.blood`), bags that scripts look into
  (`world/stores.blood`), the actions that cast and use things with `cast_spell`, `finish_cast` and `use_item`,
  and the action that travel gives to an actor.
- From `gemrb.formats`: compiling the triggers and actions of dialogs, and the triggers of stores ("Game
  formats" in [blood/AGENTS.md](../../blood/AGENTS.md)).
- `SrcMgr`, ported by WS-12, for `Actions.cpp:1714` and `1732`.
- At least one test with the tag `game`: every BCS and DLG file of BG1 and BG2 is parsed in both engines, and one
  scripted scene of each runs as a trace.
