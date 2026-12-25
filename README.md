# MT-07 flip plate

ESP32 firmware for a servo-driven folding licence plate holder, mounted on a
2019 Yamaha MT-07. The bike is a static display model and is not ridden on the
road.

## Status

- [x] Servo test: find the "visible" and "hidden" angles
- [x] Full firmware: button, LED, reed sensor, jam detection
- [ ] WiFi access point and web app at `plaque.local`
- [ ] Motorcycle functions, see the [roadmap](#roadmap)

The plate logic is covered by unit tests, but nothing has been run on real
hardware yet.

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

The servo test only uses the servo. The firmware uses all the parts.

## Build and upload

Requires [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html).

```sh
pio run                              # compile the firmware
pio run -e servo_test -t upload      # flash the servo test (do this first)
pio run -e firmware -t upload        # flash the firmware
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
  servo stays off until the next press, which moves the plate to the other
  position.

| LED | Meaning |
|---|---|
| On | Hidden, confirmed by the sensor |
| Off | Visible, or moving |
| Blinking | Jammed |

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
alone to simulate a jam. The 6 V supply is not simulated.

## Roadmap

Nothing in this section is implemented yet.

### Phone control

- WiFi access point hosted by the ESP32, reachable at `plaque.local`
- Lightweight web app (PWA) served by the ESP32: one large Visible / Hidden
  button, the sensor state and a jam alert
- Possibly later: a React Native app over Bluetooth

### Motorcycle functions

The ESP32 will send commands to the original control unit through relays:

- Horn
- Left and right turn signals, hazard lights
- Headlight flash
- Brake light
- Starter, refused unless the ignition is on and the kill switch is on "run"
- Kill switch, with a relay that lets the current through at rest
- Changeover switch to send a 12 V circuit to output A or B

It will also read these inputs through PC817 optocouplers:

- Ignition on
- Position of the original kill switch
- Brake, read on the brake light wire

Planned hardware: two 8-channel 5 V relay modules, an MCP23017 I2C expander, a
4-channel PC817 module and a 12 V to 5 V step-down converter. The immobiliser
antenna must be left untouched.
