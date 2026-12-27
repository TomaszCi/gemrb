# blood-input Specification

## Purpose

Give the events, repeats, double clicks, hot keys, key maps and gamepad behaviour of the C++ input code, independent of the window.

## Requirements

### Requirement: R130 Events
`gemrb.host` SHALL give each event the repeats, buttons, modifiers and position that C++ gives it, and pass it to the same listeners.

#### Scenario: T400 The tests of the C++ event manager
- **GIVEN** the 2 tests of `gemrb/tests/core/Test_EventMgr.cpp`
- **WHEN** they run in Blood under their names
- **THEN** all pass

#### Scenario: T401 Dispatching equals C++
- **GIVEN** the vectors of 2000 random events of all types, with steps of the clock around 250 ms, moves around 5 pixels, modifiers, several fingers, touch input on and off, and text input on and off
- **WHEN** a Blood test dispatches the same events
- **THEN** the delivered events, their repeats, the held buttons and modifiers, the pointer, the number of fingers, and the requests to capture the mouse and to stop the text input are equal

#### Scenario: T402 Listeners
- **GIVEN** two hot keys on one key with a modifier, one of which takes the event, and monitors with different masks
- **WHEN** a Blood test dispatches the key with and without the modifier, removes a listener, and dispatches again
- **THEN** a hot key that takes the event hides it from later hot keys and from all monitors, monitors get only the types of their mask, and removed listeners get nothing

#### Scenario: T403 Buttons of controllers
- **GIVEN** all 15 buttons of a controller
- **WHEN** a Blood test presses two at a time and releases them in both orders
- **THEN** exactly the pressed ones are held (D130), A, B and the left stick also hold the action, menu and middle button of the mouse, and the DPad gives the arrow keys

#### Scenario: T429 Many repeats
- **GIVEN** a key that repeats every 30 ms
- **WHEN** a Blood test dispatches it 300 times
- **THEN** the repeats count up to 255 and stay there (D131)

### Requirement: R131 Key map
The key map SHALL bind the keys of `keymap.ini` to the functions of `keymap.2da` as C++ does.

#### Scenario: T404 Key maps equal C++
- **GIVEN** `demo/keymap.ini`, and a fixture with comments, sections, reserved names, names of more than one letter, keys that are used twice, `unmappable` entries, functions that are not in the table, and upper case
- **WHEN** a Blood test loads them and looks up all keys from 32 to 126 and all names
- **THEN** the modules, functions, groups and keys equal the vectors, and a lookup in another group gives nothing

#### Scenario: T405 Unusual key maps
- **GIVEN** no table, no file, an empty file, a line without `=`, and a value of spaces
- **WHEN** a Blood test loads them
- **THEN** loading without a table or file fails with a log message, and the other lines bind nothing

### Requirement: R132 Gamepads
Sticks and the DPad SHALL move the pointer, scroll the map and write text as in C++.

#### Scenario: T406 Sticks equal C++
- **GIVEN** the vectors of random values of both sticks with dead zones, speeds and accelerations, and steps of 0 to 100 ms
- **WHEN** a Blood test does the same steps
- **THEN** the pointer stays on the screen and has the same place, and the arrow keys are pressed and released at the same steps
- **AND** a stick at rest gives no event (D132), and a held stick keeps its direction if its dead zone grows (D138)

#### Scenario: T407 Soft keyboard equals C++
- **GIVEN** the vectors of 500 random presses of the DPad and the shoulder buttons
- **WHEN** a Blood test does the same presses
- **THEN** the text events are equal, and removing characters from an empty text starts again with an upper case letter
