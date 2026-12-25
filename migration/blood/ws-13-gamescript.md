# WS-13 GameScript and dialogs

**Depends on:** WS-11, WS-12 · **Unblocks:** 15, 16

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

- Triggers and actions are tables of `fn` pointers indexed by IDS id
  (`trigger.ids`, `action.ids`); keep the flag table (instant, blocking, ...).
- Blocking actions and the per-scriptable action queue: model as state machines
  in `ScriptCore`, not as tasks — tick order must match the C++ engine.
- Object selection (`[PC]`, `LastAttackerOf`, ...) operates on ids.

## Tests

New: parse every BCS/DLG in `demo/` and commercial installs (when present)
and compare parse trees (dump) with C++; trigger unit tests on a scripted test
map; differential traces of demo scripted scenes.

## Split

Parser → object matching → triggers (by IDS range) → actions (by IDS range) →
dialogs.
