# Report of the CPython spike (WS-15, 15s)

Measured on 2026-12-31 with Blood 0.0.23, CPython 3.13.5 and clang 19 on Linux x86-64 (i5-8365U). All paths without a folder are in this one.

## 1. Answer

**Yes, 15a can go ahead, and WS-12 can start.** Blood that holds the state as `mut` can call Python, and Python can call Blood
functions that change the same state, also when this is nested. The compiler checks the borrows on this way. Conditions:

1. Functions that need the state are given to C as a **closure with `std.ffi.Ctx`**, not as `@c_fn`. **This departs from the rule
   "Callbacks from C use `@c_fn`"** of the plan. It is not `@export` either, and has no symbol. A `@c_fn` cannot get the state, see part 3.
2. The compiler does not check three things, which `gemrb.python` has to keep: the rule of the window, the limit of depth (both in part 3), and
   that the address of a borrowed Python object is not used after a script ran. So the C functions stay private to that package.
3. The layers of WS-12, WS-13 and WS-15 need each other in a circle, which Blood refuses. They are tied in one place of the engine, see part 4.
4. During an update a script gets `mut World` and services, but no `mut Engine` or `mut Gui`. Everything else that it needs is behind services.
5. `GuiRules.can_level_up` gets `mut World`.

**Decided by the user on 2026-12-31:** the closure is accepted for functions that need the state (1). `GuiRules.can_level_up` gets `mut World` (5). Load screens and
`CustomizeArea` stay events of the world, and are not called at once.

## 2. Checks

The suite has 13 tests. All of them passed on the final state with `./run.sh test gemrb.pythonspike`, and the same with `--guard`, `--release` and `--asan`. The row
for the speed is a program, `spike-bench`.

| Check | Result | Test | Measured |
|---|---|---|---|
| Python starts, imports a module of Blood, ends cleanly | passed | all; `values cross in both directions` | `Py_FinalizeEx` gives 0 in each test |
| `@c_fn` with numbers, text, tuple, dictionary | passed | `values cross in both directions` (`AddDirect`, `EchoDirect`) | |
| Nested call | passed, with a closure and not with `@c_fn` | `a nested call changes the state ...`, `layers that need each other`, `a script changes the real world ...` | 4 scripts inside of each other; the deepest one adds 5000 actors, which moves the arena |
| Errors in both directions | passed | `errors in both directions`, `an endless recursion ...` | also `SystemExit`, and a `RecursionError` for an endless recursion through both languages |
| References | passed | `references and memory do not grow`, `a callable can close its own control` | 100000 rounds: 18 more blocks of Python, 0 KiB more memory |
| GIL and threads | passed | `calls into Python stay on its thread ...`, `a thread that a script starts ...` | 0 of 800 tasks changed their thread; 65 to 100 of them ran on the thread of Python |
| Audio tasks | passed | `the tasks of the audio ...` | in 5 scripts, both tasks went on while the script ran; 0 calls from other threads |
| Window | passed | `an event of the window ...` | a pixel of `Window.shown` changes from red to green |
| Speed, at most 1 µs | passed | `spike-bench`, see part 5 | medians 82, 91 and 82 ns in three runs of `GetStat(1, 2)` through the closure (10 % to 90 %: 76 to 98; slowest sample 188) |

Other times, from the same three runs, with the range of their medians: `Add(i, 2)` 90 to 103 ns, the same through `@c_fn` 92 to 93, `SetStat` with a service 115 to 120.
Each has 101 samples of 200000 calls, without the time of the empty loop. Blood calls a Python function by its name in 1.07 to 1.10 µs (10000 calls for each sample).
No other build or test ran, but the machine was not idle: its load was 3 to 5, partly from the runs before.

**Ran:** the tests in four modes. `mutants.py`: 27 faults, and the test for each one fails, after it passed without the fault. `refused.py`: 11 pieces that the
compiler has to refuse, and 2 similar ones that it accepts. By hand: a trap of Blood inside of a script ends the program with status 101.

