# Probe for WS-12: effects against the real `gemrb.world`

Copy: `/tmp/claude-1000/s/155001076691/scratchpad/probe-effects`. A second copy for scale, refusals and wrong versions: `.../scratchpad/probe-scale`
(its `world/damage.blood`, `world/package.blood` and `fx/` have probe edits). Nothing in the repository was changed. Blood 0.0.23.

## 1. Answers

| Point | Result |
|---|---|
| 1 plain functions that name their services, also `Effects` | works, compiled and run |
| 2 tied test layer, services with state from outside | works, compiled and run. `Creatures.Files` was provided, but nothing called it |
| 3 `match` | works with 380 u32 literals, 380 named constants, and an enum of 515 names and 466 handlers. Enum recommended |
| 4 effect as a value | works, but only with a **number for each effect** and a **merge when it is written back**. Limits in part 5 |
| 5 package | `gemrb.fx` on top of `gemrb.world`. The tests of the world can use it through `test_deps` (run) |

What ran: 4 tests in `fx/fx_tests.blood` (plain and `--guard`), one in `world/upward_tests.blood`, one for each 380-arm variant, and 68 tests of the
world (effects, rules, services, item_spells, stats) after the edits to `LiveEffect`, `EffectList` and `Rules`. The other tests of the world did not run.

Ported roughly: `StrengthModifier`, `Damage` (calls the real `World.damage`), `ApplyEffect` (reads an EFF, nests by a direct call), `ApplyEffectItem`
(calls `Effects.apply_spell` through the service), `RemoveEffectsByResource`, and `ACVsDamageTypeModifier` as a stand-in that only counts and gives
`Inserted`. The other 460 handlers are generated dummies.

## 2. Services and the layer

The `needs` of the world functions that effects call:

| Functions | needs |
|---|---|
| damage, get_hit, die, resurrect, copy_actor, refresh_effects, change/adjust_base/stat, add_item, take_item, use_item, cast_spell, finish_cast, join_party, load_actor | `std.Log, gemrb.res.Resources, Effects, GuiRules` |
| launch_spell_at | `std.Log, Resources, Effects` |
| spell, spell_effects, effects_of | `std.Log, Resources` |
| all of `blood/world` together | also `Creatures` and `Scripts`, nothing else |

Random numbers are `world.rng`, not a service. So the full row is these six, and one layer can supply it:

```blood
layer TestFx: gemrb.world.Effects needs { std.Log, gemrb.res.Resources, gemrb.world.Scripts, gemrb.world.GuiRules, Calls } {
    fn apply_all(mut world: gemrb.world.World, actor: gemrb.world.ActorId) {
        Calls.note("apply_all")
        provide { TestFx, gemrb.world.Creatures.Files } { gemrb.fx.apply_all(mut world, actor) }
    }
    // apply and apply_spell the same way
}
provide { gemrb.res.Live(manager), Noted, TestFx } { world.refresh_effects(id) }
```

- `Creatures.Files` itself needs `Effects` and `GuiRules`. It is therefore provided **inside** of each function, not named in the `needs` of the layer.
- `Noted` is one recording layer with a `Mutex` for `Calls`, `Scripts` and `GuiRules`. Its state passes through all nested calls: the test sees
  `["apply_all", "apply_spell PROBE", "apply 3"]`.
- `blood lint` gives the advice `unused_needs` for a service that a function does not reach. So a handler names only what it uses. Only `dispatch` and its callers have the full row.

## 3. Signatures (complete code in `blood/fx/fx.blood` and `handlers.blood`)

```blood
pub enum Result { Aborted, Applied, Permanent, NotApplied, Inserted }
pub fn apply_all(mut world: World, id: ActorId) needs { ..six }
pub fn apply_effect(mut world: World, mut fx: LiveEffect, owner: Option<ScriptableRef>, target: Option<ActorId>, first: bool) -> Result needs { ..six }
pub fn apply(mut world: World, effects: EffectList, target: ActorId, caster: Option<ScriptableRef>, at: gemrb.geom.Point) needs { ..six }
pub fn apply_spell(mut world: World, name: ResRef, target: ActorId, caster: ScriptableRef, level: i32) needs { ..six }
pub fn clean_up(mut world: World, id: ActorId)
fn <handler>(mut world: World, mut fx: LiveEffect, owner: Option<ScriptableRef>, target: ActorId) -> Result needs { only what it uses }
```

(`World` and so on stand for `gemrb.world.World`; Blood has no imports.) Handlers with `EFFECT_NO_ACTOR` should get `Option<ActorId>`. The probe gives them id 0.

## 4. The `match`

C++ sorts all `EffectDesc` by name. `Globals::Init` then copies, for each number below 512, the entry whose name `effects.ids` has for it: function, flags, text.
Counted from the sources: 515 names, 466 functions, no name twice. 415 numbers are used, and **117 of them have different names in different games**, so a match on the number would need the game in many arms.

Working shape: `enum Opcode` with a variant for each name, a constant table of name, variant and flags, and a list by number that is filled once in `Rules.load`:

```blood
const OPCODE_NAMES: [(str, Opcode, u8); 515] = [("*crash*", Opcode.Crash, 4), ...]
pub struct EffectRules { pub opcode: Opcode = .None, pub flags: u8 = 0 }      // Rules.effects: Vec<EffectRules>, by number
match opcode { .StrengthModifier => strength_modifier(mut world, mut fx, owner, target), .A | .B => shared(..), .None => .Aborted }
```

- The enum has to be in `gemrb.world`, as `Rules` holds the list. The handlers do not.
- No `_` arm: a missing variant is refused (`non_exhaustive_match`).
- In the constant write `Opcode.X`. With `.X` and `view str` it was refused with `invalid_const_expression: const value/type mismatch`; I changed both at once and did not find out which one is at fault.
- `*Crash*` has two numbers (260 and 312) in the BG games. `Rules.opcode` gives the first one, C++ keeps the last one. No other name has two.
- C++ stops if a name of `effects.ids` is unknown (`assert`). The probe leaves such a number at `.None`.

