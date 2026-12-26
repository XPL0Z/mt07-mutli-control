# MT-07 multi-control

An ESP32 project to control a 2019 Yamaha MT-07 from a phone: folding licence
plate, horn, lights and remote start. Only the folding plate was built: firmware,
web app and wiring guide. The bike is a static display model and is not ridden on
the road.

> **The project stops here.** Its next steps start to involve the immobiliser, and
> I do not wish to share information about how it works. The features that were
> planned next will therefore not be released, see
> [the list](#planned-features-that-will-not-be-released).

## Status

- [x] Servo test: find the "visible" and "hidden" angles
- [x] Full firmware: button, LED, reed sensor, jam detection
- [x] WiFi access point and web app at `plaque.local`
- [ ] Motorcycle functions, including remote start: cancelled, they will not be
  released

The plate logic is covered by unit tests and the web app was tried against a
simulated ESP32, but nothing has been run on real hardware yet.

## Wiring

| Part | Connection |
|---|---|
| 12 V supply (3 A fuse on a battery) | XL4015 IN+ / IN- |
| Servo red (+) | XL4015 OUT+, never the ESP32 |
| Servo brown (-) | XL4015 OUT- **and** ESP32 GND (common ground) |
| Servo orange (signal) | GPIO18 |
| 1000 µF 16 V capacitor | XL4015 OUT+ / OUT-, stripe on the OUT- side |
| Button | GPIO4 to GND |
| Status LED | GPIO2, through a 220 Ω resistor |
| MC-38 reed sensor | GPIO5 to GND |

**Set the XL4015 to 6.0 V with a multimeter before connecting the servo.**

![Wiring diagram of the plate](docs/wiring/plate.svg)

For a step-by-step assembly guide with drawings (in French), open
`docs/wiring/plate-guide.html` in a browser.

The diagram is generated from `docs/wiring/plate.yml` with
[WireViz](https://github.com/wireviz/WireViz) and Graphviz:
`wireviz -f s docs/wiring/plate.yml`. Only the servo wire colours come from the
part itself; the others are suggestions. Leave the VIN wire off while the ESP32
is plugged in over USB.

The servo test only uses the servo. The firmware uses all the parts.

## Build and upload

Requires [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html).

Choose the WiFi password first (8 to 63 characters). `secrets.h` is ignored by
git:

```sh
cp src/firmware/secrets.example.h src/firmware/secrets.h   # then edit it
```

```sh
pio run                              # compile the firmware
pio run -e servo_test -t upload      # flash the servo test (do this first)
pio run -e firmware -t upload        # flash the firmware
pio run -e firmware -t uploadfs      # flash the web app (the data/ folder)
pio device monitor                   # open the serial console (Ctrl+C to quit)
pio test -e native                   # run the unit tests on the computer
```

## Firmware

**The angles in `src/firmware/config.h` (20 and 110) are placeholders.** The
firmware moves the servo as soon as it starts, so find the real angles with the
servo test and update that file before connecting the servo to the plate.

- At power-up, the plate returns to the visible position. This first move runs
  at full speed; the next ones are slow.
- The button toggles the plate. A press during a move reverses it.
- The reed sensor is closed when the magnet is in front of it, which means the
  plate is visible.
- If the sensor disagrees with the expected position for 2 seconds, the plate is
  considered jammed and the servo signal is switched off.
- As soon as the sensor agrees again, the LED goes back to normal by itself. The
  servo stays off until the next press.
- After a jam or a move by hand, a press starts from the position seen by the
  sensor: it hides a visible plate and shows a hidden one.

| LED | Meaning |
|---|---|
| On | Hidden, confirmed by the sensor |
| Off | Visible, or moving |
| Blinking | Jammed |

## Web app

1. On the phone, join the WiFi network `MT07-Plaque`. It has no internet access:
   if the phone asks, stay connected anyway.
2. Open `http://plaque.local`, or `http://192.168.4.1` if the name is not found.
3. On an iPhone, use Share > Add to Home Screen to open it like an app.

The page is in French and made for a phone on the handlebar. The whole screen is
white when the plate is visible, black when it is hidden, flashing red when it is
jammed and grey when offline, with one large button. It works alongside the physical
button. The design choices are in [DESIGN.md](DESIGN.md).

The page cannot keep the screen on, because browsers only allow it over HTTPS. On
an iPhone, set Settings > Display & Brightness > Auto-Lock to Never while the
phone is on the handlebar.

Outside the WiFi network, the browser shows its own error page: offline support
would need HTTPS.

The files are in `data/`, with no framework and no build step. The font is Saira,
under the [SIL Open Font License](data/saira-OFL.txt).

| Request | Effect |
|---|---|
| `GET /api/plate` | State: `state` (`moving`, `visible`, `hidden`, `jammed`), `targetVisible`, `magnet`, `servo` |
| `POST /api/plate?visible=0` | Hide the plate (`1` to show it) |

To try the app without an ESP32, run `python3 tools/mock_server.py` and open
`http://localhost:8000`.

## Servo test

The servo does not move until the first command. That first move runs at full
speed, because the starting position is unknown: keep your fingers clear, and
ideally run it once with the servo detached from the plate.

| Command | Action |
|---|---|
| `0` to `180` | Move slowly to that angle (start with `90`) |
| `+` / `-` | Move by 5 degrees |
| `v` / `h` | Save the current angle as visible / hidden |
| `t` | Go to hidden, then back to visible |
| `x` | Switch the servo signal off |
| `?` | Show the help |

Sending anything during a move interrupts it. If the servo buzzes against a
stop, move it back right away or cut the 6 V supply. Saved angles are lost at
reset, so write them down.

## Simulation

`diagram.json` and `wokwi.toml` describe the circuit for the
[Wokwi extension for VS Code](https://docs.wokwi.com/vscode/getting-started).
Run `pio run` first, then start the simulator: it runs the firmware.

Click the button to move the plate. A slide switch stands in for the reed
sensor, so flip it by hand during each move, as the magnet would. Leave it
alone to simulate a jam. The 6 V supply is not simulated, and the web app is not
loaded: use the mock server for it.

## Planned features that will not be released

The project stopped before these steps. None of them is done.

- Try the plate, the firmware and the web app on the real hardware
- Find the real servo angles

`design/all-options-preview.html` is a simulated preview of the app with every
planned control. Open it in a browser. `design/web-app-preview.html` shows the
current app, with the plate only.

### Phone control

- Possibly later: a React Native app over Bluetooth

### Motorcycle functions

The ESP32 was going to send commands to the original control unit through relays:

- Remote start from the phone
- Horn
- Left and right turn signals, hazard lights
- Headlight flash and high beam
- Brake light
- Starter, refused unless the ignition is on and the kill switch is on "run"
- Kill switch, with a relay that lets the current through at rest
- Changeover switch to send a 12 V circuit to output A or B

It was also going to read these inputs through PC817 optocouplers:

- Ignition on
- Position of the original kill switch
- Brake, read on the brake light wire

Planned hardware: two 8-channel 5 V relay modules, an MCP23017 I2C expander, a
4-channel PC817 module and a 12 V to 5 V step-down converter. The immobiliser
antenna must be left untouched.