**Memory with `--guard` and `--asan`:** the guard keeps 64 bytes for each allocation of Blood that was freed. This was 156500 of 156980 KiB, measured with Blood
alone, and the test allows no more than that. With `--asan` the memory grew by 912 KiB, with a small quarantine. There Python uses `malloc`, so that the sanitizer sees
its objects, and the count of blocks is always 0. **`--asan` does not look for leaks:** starting and ending CPython alone leaves 148 KB, so `run.sh` turns that off.
The counts of blocks and the memory in the other modes stand for it.

**Review:** a new agent tried to refute the claims, and could not refute the nested call. It was right about the leak of a callable after an error, the test of the
audio, the missing limit of depth, results that became `None`, ids that were cut to 32 bits, and several sentences here. All of this is corrected.

**Read, not run:** the attributes in the generated code (part 3). **Concluded:** what part 4 says about workstreams that do not exist yet.

## 3. The nested call

```blood
pub fn run_function(mut world: World, module: str, name: str, arguments: Vec<Value>) -> Value
    needs { Effects, GuiRules, Python, Windows } fails { ScriptError } {
    let tuple = Object.of(Value.Tuple(arguments.clone())).into_raw()
    outcome(Python.call_name({ _ctx, function => answer(mut world, function) }, std.ffi.Ctx.null(), ..., tuple))?
}
fn answer(mut world: World, function: i32) -> i32 needs { Effects, GuiRules, Python, Windows } { ... }
```

The parameter of the C function is `answer: (std.ffi.Ctx, i32) -> i32, ctx: std.ffi.Ctx`. Blood puts the borrow of `world` and the state of the layers of the
caller into a record on the stack, and gives its address as the context. `answer` takes its arguments one by one (`int_argument(0)`), and a deeper
call makes a new closure from its own `mut world`. `blood guide ffi` does not describe this. It is known from the messages of the compiler and from these tests.

**Why it is sound**

- Rules of the language: the closure borrows `world` as `mut` until the C function returns, so the caller cannot use it meanwhile. `refused.py` shows that
  a view of an actor cannot live across a script, and that a script cannot run while an actor is being changed.
- Generated code: the context pointer of `spike_call_name` is passed without `readonly`, `noalias` or `nocapture`, and the function only has `nounwind nonlazybind`, so
  LLVM has to assume that the call changes everything that the context reaches. The pointer in the record is the `noalias` parameter itself, so the inner accesses are based on it.
- The rule of the window, in C: `host.callback` is set only while Blood waits in `spike_call`, `spike_call_name` or `spike_load`, and cleared while a Blood
  function runs. Without it `Py_DECREF` can run a `__del__`, which would call the closure again while its `mut` is in use. The script gets a
  `RuntimeError` instead (`a script outside of a call gets an error`). No script in `gemrb/GUIScripts` has a `__del__`.
- The limit of depth, in C: at most 100 calls of `GemRB` inside of each other, then a `RecursionError`. The limit of Python (1000 frames) alone is not enough, as it does not
  count the frames of Blood: the review overflowed a stack of 4 MB with it, and one of 8 MB after a script had raised it. The frames of the real engine are larger, so
  15a has to measure the stack of its deepest call.

**Rejected**

| Way | Why |
|---|---|
| `@c_fn` that gets the state | refused: a `World` and a `MutPtr<World>` do not cross to C, and it can need no ordinary service. It stays useful for functions without state |
| a raw address of the state | no function of Blood turns an address into a `mut World`, as `MutPtr` reads only flat values |
| a layer that holds `mut World` | refused (`layer_captures_borrow`) |
| moving the state out for the call (not tried) | the state would have to be in a global or a `Mutex`, and each function that takes `mut World` during an update would have to give it up. All of WS-12 and WS-13 would change |
| Python on a stack of its own, with requests (not tried) | no closure is needed, but each `GemRB` call changes the stack or the thread, and nested calls need one stack each. It is the way out if the closure disappears from Blood |

## 4. What follows

**WS-12 and WS-13**

- Pass the state as planned: `mut World` and an id. Never keep a view across a call of `Effects`, `Scripts` or `GuiRules`; the compiler refuses it.
- Write plain functions that name the services they need, also their own (`refresh_effects` in `world.blood`), and no layer that needs another live one. A test
  can still choose any layer, such as the `Off` ones.