Times (4 jobs for tests, other jobs on the machine, warm caches, one run each, so only a rough size):

| What | Seconds |
|---|---|
| check: 380 literals / 380 constants | 9.8 / 7.1 |
| check `gemrb.fx` with 466 handlers: first / nothing changed / one handler changed / `dispatch` changed | 18.0 / 12.9 / 21.0 / 19.6 |
| check `gemrb.world`: after `opcodes.blood` was added / nothing changed / one function added | 32.4 / 20.0 / 18.0 |
| test: 380 literals / constants | 15.7 / 15.8 |
| test: `fx_tests` plain / `--guard` | 13.4 / 14.1 (20 to 36 after edits) |

## 5. How a handler edits its effect

C++ (read): `ApplyAllEffects` loops over a `std::list` by reference. `AddEffect` appends or, for `FX_INSERT`, puts in front. So the running loop **reaches what was appended, and not what was put in front**. An
effect at its first application is in no list until its handler is done. All `RemoveAll...` functions only set the timing to 11. Only `Cleanup` (from `Map`) and `RemoveEffect` (from `RefreshEffects`, after the loop) erase.

Shape that reproduces this: `LiveEffect.id`, given by `EffectList.add` and `add_first`, 0 while it is in no list.

```blood
let _ = world.modify_actor(id) { mut a => a.effects.number_all() }     // effects from files, or added with effects.push
let next: u64 = 0
while true {
    let .Some(actor) = world.actor(id) else { return }
    let .Some(entry) = actor.effects.effects.get_view(next) else { return }
    let fx = entry.to_owned()
    let _ = apply_effect(mut world, mut fx, .Some(.Actor(id)), .Some(id), first)
    let _ = world.modify_actor(id) { mut a => a.effects.put_back(fx) }
    let .Some(after) = world.actor(id) else { return }
    next = if after.effects.place_of(fx.id) is .Some(place) { place + 1 } else { next }
}
// put_back: finds the id, writes fx, but a timing of JUST_EXPIRED that is in the list by now stays
```

Two wrong versions, each failing a test:

| Wrong version | Result |
|---|---|
| `next += 1`, without ids | Strength 20 instead of 19: an earlier effect runs twice after two were put in front. With only one in front the test did not notice it |
| write back without the merge | an effect that ended itself through the list is alive again (`t4096` instead of `t11`) |

**Limits of the value.** In C++ there is one object, here a copy. What a handler wrote to `fx` is not seen by a nested call that searches the list, and what a nested call writes to the
same effect, other than ending it, is overwritten. A rough count by regular expression: 117 of 467 handlers reach the queue, damage or a spell; 54 of them use `fx` after the first such call, and 30 write to `fx`
before the last one. Whether the nested call can reach the *same* effect has to be read for each. For those: `put_back` before the call, and take it again by id after it. Not run.

Alternatives, not built:
- The id only, with each read and write through the world: exactly as C++, but each access is a search, and an effect in no list needs a place in the world.
- The list taken out of the actor for the loop: nested calls would see an empty list. Wrong.
- `mut` into the list: refused (`call_aliases`).

## 6. Package

**`gemrb.fx` on top of `gemrb.world`**, with `LiveEffect.id`, `EffectList` and `Opcode` in the world.
- Nothing in the probe needed a private field or function of the world. A `fn` without `pub` can be called from another package (`World.draw`), but the language guide says "public for now", so mark what `fx` uses as `pub`.
- `priv` is closed: 389 `priv fn World.*`/`Actor.*` exist. Some will have to be opened, how many is not known.
- `gemrb.world` can have `gemrb.fx` in `test_deps`. A test in `gemrb.world` ran `refresh_effects` with the real functions and used `game_files` of the world's test files. So tests with vectors that need the fixtures of the world (`fight_world`, `Noted`) can stay there.
- Inside `gemrb.world` everything private would be open, but the largest package would grow by about 13,000 lines of C++. A clear gain in check time was **not** measured: an edit takes about 20 s in either package.

## 7. Refusals (each checked alone, next to a similar piece that is accepted)

| Piece | Code |
|---|---|
| two live layers that need each other (toy services) | `provider_cycle`: a layer or bundle here leads back to itself |
| a view of an effect used after `Effects.apply_all` | `live_view`: cannot mutate or move `world` while a view of it is still live |
| `Effects.apply_all(mut world, ..)` inside of `modify_actor`; `mut` of an effect next to `mut world` | `call_aliases` |
| a table of `fn` with a handler that has `needs` | `second_class_closure` |
| private field / private function of the world from `gemrb.fx` | `sealed_field_read` / `dot_call` |

Pieces: `scratchpad/refused.py`. Wrong versions: `scratchpad/mutants.py`.

## 8. Not run, or only concluded

- No value was compared with C++. The expected values of the tests come from reading `EffectQueue.cpp`.
- A nested refresh of the **same** actor during `apply_all`, an actor that is removed during its loop, a kill by a damage effect, a call of `Creatures.create`, and the depth of the stack.
- Left out of the queue: probability, resistances, saving throws, delayed timings, bounce back to the caster, targets other than 1 and 2, stacking limits, `apply_spell_at`, `undo_spell`.
- The speed of a refresh with many effects (each effect is copied twice), and the time of the lookup by name in `Rules.load`.
- `GuiRules.can_level_up` still takes `world` without `mut` here.
- An actor whose abilities are 0 dies in its first refresh, and then `World.damage` gives 0. Fixtures have to set the abilities.
