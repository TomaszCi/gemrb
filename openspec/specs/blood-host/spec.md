# blood-host Specification

## Purpose

Show drawn frames in a window through SDL2, and turn its input into events in the coordinates of the game.

## Requirements

### Requirement: R137 Window
The layer `Host.Sdl` SHALL show surfaces in a window and give its input as events in the coordinates of the game.

#### Scenario: T422 Showing a frame
- **GIVEN** a window of 640 by 480 of the video driver `dummy`
- **WHEN** a Blood test shows a surface of random opaque colors, and one of another size
- **THEN** reading the window back gives the same pixels, and the second one is shown scaled, with the nearest pixel if that quality is asked for, and smoothly by default
- **AND** the pointer of the system is hidden

#### Scenario: T423 Input of the window
- **GIVEN** SDL events for each key that C++ translates with and without Num Lock, letters with modifiers, text, all mouse buttons, both wheels with and without Shift, fingers, and buttons and sticks of a controller
- **WHEN** a Blood test puts them into the queue of SDL and polls the host
- **THEN** the events are those of `EventMgr`, including the release of keys and the right button, keys without a character do not count as another key (D135), mouse events that SDL makes from touches are dropped, and Ctrl+V and the middle button give the text of the clipboard
- **AND** a key that follows a click in the same poll is not taken for text, and without gamepads a controller gives nothing

#### Scenario: T424 Coordinates in a scaled window
- **GIVEN** a game of 640 by 480 in a window of 1280 by 720
- **WHEN** a Blood test sends clicks into the picture and into the bars beside it
- **THEN** the picture keeps its proportions, and the positions are those in the game, limited to the screen for the bars

#### Scenario: T425 State of the window
- **GIVEN** an open host
- **WHEN** a Blood test switches full screen, text input and grabbing of the mouse on and off, captures the mouse, sets a title, and sends a request to quit, a redraw request, and that the pointer left or the window was minimized
- **THEN** each question gives the new state, and the requests arrive as events

#### Scenario: T426 No window
- **GIVEN** a video driver that does not exist, and a size of 0 by 0
- **WHEN** a Blood test opens a window
- **THEN** it fails with `NoWindow` and a message, and opening a correct one afterwards works

### Requirement: R138 Test vectors of the host
The committed vectors SHALL come from the C++ code.

#### Scenario: T427 Vectors and differences are current
- **GIVEN** a build of `blood_vectors` without `USE_BLOOD`
- **WHEN** `vectors_e2e.py` runs
- **THEN** the files `host.txt` and `known_differences_host.txt` equal the committed ones, and the second one shows D130 to D135, D138 and D139, and `host.txt` shows D136

#### Scenario: T428 A game in a window
- **GIVEN** a small program of the tests that opens a window under xvfb, draws a sprite and fog, and ends when a hot key is pressed
- **WHEN** it runs, and the key is sent
- **THEN** the shown pixels are those of the surface, and it ends without an error
