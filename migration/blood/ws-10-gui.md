# WS-10 GUI

**Depends on:** WS-09, WS-06 (CHU) · **Unblocks:** 15a, 16

## Scope

| Source | Lines |
|---|---|
| `GUI/View`, `Window`, `WindowManager`, `Control`, `Button`, `Label`, `TextArea`, `TextEdit`, `ScrollBar`, `ScrollView`, `Slider`, `Progressbar`, `Tooltip`, `GUIAnimation`, `GUIFactory`, `Console`, `ViewInterfaces.h` | ~9k |
| `GUI/TextSystem/*` (Font, GemMarkup, TextContainer) | ~2.5k |
| `FontManager.*`, plugin `TTFImporter` | ~0.7k |
| `Timer.*` (repeat and delay of controls, it had no owner) | 0.1k |
| `GUI/GUIScriptInterface.*` (control handles for scripts) | small |

`GameControl`, `MapControl`, `WorldMapControl` are in WS-16.

## Design notes (see [01-strategy.md](01-strategy.md#ui-kit-mapping))

- WS-09 uses SDL2 instead of `ui`, which the user approved; `ui` stays open and needs more tests (see [01-strategy.md](01-strategy.md#deviation-sdl2-instead-of-ui)).
  So windows are drawn on a `gemrb.host.Surface`, and input comes from `gemrb.host.Events`.
- Immediate-mode style: each frame is drawn from GUI state; GemRB's retained `Window`/`Control` objects become plain data
  (`WindowState`, `ControlState`) owned by `Gui`.
- `Gui` is behind a service, whose layer has it in a `Mutex`, as a layer cannot hold `mut Gui` and the windows are not in `World`
  ([report of the spike](python-spike/REPORT.md#4-what-follows), `Windows.Live` there). Scripts change windows during an update
  through this service. Each function locks only for itself, and never calls a script while it holds the lock.
- Callbacks (`Control::SetAction`, script callbacks) become `Msg` variants:
  `Msg.Control { window, control, event }`. WS-15 handles them, first with Python callables, later in Blood.
- CHU controls: drawn from BAM/MOS sprites at CHU rects.
  Engine-own windows (Console, GemRB options): open, `ui.kit` needs `ui` as the host.
- Fonts: BAM bitmap fonts drawn by the GemRB text system on a `Surface`.
- **TTF fonts: FreeType through FFI** and a small C file, as the plugin `TTFImporter` does. The user
  confirmed this on 2026-12-30. `demo/override/fonts.2da` has only
  TTF fonts (Lato-Bold, Eadui), so no text of the demo game shows without them, and every test with the demo
  game in WS-15a and WS-16 needs them. With the same library, text can be compared with the C++ engine pixel
  by pixel. `libfreetype-dev` is in the image. It is the first task of 10c.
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
