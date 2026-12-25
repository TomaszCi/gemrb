# WS-17 Platforms, packaging, removal of C++

**Depends on:** all · **Unblocks:** release

## Scope

- `platforms/` (android, apple, linux, windows, vita, amiga): keep Linux and
  macOS; Windows when Blood's Windows support is stable; Android via
  `ui.android` (evaluate); drop Vita and Amiga (no Blood target).
- `tools/`, `admin/` (key/bif tools, header generators): port the ones still
  used to Blood CLIs (`cli` std module) or delete.
- Packaging: AppImage, macOS bundle, data install paths (`DATA_DIR`,
  `GUIScripts` no longer installed, `unhardcoded`, `override`).
- Delete: CMake tree, C++ sources, plugins, `GUIScript` plugin, Python
  dependency, `fmt`, GoogleTest; move `gemrb/tests/resources` to stay as shared
  fixtures for `blood test`.
- Docs: `INSTALL`, `README.md`, `CONTRIBUTING.md`, `gemrb/docs/`, man page.
- CI: drop C++ jobs, keep Blood jobs, demo smoke, nightly save diff.

## Acceptance

- All ported tests pass; differential trace suite passes on demo and on each
  available commercial game.
- Full play-through checklist per game (manual, tracked as issues).
- No C++ or Python in the repository except third-party FFI headers.
