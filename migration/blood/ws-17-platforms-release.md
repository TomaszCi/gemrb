# WS-17 Platforms, packaging, removal of C++

**Depends on:** all · **Unblocks:** release

It comes after [phase 6](03-phases.md), since BGEE and BG2EE became the last phase. This place is a proposal: the user's list of phases does not name this
workstream. The Linux package can move to the end of phase 2. The removal of C++ cannot, as the C++ engine is the
oracle for the opcodes and scripts of the phases 3 to 6.

## Scope

- `platforms/` (android, apple, linux, windows, vita, amiga): Linux is the only target that is
  built and tested, as there is no machine with macOS or Windows and no CI. macOS and Windows are
  kept as targets, and called "not tested" until somebody builds and runs them there. Drop Vita and
  Amiga (no Blood target).
- Android is open. The host is SDL2 through FFI, so `ui.android` does not help: it needs a build of
  Blood for Android (`blood build --target`, not tried) with the Java part of SDL2. Evaluate it
  here, or drop it.
- Each platform has to ship or find the C libraries that the engine binds: SDL2, OpenAL,
  libvorbisfile, iconv, FreeType if WS-10 takes it, and CPython until 15b removes it.
- `tools/`, `admin/` (key/bif tools, header generators): port the ones still
  used to Blood CLIs (`cli` std module) or delete.
- Packaging: AppImage, macOS bundle, data install paths (`DATA_DIR`,
  `GUIScripts` no longer installed, `unhardcoded`, `override`).
- Delete: CMake tree, C++ sources, plugins, `GUIScript` plugin, Python
  dependency, `fmt`, GoogleTest; move `gemrb/tests/resources` to stay as shared
  fixtures for `blood test`.
- Docs: `INSTALL`, `README.md`, `CONTRIBUTING.md`, `gemrb/docs/`, man page.

## Acceptance

- All ported tests pass; differential trace suite passes on demo, BG1 and BG2.
- Full play-through checklist for BG1 and BG2 (manual, tracked as issues), and for each other game whose
  phase was reached. A game whose files never came in is released as "ported, not verified with game data", see
  [Game data on the machine](README.md#game-data-on-the-machine).
- No C++ or Python in the repository except third-party FFI headers.
