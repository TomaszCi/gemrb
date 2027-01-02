# How to run one stage

For every stage of a workstream that runs with the `e2e-first` skill.
A workspace can start from an old commit, so read this file with `git fetch origin` and
`git show origin/blood-migration:migration/blood/stage.md`.

`<ws>` is the change (`ws-11-world`), `N` the stage. What only stage `N` needs is in `.e2e-first/<ws>/next-stage.md`,
written by the stage before. If rules differ: the user's prompt, then this file, then `blood/AGENTS.md`, then the skill.

The prompt that starts a stage:

```
/e2e-first stage 13 of ws-11-world. First `git fetch origin`, then read
`git show origin/blood-migration:migration/blood/stage.md` and follow it. auto.
```

## Mode `auto`

Only when the user's prompt has the word `auto`. Without it, ask as the skill says.

- Ask nothing. The user has approved the requirements, the plan, spec findings and corrections of tests. In doubt
  take the recommended option and record it under Decisions in `proposal.md`.
- Do not end your turn while work is left. If something blocks you, finish all that does not depend on it, then report.
- Not covered, in any mode: merging and archiving (the user does both after the verification), and a rule of a plan file that says "ask the user".

## Start

1. Branch from `origin/blood-migration`, named as the prompt says or `TomaszCi/ws-<nn>-stg-<N>`. An existing
   branch of that name without commits of its own moves there. With commits: add `b` to the name.
2. The stages that the table of stages in `design.md` names under "After" are ticked in `tasks.md`. If not, stop.
3. Start the C++ build in the background (`cpp_build` in `blood/check.sh`, same options), once for the stage. When it
   is done, run the oracle on the untouched state (`vectors_e2e.py`) before any generator changes.

## Oracle

The plan file of the workstream names it under "Tests": vectors of C++ (WS-11 to 14, 16), pictures (WS-10), traces
of calls (WS-15). It comes from C++, before the Blood tests. No committed line of it changes to make a test pass
(`git diff --numstat` shows 0 deletions). No new section or test for what an existing one covers.

A defect of C++ is fixed in Blood and noted with a D number, never copied, also not behind a switch. Unsure whether
it is a defect or meant: port it as it is and note it as an open point for the user. The fix in Blood never waits.
The C++ engine is not changed (decided by the user on 2026-12-31): where a trace reaches such a fix, the test undoes the difference. Details are in `migration/blood/02-test-parity.md`, "Known differences". Every role reports
what it found of both kinds, and the last message lists them.

Code that only the enhanced editions reach is not ported, and new vectors use the original games only: the rule is in
`migration/blood/03-phases.md`, "The enhanced editions are not ported".

## Roles

You are the orchestrator. One agent that writes or runs commands at a time. Agents that only read may run beside it:
the planner beside the build, and the reviewer of round 1 on finished slices while the last one is written.
One exception: while the guarded run of a slice goes on in a copy of the repository, the test coder of the next slice
may read and write, but builds and tests nothing until that run has ended.

From WS-12 on, two agents may write at the same time (the user allowed it on 2026-12-30): the test coder of the next
slice works in a second checkout, `git worktree add -b <branch>-next ../<ws>-next`, while the implementation coder
finishes the current slice in the first.
- Both checkouts are in the one container. Every build and test run of both, also the guarded one, goes through
  `flock /tmp/gemrb-run.lock <command>`, so that only one runs at a time.
- When the slice is done, the orchestrator commits it, merges the `-next` branch into the branch of the stage, runs
  the affected tests once and removes the second checkout. The next implementation coder starts after that.
- If a merge has conflicts in anything but stubs, go back to one checkout for the rest of the stage and say so in
  the last message. Write the minutes that it saved or cost into `log.md`.

Each task gets a new agent. Resume one only for the rest of its own task. A report that says a command still runs
in the background is not a handover: wait for the next one.

A brief holds only: role, slice and task number, state (what passes, stubs, tests that fail and why), what is special,
and "read `migration/blood/stage.md`, the parts Oracle, your role, Commands". Do not copy rules into it.

**Planner.** Adds "Stage N" to `design.md`: 3 or 4 slices. For each: signatures, C++ lines, the sections of the
oracle that cover it already, new ones only for rules these do not reach, and the files and line ranges its coders
need to read. One table of all that waits for stage `N` (`next-stage.md`, and "stage N" in `blood/`, the change and
`migration/blood`): each entry is done in a slice, or has a reason and who does it. Takes the next free R, T and D
numbers after a grep. Splits the task in `tasks.md`.

The planner also lists the defects in the C++ lines of each slice, before any test exists: each plainly wrong result
with a D number and what Blood shall do, each unsure one as an open point. Signs are a comment that says something
else than the code, a value that wraps, arguments in the wrong order, a reference where a copy is meant, a comparison
that is never true, and state that is left for the next call. In stage 12 of WS-11 this came after the review and
took 2 h 17 min.

Then for each slice: test coder, implementation coder, next slice.

**Test coder.**
1. Generator first. Before the first compilation: fixed seeds for all random draws, the cases of the known
   differences, and a syntax check. One compilation of `blood_vectors` for the slice; a second one needs a reason in
   the report. Run the sections with `only.py`. A new section goes into the committed file at
   the place where the generator writes it: `only.py` does not show a wrong order. A defect that is found while writing goes to the orchestrator at once,
   and the test asks for the corrected result from the start.
2. Blood tests from that output. Values that are read from C++ and not run are marked.
3. Try the tests on a throwaway port in a copy outside the repository, correct helpers and setups. The copy stays in the scratchpad (Safe removal).
   The port is not handed over.
