Blood migration WS-00: bootstrap (workspace, C ABI bridge, test harness, trace hooks)

Target: this GemRB checkout, running in a blood-dev-box container. The toolchain is ready: blood 0.0.23, clang 19, cmake/ninja, gtest, xvfb, Vulkan/wgpu-native, openspec 2.4.2, LANG=en_US.UTF-8.

Context to read first:
- migration/blood/README.md (branch workflow and rules for every workstream)
- migration/blood/01-strategy.md and migration/blood/02-test-parity.md
- migration/blood/ws-00-bootstrap.md: the scope, deliverables and acceptance criteria of this task

Method: use the e2e-first skill for the whole step (planner, E2E test coder, implementation coder, reviewer loop, verification).
- Keep the spec and the change in OpenSpec. If openspec/ is missing, run `openspec init` for your agent tool. The change slug is `blood-ws-00-bootstrap`. Its acceptance scenarios are the Acceptance section of ws-00-bootstrap.md.
- The openspec CLI is already installed. You do not need to ask before you use it.
- User ACK gates of e2e-first: send the gate to the coordinator with `ask` (summary of the change, `openspec validate blood-ws-00-bootstrap --strict` result) and wait for the reply. Do not skip a gate.
- At the end, archive the change (`openspec archive blood-ws-00-bootstrap -y`) so the deltas merge into openspec/specs/.

Constraints:
- You may edit: blood/, openspec/, CMakeLists.txt files, cmake/, gemrb/core (only the trace writer and its hooks), migration/blood/ (only to record decisions or deviations).
- Do not change game behavior. With USE_BLOOD=OFF and GEMRB_TRACE=OFF, the build and `make test` must stay as they are now.
- The Blood language is pre-alpha. Use `blood guide` and `blood --help` for syntax and naming. Do not guess the language from memory.
- If a deliverable is not possible with blood 0.0.23 (for example --emit staticlib or --emit-header is missing), record that in the OpenSpec change and in migration/blood/ws-00-bootstrap.md, and tell the coordinator. Do not invent a workaround outside the scope.
- Base branch: `blood-migration`. Work on your own feature branch `blood/ws-00-bootstrap`, created from `origin/blood-migration`. If the workspace started on another branch or base, switch before the first commit.
- Commit with clear messages and push only your feature branch. Never commit to, push to or merge into `blood-migration` or `master`.
- Do not involve CI: do not add, change, run or wait for anything in .github/workflows/. Run all checks locally in this container.

Evidence that proves it is done (put it in worker_done):
- `blood check`, `blood lint`, `blood test` output (smoke test passes)
- C++ build with -DUSE_TESTS=ON -DUSE_BLOOD=ON: links one trivial exported Blood function, `xvfb-run ctest` passes
- C++ build with -DUSE_BLOOD=OFF: `xvfb-run ctest` passes (no regression)
- C++ build with -DGEMRB_TRACE=ON: a trace file from a demo session (state how you ran it and its length)
- `openspec validate --strict` and archive output
- branch name and the list of commits (git log --oneline origin/blood-migration..HEAD), and `git diff --stat origin/blood-migration...HEAD`
- scope of the change in plain words: what changed, why, and any effect on behavior
- open problems, and the deviations you recorded

Deliverable: the pushed feature branch, plus the archived OpenSpec change. The coordinator passes the scope to the user and waits. The user decides whether the branch is merged into `blood-migration`.
