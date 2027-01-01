## 1. Toolchain

- [ ] 1.1 Branch `blood/upgrade-0.0.30` from `blood-migration`, while no stage runs
- [ ] 1.2 `BLOOD_VERSION=0.0.30` in `scripts/orca-vm/blood-dev-box/image/Dockerfile`, and `libxtst6` for the input tests of `ui-evaluation`. That file has
  uncommitted changes of the user: commit them first, separately
- [ ] 1.3 Keep the old image under a second tag, then run `build-image.sh`. Containers that exist keep 0.0.23 until they are created again
- [ ] 1.4 On the host: `blood toolchain install 0.0.30`

## 2. Workspace

- [ ] 2.1 `BLOOD_TOOLCHAIN=0.0.30 blood pkg update`
- [ ] 2.2 `BLOOD_TOOLCHAIN=0.0.30 blood rewrite --to 0.0.30 --from 0.0.23 --apply --allow-dirty`, which sets the pin
- [ ] 2.3 `Dep { name: "gemrb.log" }` in the `package.blood` of `blood/world` and `blood/fx`, and what else `blood check` refuses in the code of WS-12
- [ ] 2.4 `.clone()` for the `drawing` of two places in `actor_drawing_tests.blood` ("colors of a drawn actor pulse", `Scene.first_part`) and for `found` in
  `button_text` of `items_tests.blood`
- [ ] 2.5 The version in `migration/blood/README.md` and `ws-00-bootstrap.md` (pin and offline copy), and the table in `01-strategy.md` from `proposal.md`

## 3. Checks

- [ ] 3.1 `blood/check.sh full` (T1)
- [ ] 3.2 `frame_bench.py` with 0.0.23 and with 0.0.30, alone on the machine. Write both into `ws-16-interface-core.md`. If a frame is more than
  10 % slower, ask the user before the merge
- [ ] 3.3 `migration/blood/python-spike/run.sh test gemrb.pythonspike` (T900), as it depends on behavior that the guide does not describe
- [ ] 3.4 The user merges

## 4. Then `ui-evaluation`, before WS-10

- [ ] 4.1 Update "What is known" and the expectations of T508 and T509 for 0.0.30
- [ ] 4.2 Run it with question B first (T500 to T503, T515 to T521). For question A run only T509; while releases of keys are missing, the answer is no
- [ ] 4.3 The user decides about `ui.kit` for 10d
