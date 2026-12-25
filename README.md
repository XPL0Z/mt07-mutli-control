# MT-07 flip plate

ESP32 firmware for a servo-driven folding licence plate holder, mounted on a
2019 Yamaha MT-07. The bike is a static display model and is not ridden on the
road.

## Status

- [x] Servo test: find the "visible" and "hidden" angles
- [ ] Full firmware: button, LED, reed sensor, jam detection
- [ ] WiFi access point and web app at `plaque.local`

Only the servo test exists so far. It compiles, but has not been run on real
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

The servo test only uses the servo. The other parts are for the full firmware.

## Build and upload

Requires [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html).

```sh
pio run                # compile
pio run -t upload      # flash the ESP32 over USB
pio device monitor     # open the serial console (Ctrl+C to quit)
```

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
Run `pio run` first, then start the simulator. A slide switch stands in for the
reed sensor, and the 6 V supply is not simulated.
