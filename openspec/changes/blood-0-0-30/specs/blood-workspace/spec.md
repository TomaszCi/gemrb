## MODIFIED Requirements

### Requirement: R1 Blood workspace
The repository SHALL contain a Blood workspace at its root, pinned to toolchain
0.0.30, with one `gemrb.<area>` package per workstream area.

#### Scenario: T1 Workspace checks pass
- **GIVEN** a clean checkout with blood 0.0.30
- **WHEN** `blood check`, `blood lint` and `blood test` run at the repository root
- **THEN** each exits with 0, lint reports 0 findings, and at least one test passes

#### Scenario: T2 Every area has a package
- **GIVEN** a clean checkout
- **WHEN** the package manifests under `blood/` are read
- **THEN** every area named in `migration/blood/ws-00-bootstrap.md` has a package that sets `caps`

#### Scenario: T900 The Python spike still works
- **GIVEN** a clean checkout with blood 0.0.30 and CPython 3.13
- **WHEN** `migration/blood/python-spike/run.sh test gemrb.pythonspike` runs
- **THEN** it exits with 0
