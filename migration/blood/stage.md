# How to run one stage

For every stage of a workstream that runs with the `port-piece` skill (up to stage 1 of WS-14: `e2e-first`).
The rules for the speed of a stage (slices beside each other, the draft, the check of a slice, one review round) are
from 2027-01-02, after the logs of WS-11 stage 13, WS-12 stages 3 and 4 and WS-14 stage 1.
A workspace can start from an old commit, so read this file with `git fetch origin` and
`git show origin/blood-migration:migration/blood/stage.md`.

`<ws>` is the change (`ws-11-world`), `N` the stage. What only stage `N` needs is in `.e2e-first/<ws>/next-stage.md`,
written by the stage before. If rules differ: the user's prompt, then this file, then `blood/AGENTS.md`, then the skill.

The prompt that starts a stage:

```
/port-piece stage 13 of ws-11-world. First `git fetch origin`, then read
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

You are the orchestrator. The test coders were 70 % of the time of a stage, one after the other (335 to 425 min of
about 560). So the slices are written beside each other (the user allowed three on 2027-01-02):

- **Three slices at once**, each in a checkout of its own: `git worktree add -b <branch>-s<k> ../<ws>-s<k>`. A fourth
  slice starts when one is merged. In its checkout a slice has one agent at a time: test coder, then implementation coder.
- The machine has 8 threads and 14 GB for all of them. Agents read and write beside each other, but **every build and
  test run of every checkout goes through `flock /tmp/gemrb-run.lock <command>`**, so that only one runs at a time.
- The checkouts are made at the start, and the C++ build of each runs beside the planner, one after the other
  (`export CCACHE_BASEDIR=$PWD` in each, so that the later ones find the objects of the first).
- **A slice touches only its own files** (Planner). Only the orchestrator writes `design.md`, `tasks.md`, `proposal.md`,
  `blood/AGENTS.md`, `migration/blood/*` and `log.md`: the agents report rows for them, and the orchestrator adds them
  at the merge. In stage 4 of WS-12 both merges with conflicts came from such rows.
- **Merge.** When the check of a slice passes (Commands), the orchestrator commits it in its checkout and merges it into
  the branch of the stage. Conflicts in the list of stubs, in the list of the calls of the generator and in committed
  vectors are expected: keep both sides for code, and write the vectors again (`vectors_e2e.py --update`, then
  `git diff --numstat` against `origin/blood-migration` shows 0 deletions in them). Then the affected tests once.
- If a merge has conflicts in anything else, the slices that have not started run one after the other, and the last
  message says so. Write the minutes that the checkouts saved or cost into `log.md`.
- Agents that only read run beside all of this: the planner beside the builds, the reviewer on merged slices.

Each task gets a new agent. Resume one only for the rest of its own task. A report that says a command still runs
in the background is not a handover: wait for the next one.

A brief holds only: role, slice and task number, state (what passes, stubs, tests that fail and why), what is special,
and "read `migration/blood/stage.md`, the parts Oracle, your role, Commands". Do not copy rules into it.

**Planner.** Adds "Stage N" to `design.md`: 3 or 4 slices. For each: signatures, C++ lines, the sections of the
oracle that cover it already, new ones only for rules these do not reach, and the files and line ranges its coders
need to read. One table of all that waits for stage `N` (`next-stage.md`, and "stage N" in `blood/`, the change and
`migration/blood`): each entry is done in a slice, or has a reason and who does it. Takes the next free R, T and D
numbers after a grep. Splits the task in `tasks.md`.

The slices do not need each other, so that three can be written at once. Each gets from the planner:
- a header of the generator of its own (`blood/e2e/WorldVectors<Name>.h`, as `WorldVectors5.h` is one), a test file of
  its own, and the `.blood` files that it alone changes. A file that two slices need goes to one of them, and the other
  one comes after it ("after slice k" in the table);
- a range of its own of R, T and D numbers and of open points, with 10 spare D numbers, so that no coder has to grep;
- stubs for what it calls of another slice, written by the planner into the branch before the checkouts are made.

The planner also lists the defects in the C++ lines of each slice, before any test exists: each plainly wrong result
with a D number and what Blood shall do, each unsure one as an open point. Signs are a comment that says something
else than the code, a value that wraps, arguments in the wrong order, a reference where a copy is meant, a comparison
that is never true, and state that is left for the next call. In stage 12 of WS-11 this came after the review and
took 2 h 17 min.

Then in each checkout: test coder, implementation coder, check of the slice, merge.

**Test coder.**
1. Generator first. Before the first compilation: fixed seeds for all random draws, the cases of the known
   differences, and a syntax check. One compilation of `blood_vectors` for the slice; a second one needs a reason in
   the report. Run the sections with `only.py`. Nobody puts a section into a committed file by hand: `vectors_e2e.py --update` writes
   the files in the order of the generator (a wrong place failed the vectors in stage 13 of WS-11 and in stage 1 of WS-14). A defect that is found while writing goes to the orchestrator at once,
   and the test asks for the corrected result from the start.
2. Blood tests from that output. Values that are read from C++ and not run are marked.
3. Try the tests on a draft of the port in a copy outside the repository, correct helpers and setups. The copy stays in the scratchpad (Safe removal).
   The draft is handed over (decided by the user on 2027-01-02): the report gives its full path, and says for each function whether it was ported
   from the C++ lines or only made to pass.
4. In the checkout, without the draft, the new tests fail on an assertion, and the older ones pass.
5. A new D number without a section in `known_differences_world.txt` needs a line in `BLOOD_ONLY` of `vector_sections_tests.blood`, or T625 fails.
   Run that file too. If a difference saves something in another place, follow the value until it is loaded again: D1213 of WS-14 first lost a name that way.

A case in which C++ may end or hang runs in a process of its own in the generator (`CrashOrNot`, `LoadsOrNot`). Its clock stands still, so a thread
of the engine never sleeps and may hold a lock while the process is made: the child then waits for ever. `CrashOrNot` makes the locks new and has a limit of 60 s.

Tries no wrong versions: the reviewer does.

**Implementation coder.** Ports from C++, except for the defects (Oracle). Starts from the draft of the test coder, but trusts none of it:
it reads each function of the draft against its C++ lines, as the draft was only made to pass the tests, and reports each place where
the two differ and no test noticed (the reviewer gets that list for the wrong versions). Changes no test, helper, vector or generator, not even in a copy: a test
that looks wrong is reported with the C++ line, and the work goes on with the other failures. The orchestrator checks
the claim against C++ and gives it to a new test coder. Writes no
comment that an odd result is C++: it reports the line. Ends when the affected tests pass.

**Reviewers.** One round unless the prompt gives another number, in parts: a new reviewer reads each slice as soon as
it is merged, beside the slices that are still written, so that its high findings go into a later slice and one gate
is enough (stage 1 of WS-14: 39 of 39 wrong versions caught, one gate. Stage 4 of WS-12 had two rounds and two gates).
Written to `.e2e-first/<ws>/review-stage<N>-<round>.md`. The reviewer never sees the draft or the reports of the coders
of that slice, only the change, the tests, the code and C++: the draft made tests and code less independent, and the
reviewer is what is left of it.
- With two rounds: round 1 is the whole stage. Round 2: the corrections of round 1, the code they touch, and the rules that round 1
  names as not tried. No wrong version twice.
- Wrong versions only with `blood/e2e/mutants.py`, in one list, started in the background while the reviewer reads.
  At most 40 in round 1 and 15 in round 2. One for each rule whose mistake a player would notice or that changes
  the random draws. The report names the rules that were not tried.
- After round 1: a new test coder (tests fail first if they show a defect), a new implementation coder, then only
  the survivors, once. The orchestrator checks the corrections against C++. Try each correction with the value 0, with
  a nested case and through the caller that the game uses.
- Round 2 reads and is answered before the gate starts (it takes 6 min to read, and a high finding during the gate
  cost a second gate of 31 min). Its wrong versions run after the gate. Only **high** findings are corrected. All others, and the wrong versions that survived, become rows under "Open points" of
  the plan file of the workstream and one open task in `tasks.md`.

## Commands

The machine has 8 threads and 14 GB. One build or test run at a time, never a build beside tests.

- `export BLOOD_JOBS=$(nproc)` before every `blood test`.
- One `blood test --release` call with all affected files, without `--guard`. Never a loop with one file for each call. More
  than 8 files: the whole package once. Measured on 2027-01-02 for `blood/world`, 1566 tests: 395 s without `--release`
  and 198 s with it, both after a first run (519 s and 350 s for the first one, which compiles). The gate runs without `--release`.
- Which tests, from the smallest run up (measured on 2027-01-02; each call takes 17 to 70 s before its first test, so one call, not many):

  | While | Command | Picks |
  |---|---|---|
  | a failure is corrected | `blood test --release --failed` | the tests that failed in the last run |
  | a test is written | `blood test --release <its file> -k "T8"` | the tests of the slice by their T numbers |
  | a `.blood` file of the port changes | `blood test --release <that file>` | the tests beside it and of its direct callers (`blood/world/combat.blood`: 39) |
  | a file of `blood/fx` changes, before the report | `blood test --release <that file> --all-reaching` | all that reach it (`blood/fx/stats.blood`: 549 of 2058, about 2 min) |
  | a file of `blood/world` changes, before the report | `blood test --release blood/world blood/fx` | `--all-reaching` picks 1424 of its 1566 anyway (3 to 4 min) |
  | a package below them changes (`formats`, `res`, `streams`) | `blood test --release --skip-tag slow` | everything, 2039 tests in 4.5 min |

  `--release` with `--guard` is no faster than `--guard` alone (15 min for `blood/world`), so the guard runs as it is in the gate.
  A new compilation of `blood_vectors` takes 2 min, the engine before it 8 min once.
- Before a helper or the name of a step changes, `git grep` it in `blood/e2e/*.h` and in all `*_tests.blood`. Run the
  tests of a new helper that copies a world once with `--guard`, as it can be 100 times as slow there.
- Collect all failures of a run before the next run. No `blood/check.sh` while working.
- **Check of a slice**, by the orchestrator in the checkout of the slice, before the merge: `blood check`, `blood lint`,
  `blood test --release` of the affected packages, and `blood test --guard --timeout 180` of only the test files of the
  slice. If it fails, a new implementation coder corrects it. The run of everything with `--guard` is in the gate only
  (decided by the user on 2027-01-02): after each slice it held the lock for 18 to 33 min and found no defect in four stages.
  If the gate then fails in an older test, `git bisect` over the merges of the slices with that test alone.
- A command of more than a minute runs in the background with its output in a file. Wait for the notification:
  no `sleep`, no `tail --pid`. Read only the failures.
- **Safe removal.** Never `rm -rf` (or `rm -r`, `rm -f`) with a variable, `~`, a wildcard or braces in the path. The safety check stops such a
  command and waits for the user, also in mode `auto`: in stage 13 a stopped command waited for 8 hours in the night.
  - Since 2027-01-02 the hook `.claude/hooks/no_stall.py` refuses such a removal, and a heredoc of more than 15 lines, at once
    instead of waiting. A refusal is final: take the way that this list gives.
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

After each slice that is merged, after each review round and at the end: commit, and push the branch of the stage
(`git push -u origin <branch>`), so that the container never has the only copy. Never push to `blood-migration` or
`master`, and never with `--force`. If a push fails, go on and say so in the last message.

## End

1. After the last merge, before the wrong versions, run `vectors_e2e.py --once` on everything (one run of the
   generator, about half the 10 to 13 min of the full test, which runs in the gate). Single
   sections do not show a step name that two sections use. Again after the corrections if a generator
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
