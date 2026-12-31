# WS-12 Effects and opcodes

**Depends on:** WS-11 (11e actor, 11f items). It starts after the [spike of WS-15](ws-15-gui-scripts.md#spike) · **Unblocks:** 13, 15

## Scope

| Source | Lines |
|---|---|
| `Effect.*`, `EffectQueue.*`, `EffectMgr.h` | ~2.8k |
| `SrcMgr.*` | 0.1k |
| plugin `FXOpcodes` (shared opcodes) | 8.7k |
| plugin `IWDOpcodes` | 3.4k |
| plugin `PSTOpcodes` | 1.3k |
| `damages.h`, `opcode_params.h`, opcode tables in `unhardcoded/*/effects.ids` style data | data |

## Design notes

- Opcode handlers are plain functions: `fn(mut World, mut Effect, target: ActorId) -> FxResult`, with `needs` for the services that
  they use. There is no `mut Engine` during an update.
- The registry is a `match` over the opcode (no plugin loading). A table of `fn` cannot hold functions that need services, which the
  compiler refuses ([report of the spike](python-spike/REPORT.md#4-what-follows)). Where the games differ in an opcode, the `match` asks for the game.
- Never keep a view of the world across a call of `Effects`, `Scripts` or `GuiRules`. The compiler refuses it.
- Handler order and timing modes must match exactly; effects apply on stat
  recalculation each tick.

## Tests

New, before porting: vectors of the C++ code for each opcode family on an actor of a fixture, as in
WS-11, and the Blood tests from their output. Differential traces with effect-list hash per tick.
For IWD, IWD2 and PST there are no game files, so `IWDOpcodes` and `PSTOpcodes` are ported, not
verified with game data.

## Split

By opcode number ranges (e.g. 0–99, 100–199, 200–299, 300+) and by game file;
handlers are independent once the queue core is done.

## Inherited obligations

Earlier workstreams left these to this one. The planner of this workstream reads the sources again, as the lists
grow until WS-11 is merged, and gives each item a requirement or a reason why it is dropped:

- `git grep -n 'shortcut:.*WS-12' -- blood` lists the places in the code that wait for this workstream. At the end
  of the workstream it gives nothing.
- The service `Effects` of `gemrb.world` has only the layer `Effects.Off`. This workstream writes plain functions that do its work and
  name the services they need, also `Effects` itself. It writes no layer that needs another live one: effects, scripts and GUI scripts need
  each other in a circle, which Blood refuses, so [WS-16](ws-16-interface-core.md#design-notes) ties the layers. Its tests provide a layer of their own that calls the functions.
  The functions are for `apply_all`, `apply`, `clean_up`, `apply_spell` and `apply_spell_at` with `launch_spell_at` and the limit of traps,
  `undo_spell`, `add_equipping` and `remove_equipping` ("World" in [blood/AGENTS.md](../../blood/AGENTS.md)). `EffectList` is
  extended here, not written again.
- Who calls them in a tick: `update_timer` calls `refresh_effects` for each actor of the current area, which is `Actor::RefreshEffects` and exists.
  This workstream has only what is inside of `apply_all`. The tick of an area calls `clean_up` before the scripts of
  each actor, also for those who are held, but not for those for whom the time stands still. It also calls it for bodies.
- Two results of C++ that the review of stage 13 of WS-11 found, points 12 and 13 of "Unsure" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md):
  - Plain: the penalty to hit of diseases in the third edition (`FXOpcodes.cpp:3214`) and of level drain (`6229`) is written only to the modified stat,
    and `ToHitStats::RefreshTotal` (`CombatInfo.cpp:207`) overwrites it before each attack. It is fixed here, with a D number.
  - Unsure: level drain takes away from `IE_TOHIT`, which helps the drained one in games where a lower value is better. Ask the user.
- The C++ engine keeps its defects (decided by the user on 2026-12-31), so the traces with effects undo D910 and the others that they reach in the test, see [Known differences](02-test-parity.md#known-differences).
- The differential ticks of WS-11 run with empty lists of effects ("Isolation" in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md)). This workstream turns
  them on: the hash `fx=` of the trace, and the stats of a party that wears magic items.
- From the code: spells that an effect teaches when a creature is loaded (`world/actor_loader.blood`), the things,
  books and effects that a copy of a creature takes from its source (`world/death.blood`), puppets that vanish
  with their master (`world/stats.blood`), permanent changes of a modal spell (`world/modal.blood`), and the
  effect of the glow of a weapon.
- Two defects of the opcodes for bonus slots (`fx_bonus_wizard_spells`, `fx_bonus_priest_spells`) and
  `RestoreSpells` (`FXOpcodes.cpp:7259`, see [WS-11](ws-11-world.md#open-points)) are described in [design.md](../../openspec/changes/archive/2026-12-31-ws-11-world/design.md). They
  are fixed and noted, not copied (see [Known differences](02-test-parity.md#known-differences)).
- `SrcMgr.*` (lists of strings in `.src` files, 112 lines) had no owner. Its first user is an opcode
  (`FXOpcodes.cpp:4530`), so it is ported here, next to the tables of `gemrb.formats`. WS-13 uses it for two
  actions (`Actions.cpp:1714`, `1732`).
- At least one test with the tag `game`, see [Game data on the machine](README.md#game-data-on-the-machine):
  every SPL, ITM and EFF file of BG1 and BG2 is applied in both engines.
