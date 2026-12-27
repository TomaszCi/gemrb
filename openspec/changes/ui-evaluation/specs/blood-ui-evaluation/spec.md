## ADDED Requirements

### Requirement: R200 Build
The evaluation SHALL show whether a program with `ui` can be built and started on Linux in a way that the project can support.

#### Scenario: T500 Official smoke test
- **GIVEN** the packages that the README of `ui` names, and the pinned version of Blood
- **WHEN** the tester builds `ui.smoke.main` as the README says, and runs it with `--headless-render out.png --frames 2`
- **THEN** both commands end with status 0 and `out.png` shows the picture

#### Scenario: T501 Own program
- **GIVEN** a small package that depends on `ui`, `ui.app` and `gpu`
- **WHEN** the tester builds it with `blood build`, once with the pinned and once with the newest version of Blood
- **THEN** the build succeeds without a patch or a wrapper that removes flags of the compiler, or the exact error is written down

#### Scenario: T502 Machine without the libraries
- **GIVEN** the program of T501 and no renderer or no display
- **WHEN** the tester starts it
- **THEN** it ends with an error that the program can handle, and does not crash

### Requirement: R201 Window
The evaluation SHALL show whether `ui` opens and controls a real window.

#### Scenario: T503 Opening and closing
- **GIVEN** X11 through Xvfb, and Wayland if a compositor is installed
- **WHEN** a probe opens a window of 640 by 480 with a title, resizes it, closes it, and repeats that 100 times
- **THEN** the window has the title and the sizes, a request to close arrives in the program, and the memory does not grow with each window

### Requirement: R202 Showing the game
The evaluation SHALL show whether a frame that is drawn in memory can be shown exactly and fast enough.

#### Scenario: T504 Exact pixels
- **GIVEN** a frame of 640 by 480 with random opaque colors
- **WHEN** a probe shows it with `replace_image` and `v.image`, and reads it back from the renderer and from the window
- **THEN** each pixel equals the source, as it does with the host of WS-09

#### Scenario: T505 Scaled picture
- **GIVEN** the same frame in a window of 1280 by 720
- **WHEN** a probe shows it
- **THEN** the proportions are kept, and the result says whether the nearest pixel and smooth scaling can both be chosen

#### Scenario: T506 Speed
- **GIVEN** frames of 640 by 480 and of 1920 by 1080 that change each time, in a build with `--release`
- **WHEN** a probe shows 300 of each and measures the time from the upload to the end of `present`
- **THEN** 95 of 100 frames of 1920 by 1080 take at most 8 ms on a real graphics driver, which leaves the other half of a frame to the drawing; times with the software driver are only written down

#### Scenario: T507 Long run
- **GIVEN** the probe of T506
- **WHEN** it replaces the picture 20000 times
- **THEN** the memory of the process and of the graphics driver stays the same after the first 1000

### Requirement: R203 Input of the game
The evaluation SHALL show whether `ui` gives all the input that `gemrb.host.Events` needs.

#### Scenario: T508 Mouse
- **GIVEN** a real window under X11
- **WHEN** a probe is sent presses, releases and double clicks of the left, right and middle button, moves with and without a button, and both directions of both wheels
- **THEN** each of them arrives with its button and its position

#### Scenario: T509 Keys
- **GIVEN** a real window under X11
- **WHEN** a probe is sent letters, function keys, arrows, the keypad and modifiers, each pressed, held and released
- **THEN** presses, repeats and releases arrive, and Ctrl, Shift and Alt can be told apart

#### Scenario: T510 Text
- **GIVEN** a keyboard layout with dead keys, and an input method if one is installed
- **WHEN** a probe is sent text with letters outside of ASCII
- **THEN** the program gets the right characters

#### Scenario: T511 Gamepad and touch
- **GIVEN** the event types of `ui`
- **WHEN** the tester looks for gamepads and touch, and runs a gamepad library beside `ui` with a virtual controller
- **THEN** the result says what `ui` gives, and whether the library works in the same program

### Requirement: R204 Control of the game window
The evaluation SHALL show whether `ui` has the functions that the service `Host` needs.

#### Scenario: T512 Full screen, pointer and clipboard
- **GIVEN** a real window
- **WHEN** a probe switches full screen on and off, hides the system pointer, keeps the pointer in the window, and copies and pastes text
- **THEN** each of them works, or is written down as missing

#### Scenario: T513 Main loop
- **GIVEN** a program that has its own loop with 30 steps per second
- **WHEN** a probe calls `ui` from that loop instead of `ui.run`
- **THEN** the input arrives in each step, and `ui` does not hold up the loop while there is no input

#### Scenario: T514 Second layer of the host
- **GIVEN** T500 to T513 without a failure that excludes question A
- **WHEN** the tester writes a throwaway layer `Host.Ui` and runs the window tests of WS-09 that do not need SDL with it
- **THEN** they pass, or each failure is explained

### Requirement: R205 Controls
The evaluation SHALL show whether `ui.kit` can make the engine's own windows.

#### Scenario: T515 Options window
- **GIVEN** a probe with a button, a switch, a slider, a list to select from, tabs and a text field
- **WHEN** it is used once with the mouse and once with only the keyboard
- **THEN** each control changes its value and gives its message, and the focus can be seen

#### Scenario: T516 Console
- **GIVEN** a probe with a text field and 10000 lines of output
- **WHEN** lines are added while the user scrolls and types
- **THEN** typing and scrolling stay below 16 ms per frame, and the history of the field works

#### Scenario: T517 Dialog
- **GIVEN** a probe with an error dialog above other controls
- **WHEN** the dialog is open
- **THEN** the controls below it do not react, and Enter and Escape close it

### Requirement: R206 Text and fonts
The evaluation SHALL show whether `ui` draws the text that GemRB needs.

#### Scenario: T518 Languages and font files
- **GIVEN** a TTF file from a folder of the game, and texts in Polish, Russian, Japanese and Korean
- **WHEN** a probe shows them at three sizes
- **THEN** no character is missing if the font has it, and the measured width fits the drawn one

#### Scenario: T519 Text for the game
- **GIVEN** a text that is drawn by `ui` without a window
- **WHEN** a probe reads its pixels
- **THEN** the result says whether WS-10 could draw TTF text of the game this way instead of with FreeType

### Requirement: R207 Living together
The evaluation SHALL show whether `ui` works in the same program as the host with SDL2.

#### Scenario: T520 Two libraries, two windows
- **GIVEN** a program with a window of `gemrb.host` and one of `ui`
- **WHEN** both are open, get input in turns, and are closed in both orders
- **THEN** each window gets only its own input, and the program ends with status 0

#### Scenario: T521 Tests without a display
- **GIVEN** the controls of T515
- **WHEN** a Blood test drives them with `ui.FakeShell`
- **THEN** it passes with `blood test --guard` and without a display, so WS-10 can test its windows in `blood/check.sh`

### Requirement: R208 Result
The evaluation SHALL end with a committed result from which the user can decide.

#### Scenario: T522 Report
- **GIVEN** the runs of T500 to T521
- **WHEN** the tester writes `migration/blood/ui-evaluation.md`
- **THEN** it has for each scenario "passed", "failed" or "not tested", with the command, the output and the versions, answers questions A and B by the pass criteria, and says "read" wherever nothing was run
