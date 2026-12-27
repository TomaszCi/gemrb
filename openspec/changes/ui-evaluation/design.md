# Design

## Order and gates

| Stage | Scenarios | Goes on if |
|---|---|---|
| 1. Build | T500 to T502 | T500 or T501 passes in an allowed way. Otherwise stop, draft the report to the Blood project, and ask the user |
| 2. Window and picture | T503 to T507 | T503 passes. If T504 or T506 fails, question A is "no", and stage 3 is reduced to T510 |
| 3. Input and control | T508 to T514 | always; T514 only while question A is open |
| 4. Controls and text | T515 to T519 | always |
| 5. Together with SDL2 | T520, T521 | always |
| 6. Result | T522 | - |

From reading, T508 and T509 are expected to fail for 0.0.23. They are still run, since a run is the point of this change, and since a new
version may differ.

## Code changes

- `migration/blood/ui-probes/`: one package per stage, with a `README.md` that has the commands. Not a member of `workspace.blood`.
- `migration/blood/ui-probes/send_input.py`: sends mouse and key events to a window under Xvfb through `ctypes` and `libX11`. `ui` can treat events
  that are marked as synthetic in another way, so the script uses the extension XTEST if its library is there, and the result names the way that was used.
- `migration/blood/ui-evaluation.md`: the result.
- `migration/blood/README.md`, `01-strategy.md` and `ws-10-gui.md`: a link to the result, and the decision of the user.

## How to run

    blood build ui.smoke.main -o smoke && ./smoke --headless-render out.png --frames 2
    cd migration/blood/ui-probes && xvfb-run -a python3 run.py

`run.py` builds the probes, runs them, and prints one line per scenario. T506 also needs a run on a machine with a real graphics driver and a display.

## Risks

- The software driver says nothing about the speed on real hardware, so without such a machine T506 stays "not tested" and question A stays open.
- `ui` is young and changes with each version of Blood. The result is only valid for the version that it names.
