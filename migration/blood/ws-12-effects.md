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

- Opcode handlers: `fn(mut Engine, mut Effect, target: ActorId) -> FxResult`;
  registry is a `const` table built per game type (no plugin loading).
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
- The service `Effects` of `gemrb.world` has only the layer `Effects.Off`. This workstream writes the layer that
  applies: `apply_all`, `apply`, `clean_up` ("Interfaces to later workstreams" in [design.md](../../openspec/changes/ws-11-world/design.md)), and `apply_spell`,
  `apply_spell_at` with `launch_spell_at` and the limit of traps, which stage 12 of WS-11 adds. `EffectList` is
  extended here, not written again.
- The differential ticks of WS-11 run with empty lists of effects ("Isolation" in [design.md](../../openspec/changes/ws-11-world/design.md)). This workstream turns
  them on: the hash `fx=` of the trace, and the stats of a party that wears magic items.
- From the code: spells that an effect teaches when a creature is loaded (`world/actor_loader.blood`), the things,
  books and effects that a copy of a creature takes from its source (`world/death.blood`), puppets that vanish
  with their master (`world/stats.blood`), permanent changes of a modal spell (`world/modal.blood`), and the
  effect of the glow of a weapon.
- Two defects of the opcodes for bonus slots (`fx_bonus_wizard_spells`, `fx_bonus_priest_spells`) and
  `RestoreSpells` (`FXOpcodes.cpp:7259`, see [WS-11](ws-11-world.md#open-points)) are described in [design.md](../../openspec/changes/ws-11-world/design.md). They
  are fixed and noted, not copied (see [Known differences](02-test-parity.md#known-differences)).
- `SrcMgr.*` (lists of strings in `.src` files, 112 lines) had no owner. Its first user is an opcode
  (`FXOpcodes.cpp:4530`), so it is ported here, next to the tables of `gemrb.formats`. WS-13 uses it for two
  actions (`Actions.cpp:1714`, `1732`).
- At least one test with the tag `game`, see [Game data on the machine](README.md#game-data-on-the-machine):
  every SPL, ITM and EFF file of BG1 and BG2 is applied in both engines.
