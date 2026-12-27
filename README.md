# Pico servo sweep

This Raspberry Pi Pico SDK example sweeps a standard positional servo left and
right on GPIO 7, starting at +/-15 degrees. The sweep starts automatically
when the Pico is powered.

## Wiring

- Servo signal: Pico GPIO 7
- Servo ground: external servo supply ground and Pico GND (common ground)
- Servo power: a separate supply at the voltage specified for your exact servo
- Encoder `CLK`: Pico GPIO 10
- Encoder `DT`: Pico GPIO 11
- Encoder `SW`: Pico GPIO 12
- Encoder `GND`: Pico GND
- Encoder `VCC`: Pico 3V3 (do not connect the encoder module to 5V)

The encoder changes the sweep range by 5 degrees per detent: clockwise
increases it and counterclockwise decreases it. Pressing the encoder toggles
the servo control signal; it does not switch off the servo's external power.

Do not power a high-torque 20 kg-cm servo from the Pico's 3V3 or VBUS pins. Use
a supply sized for the servo's stall current. The AliExpress page describes
multiple DS-series models and does not provide a dependable pulse-width or
voltage specification for the exact servo, so verify its label/manufacturer
specification before connecting power. The example uses a 500–2500 us pulse
window centered at 1500 us. These endpoints may exceed the safe range for your
servo; begin with a small sweep range and stop power if the servo binds or gets
hot.

## Build and flash

Install the Raspberry Pi Pico SDK and set `PICO_SDK_PATH` to its directory, then
build for a standard Pico:

```sh
export PICO_SDK_PATH=/home/wesley/pico-sdk
cmake -S . -B build -DPICO_BOARD=pico
cmake --build build
```

Flash `build/servo_sweep.uf2` by copying it to the Pico while it is in BOOTSEL
mode.

## USB serial commands

Open the Pico's USB serial/CDC port and send one character:

- `+` increases the sweep amplitude by 5 degrees, up to +/-60 degrees.
- `-` decreases it by 5 degrees, down to 0 degrees.
- `s` stops the sweep and holds the current position.
- `r` starts or resumes the sweep.
- `o` toggles the servo control signal.
- `?` or `h` prints all command syntax.

The range is changed immediately and is not saved across power cycles. The
pulse range is clamped to 500–2500 us.
