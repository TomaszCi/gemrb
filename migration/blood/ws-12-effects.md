# WS-12 Effects and opcodes

**Depends on:** WS-11 (11e actor, 11f items) · **Unblocks:** 13, 15

## Scope

| Source | Lines |
|---|---|
| `Effect.*`, `EffectQueue.*`, `EffectMgr.h` | ~2.8k |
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

New, before porting: one test per opcode family on a stub actor, written in
C++ (gtest), then ported. Differential traces with effect-list hash per tick.

## Split

By opcode number ranges (e.g. 0–99, 100–199, 200–299, 300+) and by game file;
handlers are independent once the queue core is done.
