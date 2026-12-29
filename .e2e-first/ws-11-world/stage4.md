# Resume WS-11 Stage 4

**Finished on 2026-12-28, see `log.md`.** Do not apply the two patches again. What follows is the old handoff.

OpenSpec task 2.4 remains open. The two patches preserve unfinished work on top of Stage 3 (`adb539d1d`). Both applied cleanly in sequence to a fresh export. Neither draft passes Blood checks yet. No Claude session or scratch directory is needed.

## Restore movement and scripting first

Start at the repository root on the branch containing this handoff. Keep the active workspace green while fixing the draft. An unresolved name blocks all Blood packages.

```sh
root=$PWD
work=$(mktemp -d)
git archive HEAD | tar -x -C "$work"
cd "$work"
handoff=.e2e-first/ws-11-world
git apply --check "$handoff/stage4.patch" && git apply "$handoff/stage4.patch"
blood check blood/world
```

The export has no Git metadata. Read `blood/AGENTS.md`, the Blood skill and guides, and the restored Stage 4 sections of `openspec/changes/ws-11-world/design.md`. Use the scenarios in `specs/blood-scriptables/spec.md` under that change. The patch keeps Stage 3's additional tests and Stage 5's design. It includes the latest movement test draft with the helper renamed to `actor_number`, plus the scripting helpers shared by the door tests.

The first check reported four errors in `blood/world/`. Line numbers refer to the restored files.

- `movement_tests.blood:863` — type the first size as `0i32` for `LiveMap.spawn`.
- `movement_tests.blood:905` — supply the orientation of both path nodes. Check the direction of travel against the existing movement tests.
- `movement_tests.blood:922` — use `live.world.control.options.insert("Bored Timeout", ticks)`.
- `scripting.blood:406` — discard the result of `core.timers.remove(id)` so the closure returns unit.

Rerun `blood check blood/world` after these fixes. Then run `blood test blood/world --guard`. The patch adds 34 movement tests and 12 scripting tests. Verify both T586 walks against the tracked `world_ticks.txt`. The earlier 197/199 result predates that fixture, the D830 change, five movement tests and the scripting implementation. For D830 both search modes must repaint only living, scheduled neighbours within nine feet. Check T582–T584 against `world.txt` and the D831 exceptions in the proposal.

## Restore doors and locks second

From the same export, after the first patch compiles, run

```sh
git apply --check "$handoff/stage4-objects.patch" && git apply "$handoff/stage4-objects.patch"
blood check blood/world
```

This patch contains the T587 door test, lock test helpers, draft events and **throwaway** ports of Door.cpp and Highlightable.cpp. Keep the ports as test references. Implement the production code from C++ separately. The first combined check found duplicate `box_outline` in `door_tests.blood:9` and `area_queries_tests.blood:167`. The helpers return different types. Rename the door helper and its callers or adapt them to the existing helper.

Finish T587 and the locked-door event sequence in T563. Implement T588 containers and regions, then T589 overhead text. Container contents wait for Stage 9. Check the event interface before Stage 5. The door stub uses a structured `DefaultSound` with channel and position, while the Stage 5 design expects a numeric index. Reconcile the tests and design against C++.

## Close the stage

Run `blood/check.sh` in the export. Compare only the files listed by `git apply --stat` for each patch and any new Stage 4 files with the current branch. Bring reviewed changes back into `$root`, preserving concurrent edits. Exclude throwaway ports. Refresh the test hashes in `.e2e-first/ws-11-world/tests.sha256`, record results in `log.md`, and rerun `blood/check.sh` in the repository. Mark 2.4 complete only when its work passes. Validate with `openspec validate ws-11-world --strict`. Keep `stage5.patch` separate.