- A table of `fn` cannot hold functions that need services (`refused.py`). The tables of opcodes, triggers and actions have to be a `match`.

**WS-16** ties the layers. They have no state, and each function provides the others for the plain function:

```blood
pub layer Effects.Engine: Effects needs { Python, Windows } {
    fn refresh(mut world: World, id: i64) { provide { Effects.Engine, Scripts.Engine } { refresh_effects(mut world, id) } }
}
```

- Services with state, such as `Resources`, `Python` and the windows, come from `main` through `needs`.
- The windows, the variables of `SetVar` and the loaded tables are not in `World`, and a layer cannot hold `mut Gui`. They are behind a service whose layer has
  them in a `Mutex` (`Windows.Live`). Each function locks only for itself and never calls a script. So `gemrb.guiapi` takes `mut World` and services.
- The main loop calls scripts in the same way. A layer that needs a C service cannot be provided in a block that is passed to a function (`refused.py`): write a function for it.

**`gemrb.world`:** one interface has to change: `GuiRules.can_level_up(world: World, ...)` becomes `mut world`, as a script needs one `answer` for all functions. In a copy
this was a change of 7 lines, and `blood check gemrb.world` passed. The 15 tests of
`services_tests`, `game_tests`, `fights_tests` and `journal_tests` passed there too; the others did not run. `CheckKarachUpgrade` needs a new function in `GuiRules`. `CustomizeArea` and the load screens
are events of the world and stay so (part 1), although the plan calls them at once.

**`gemrb.python`**

- Threads: Blood runs tasks on threads. A task did not change its thread in 800 tries, but this is an observation and no promise of Blood. The thread that joins tasks can run some of them
  itself. `extern service Python` is not `shareable`, so the compiler refuses every use of it in a task. The C file also compares the thread in each function.
- GIL: Blood code always holds it, and does not release it. Tasks do not need it. The interpreter can release it while a script runs, so threads of a script run only then, and
  get an error from `GemRB`. No script in `gemrb/GUIScripts` starts one.
- References: an owned object is a `linear struct Object`, arguments are borrowed for the call (as plain addresses, which the compiler does not check), and callables are in a dictionary in C by number. Numbers are not used again.
- Errors: a Blood function gives a `Result`, which becomes `RuntimeError` or `TypeError`. A Python error becomes `ScriptError` with its traceback. `PyErr_Print` is not
  used, as it ends the program for `SystemExit`. A result without a value in Blood, such as a list, is `Value.Other`.
- A trap of Blood inside of a script ends the program, like anywhere else.

**Changes for other plan files** (not made): `ws-15`: the rule about `@c_fn`, the first check, `mut Engine`/`mut Gui` in "Design", and load screens and `CustomizeArea` in the table of calls.
`ws-12`: no layer that applies, but functions. `ws-13`: the same, and `match` instead of tables of `fn`. `ws-16`: the tied layers and the services for windows, variables and tables.
`ws-10`: `Gui` behind a service. `blood/AGENTS.md`, "World": `can_level_up`.

## 5. Limits, open questions, how to run

- The closure with `std.ffi.Ctx` is not in the guide, and Blood is pre-alpha. The tests of `gemrb.python` have to cover it, so that a new version shows a change.
- Tried only on Linux with Python 3.13. The path of the header is in `python.c`, as Blood refuses include folders outside of a package.
- Text is UTF-8. Lone surrogates, and values deeper than 10, are refused as arguments.
- `gemrb.audio` and `gemrb.host` can only be used from the same workspace. `run.sh` therefore copies `blood/` and the spike to `build/python-spike`. Nothing outside of this folder changed.

```sh
cd migration/blood/python-spike
export BLOOD_JOBS=$(nproc)
./run.sh test gemrb.pythonspike          # also with --guard --timeout 300, --release and --asan
python3 refused.py                       # after run.sh
python3 mutants.py                       # after run.sh, 5 to 6 minutes
./run.sh build gemrb.pythonspike.main -o spike-bench && ../../../build/python-spike/spike-bench    # alone on the machine
```
