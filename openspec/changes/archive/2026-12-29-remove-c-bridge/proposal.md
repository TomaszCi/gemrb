# Remove the bridge between C++ and Blood

## Why

The bridge let the C++ engine call Blood for random numbers, hashes, text conversion, stream decryption and paths. From WS-03 on no
workstream used it, and it would be thrown away with the C++ tree. The user decided to delete it and to keep it from coming back.

## What Changes

- **BREAKING** The CMake option `USE_BLOOD`, `cmake/Blood.cmake`, the package `gemrb.cabi` and the tests of the bridge are deleted.
  The C++ engine always uses its C++ code, as it did by default.
- The trace (`GEMRB_TRACE`) and the program `blood_vectors` stay. They are the reference for Blood and link nothing from it.
- `blood/check.sh` loses the mode `bridge` and fails if a bridge is added again.
- The migration plan forbids a bridge, and no workstream asks for one.

## Impact

- Specs: `blood-c-bridge` is removed, `blood-workspace` gets R300 and R301, and the others lose the words "without `USE_BLOOD`".
- The archived changes keep their text, as they are history.