4. In the repository the new tests fail on an assertion, and the older ones pass.
5. A new D number without a section in `known_differences_world.txt` needs a line in `BLOOD_ONLY` of `vector_sections_tests.blood`, or T625 fails.
   Run that file too. If a difference saves something in another place, follow the value until it is loaded again: D1213 of WS-14 first lost a name that way.

A case in which C++ may end or hang runs in a process of its own in the generator (`CrashOrNot`, `LoadsOrNot`). Its clock stands still, so a thread
of the engine never sleeps and may hold a lock while the process is made: the child then waits for ever. `CrashOrNot` makes the locks new and has a limit of 60 s.

Tries no wrong versions: the reviewer does.

**Implementation coder.** Ports from C++, except for the defects (Oracle). Changes no test, helper, vector or generator, not even in a copy: a test
that looks wrong is reported with the C++ line, and the work goes on with the other failures. The orchestrator checks
the claim against C++ and gives it to a new test coder. Writes no
comment that an odd result is C++: it reports the line. Ends when the affected tests pass.

**Reviewers.** Two rounds after the last slice unless the prompt gives another number, each with a new reviewer,
written to `.e2e-first/<ws>/review-stage<N>-<round>.md`.
- Round 1: the whole stage. Round 2: the corrections of round 1, the code they touch, and the rules that round 1
  names as not tried. No wrong version twice.
- Wrong versions only with `blood/e2e/mutants.py`, in one list, started in the background while the reviewer reads.
  At most 40 in round 1 and 15 in round 2. One for each rule whose mistake a player would notice or that changes
  the random draws. The report names the rules that were not tried.
- After round 1: a new test coder (tests fail first if they show a defect), a new implementation coder, then only
  the survivors, once. The orchestrator checks the corrections against C++. Try each correction with the value 0, with
  a nested case and through the caller that the game uses.
- Round 2 reads while the gate runs. Its wrong versions run after the gate. Only **high** findings are corrected, and
  then the full gate runs again. All others, and the wrong versions that survived, become rows under "Open points" of
  the plan file of the workstream and one open task in `tasks.md`.

## Commands

The machine has 8 threads and 14 GB. One build or test run at a time, never a build beside tests.

- `export BLOOD_JOBS=$(nproc)` before every `blood test`.
- One `blood test` call with all affected files, without `--guard`. Never a loop with one file for each call. More
  than 8 files: the whole package once (`blood/world` takes 4 min).
- Before a helper or the name of a step changes, `git grep` it in `blood/e2e/*.h` and in all `*_tests.blood`. Run the
  tests of a new helper that copies a world once with `--guard`, as it can be 100 times as slow there.
- Collect all failures of a run before the next run. No `blood/check.sh` while working.
- With `--guard`: once at the end of a slice, by the orchestrator, in a copy of the repository outside of it, from the
  root of the copy (9 min). If it fails, a new implementation coder corrects it before the next slice gets code. Again
  only if code changed since.
- A command of more than a minute runs in the background with its output in a file. Wait for the notification:
  no `sleep`, no `tail --pid`. Read only the failures.
- **Safe removal.** Never `rm -rf` (or `rm -r`, `rm -f`) with a variable, `~`, a wildcard or braces in the path. The safety check stops such a
  command and waits for the user, also in mode `auto`: in stage 13 a stopped command waited for 8 hours in the night.
  - Best remove nothing. Every copy and every run gets a new folder with its own name in the scratchpad, and stays there.
  - If something has to go (disk space, a file in the repository): `rm` or `rm -r` with the full path written out, one folder, as a
    command of its own. In the repository `git rm` or `git worktree remove`.
  - The same for overwriting: no `>`, `tar -x`, `rsync` or `sed -i` to a path with a variable. Edits with the edit tool, no generated shell scripts.
  - Change files only with Edit and Write, also in a copy outside the repository. No edit script or other long heredoc inside a Bash command:
    the check reads its text too. In stage 1 of WS-14 such a script, which removed nothing, waited for 7 hours in the night. A script that
    is needed is written to the scratchpad with Write, and Bash only starts it by its full path. A Bash command has at most about 10 lines.
  - The orchestrator puts these rules into the brief of each agent word for word, and keeps to them too.
  - The orchestrator has a watcher running that reports a call without a result for 12 minutes, and looks at that agent at once.
  - One purpose for each command. If one is stopped or refused, do not bring it past the check in another form: leave the step out and report it.
- Read `blood/AGENTS.md` up to "Differences from C++", from there on only the rows of your D numbers. Read
  `design.md` by the line ranges of your slice.

## Push

After each slice whose guarded run passed, after each review round and at the end: commit, and push the branch of the stage
(`git push -u origin <branch>`), so that the container never has the only copy. Never push to `blood-migration` or
`master`, and never with `--force`. If a push fails, go on and say so in the last message.

## End

1. After the last slice, before the wrong versions of round 1, run `vectors_e2e.py` once on everything. Single
   sections do not show a wrong order or a step name that two sections use. Again after the corrections if a generator
   changed.
   Gate, after the corrections of round 1: finish the C++ build alone, then `blood/check.sh full` once. After a failure
   repeat that step and the ones after it. The full gate runs again only if a `.blood` file, C++ code of the engine or a
   committed vector changed.
2. Tick the tasks. Add to `.e2e-first/<ws>/log.md` a line with the UTC time at the start and end of each phase, and
   at the end a table of the times.
3. Replace `next-stage.md` with what stage `N+1` needs: what waits for it, and what this stage took per phase. A
   lesson for all stages goes into this file instead.
4. Commit on the branch and push it (Push).
5. Last message: what was built, the results of the gate, decisions taken for the user, open points, the time for
   each phase and kind of work (model, build, tests, wrong versions, waiting), and the same of the stage before.

Not to be cut: values from C++, wrong versions, the independent review, and the memory guard in the gate.
