# Design of the web app

**Reading:** a one-button remote on a phone fixed to the handlebar, read at arm's
length in daylight and pressed with a glove. Dials: ENERGY 3 / RHYTHM 1 /
MOTION 1.

| Choice | Reason |
|---|---|
| The whole screen changes colour | The state is understood before reading: white is visible, black is hidden, flashing red is jammed, grey is offline |
| One huge word per state | Confirms the colour, which is never the only signal |
| Button over about 40% of the screen | Easy to hit without looking closely; it says what the next press does |
| White layer folding up over black | The screen moves like the plate does |
| Red `#ff4a2b` for the jam only | Nothing else competes with the alert |
| Same colours in light and dark mode | The colours carry the state, so they cannot follow the phone's theme |
| Saira, 500 and 700 | Squared letters close to number plates and dashboards; stored on the ESP32 because its WiFi has no internet |

## Rules

- At rest, the screen and the button follow the sensor, not the last request.
- The button never moves from one state to another. Held sideways, the state is
  on the left and the button on the right.
- A second tap within 350 ms is ignored: a glove often taps twice.
- While jammed, the whole screen flashes between red and black (asked by the
  owner), once per second: more than three flashes can trigger seizures. The
  button does not flash, so that it stays easy to hit.
- The LED on the bike is not repeated in the app (asked by the owner).
- With "reduce motion", the colour changes at once and the jam is a steady red.
- No drawing of the bike (asked by the owner). The icon is a plain plate with an
  arrow for the folding movement.
