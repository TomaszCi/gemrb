# blood-workspace Specification

## Purpose

Defines the Blood workspace that all ported GemRB modules live in: its location, toolchain version and packages.

## Requirements

### Requirement: R1 Blood workspace
The repository SHALL contain a Blood workspace at its root, pinned to toolchain
0.0.23, with one `gemrb.<area>` package per workstream area.

#### Scenario: T1 Workspace checks pass
- **GIVEN** a clean checkout with blood 0.0.23
- **WHEN** `blood check`, `blood lint` and `blood test` run at the repository root
- **THEN** each exits with 0, lint reports 0 findings, and at least one test passes

#### Scenario: T2 Every area has a package
- **GIVEN** a clean checkout
- **WHEN** the package manifests under `blood/` are read
- **THEN** every area named in `migration/blood/ws-00-bootstrap.md` has a package that sets `caps`
