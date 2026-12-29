# WS-10 GUI

**Depends on:** WS-09, WS-06 (CHU) · **Unblocks:** 15 (its spike comes right after this), 16

## Scope

| Source | Lines |
|---|---|
| `GUI/View`, `Window`, `WindowManager`, `Control`, `Button`, `Label`, `TextArea`, `TextEdit`, `ScrollBar`, `ScrollView`, `Slider`, `Progressbar`, `Tooltip`, `GUIAnimation`, `GUIFactory`, `Console`, `ViewInterfaces.h` | ~9k |
| `GUI/TextSystem/*` (Font, GemMarkup, TextContainer) | ~2.5k |
| `FontManager.*`, plugin `TTFImporter` | ~0.7k |
| `GUI/GUIScriptInterface.*` (control handles for scripts) | small |

`GameControl`, `MapControl`, `WorldMapControl` are in WS-16.

## Design notes (see [01-strategy.md](01-strategy.md#ui-kit-mapping))

- WS-09 uses SDL2 instead of `ui`, which the user approved; `ui` stays open and needs more tests (see [01-strategy.md](01-strategy.md#deviation-sdl2-instead-of-ui)).
  So windows are drawn on a `gemrb.host.Surface`, and input comes from `gemrb.host.Events`.
- Immediate-mode style: each frame is drawn from GUI state; GemRB's retained `Window`/`Control` objects become plain data
  (`WindowState`, `ControlState`) owned by `Gui`.
- Callbacks (`Control::SetAction`, script callbacks) become `Msg` variants:
  `Msg.Control { window, control, event }`. WS-15 handles them, first with Python callables, later in Blood.
- CHU controls: drawn from BAM/MOS sprites at CHU rects.
  Engine-own windows (Console, GemRB options): open, `ui.kit` needs `ui` as the host.
- Fonts: BAM bitmap fonts drawn by the GemRB text system on a `Surface`;
  TTF fonts: open without `ui`, e.g. FFI to FreeType.
- `GemMarkup` (`[color=..]`, `[p]`, images inline) → own
  layout in `TextContainer` port.
- Modal stack, focus, tooltip delay, drag & drop of items (inventory) must
  match the C++ behavior.

## Tests

New: load every CHU in `demo/` and check rects/ids; TextArea tests from
`GUIScripts/demo/Tests.py` (`RunTextAreaTests`) ported to Blood; markup layout
tests (line breaks, colors); headless render goldens of demo windows.

## Split

10a view tree + window manager + events · 10b controls · 10c text system and
fonts · 10d console and engine-own windows.
