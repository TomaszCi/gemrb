---
name: port-piece
description: Migrate one stage of a GemRB workstream from C++ to Blood, fast. Planner cuts the stage into independent slices, up to three slices are written at the same time in git worktrees (oracle vectors from C++ → Blood tests → draft port → verified port), each merged slice is reviewed at once with wrong versions, and one gate ends the stage. Use when the user invokes /port-piece, says "stage N of ws-NN-...", "port the next stage", "migrate this piece to Blood", or starts a stage of migration/blood. Replaces e2e-first for migration stages.
---

# port-piece

One stage of a workstream, from the plan to the gate. You are the orchestrator: you write no code of the port and no
tests, you start agents, check their claims against C++, merge, and keep the log.

**The rules are in `migration/blood/stage.md`.** Read it first, as its head says
(`git fetch origin`, `git show origin/blood-migration:migration/blood/stage.md`). This file only gives the order of
the work and what each agent is handed. Where the two differ, `stage.md` wins.

The change is the OpenSpec change `openspec/changes/<ws>/` (`openspec show <ws>`). Bookkeeping is in
`.e2e-first/<ws>/` (the folder keeps its name): `log.md`, `next-stage.md`, `review-stage<N>-<round>.md`.

## Why it is shaped this way

Measured on four stages of about 9.5 h each: the test coders, one after the other, were 70 % of the time; the run of
all tests with the memory guard after each slice held the machine for 18 to 33 min and found nothing; a second gate cost
31 min; two commands waited 7 and 8 hours for an approval. So: slices beside each other, a short check for each slice,
the review before the gate, and no command that can wait for an approval.

Not to be cut, whatever saves time: values from C++, wrong versions, a reviewer who has not seen the coders' work, and
the memory guard in the gate.

## The machine

8 threads and 14 GB for everything. Agents think, read and write beside each other. Builds and tests do not:
every one, in every checkout, runs as `flock /tmp/gemrb-run.lock <command>`. Put this sentence into each brief.

## Order of the work

```
start ─ planner ─┬─ slice 1: test coder → implementation coder → check → merge ─ reviewer part 1 ─┐
 (builds beside) ├─ slice 2: the same                                    → merge ─ reviewer part 2 ─┼─ corrections ─ gate ─ end
                 ├─ slice 3: the same                                    → merge ─ reviewer part 3 ─┤
                 └─ slice 4: starts when a checkout is free              → merge ─ reviewer part 4 ─┘
```

### 1. Start

As "Start" in `stage.md`. Also: make three checkouts (`git worktree add -b <branch>-s<k> ../<ws>-s<k>`) and start their
C++ builds one after the other, beside the planner. Start the watcher for calls without a result (Safe removal).

### 2. Planner (one agent, reads only, beside the builds)

Hand it: the stage, `next-stage.md`, the plan file of the workstream.
It returns "Stage N" for `design.md` as `stage.md` says, and for this skill above all:

- slices that do not need each other, each with its own generator header, test file, `.blood` files and number ranges;
- the stubs that let each slice compile alone;
- the defects of the C++ lines, before any test exists.

You write its output into `design.md`, `tasks.md` and `proposal.md`, commit the stubs, and only then bring the three
checkouts to that commit. Without the word `auto` in the prompt, show the plan and wait for the user's ACK here.
Check each D number of the plan against C++ yourself: plans had wrong sentences in every stage.

### 3. Slices (up to three at once)

In each checkout, one agent at a time:

1. **Test coder**: generator section, one compilation, `only.py`, Blood tests, a draft of the port in the scratchpad
   that makes them pass. Ends when the tests fail on assertions in the checkout and pass with the draft. Its report
   names the path of the draft.
2. **Implementation coder** (a new agent): gets the draft, reads each function against its C++ lines, finishes the
   port in the checkout. Touches no test. Reports where draft and C++ differed without a test noticing.
3. **You**: compare the code with C++, run the check of the slice (`stage.md`, Commands), commit, merge into the branch
   of the stage, write the vectors again with `--update`, run the affected tests once, push. Add the rows that the
   agents reported to the shared documents. Give the free checkout to the next slice.

A defect or an open point that an agent finds goes to you at once, not at the end of its task. A test that the
implementation coder calls wrong: you check the C++ line, and a new test coder corrects it.

### 4. Review (in parts, beside the slices)

As soon as a slice is merged, a new reviewer reads it: the change, the tests, the code, C++. Never the draft, never the
reports of the coders. It writes its findings and its list of wrong versions; the list runs with `mutants.py` when the
lock is free, in parts of 8 so that coders can build in between.

High findings of a part go into a slice that is still open, or into one round of corrections after the last slice
(new test coder, tests fail first, new implementation coder, the survivors once). All that is decided before the gate.

### 5. Gate and end

As "End" in `stage.md`: `vectors_e2e.py --once` after the last merge, the corrections, then the C++ build alone and
`blood/check.sh full` once. Remove the three checkouts with `git worktree remove`. Then the tasks, `log.md` with the
times, `next-stage.md`, the push and the last message.

In `log.md` also write, for the next stage: minutes of each test coder, minutes that agents waited for the lock,
conflicts at each merge, and what the gate found that the check of a slice had not. These four numbers say whether
three slices at once, and the short check, are still right.

## A brief

Role, slice, checkout (full path), task number, state (what passes, stubs, tests that fail and why), what is special,
the sentence about the lock, the rules of "Safe removal" word for word, and "read `migration/blood/stage.md`, the parts
Oracle, your role, Commands". Nothing else: no copied rules, no history.

Each task gets a new agent. A report that says a command still runs in the background is not a handover.
