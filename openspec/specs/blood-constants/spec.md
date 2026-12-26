# blood-constants Specification

## Purpose

Defines the constants of the Infinity Engine in Blood and how they are kept equal to the C++ headers.

## Requirements

### Requirement: R18 Infinity Engine constants
The `gemrb.ie` package SHALL contain every constant and enum value of `ie_stats.h`, `damages.h`,
`overlays.h`, `ie_cursors.h`, `defsounds.h`, `opcode_params.h`, `ie_feats.h`, `strrefs.h`,
`versions.h`, `voodooconst.h` and `errors.h`, the resource types of `SClassID.h`, the enums and
`CHARGE_COUNTERS` of `globals.h` and `ie_types.h`, and the debug modes of `Debug.h`, with the
value that the C++ compiler gives them.

#### Scenario: T48 Constants are current
- **GIVEN** the C++ headers and a C++ compiler
- **WHEN** `python3 blood/ie/generate.py --check` runs
- **THEN** it exits with 0, because the constants it computes from the headers equal `blood/ie/ie.blood` byte for byte

#### Scenario: T49 A changed header is noticed
- **GIVEN** a copy of the headers in which `DAMAGE_ACID` is 3, and another in which `DAMAGE_ACID` is missing
- **WHEN** `generate.py --check` runs on each copy
- **THEN** it exits with 1 both times and names `DAMAGE_ACID`

#### Scenario: T50 Known values
- **GIVEN** the package `gemrb.ie`
- **WHEN** a Blood test reads constants of several headers
- **THEN** the slashing damage is 256, the resource type of 2DA is 1012, `STATE_CANTLISTEN` is 0x80080FED, the last biography string is 62021, the invalid string reference is 4294967295, the stun and tenser icons are both 55, and the counts of game flags, feats and string indices are 91, 96 and 200
