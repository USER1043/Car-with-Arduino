# Car with Arduino

An Arduino Uno sketch for a four-wheel car with serial commands and an HC-SR04 ultrasonic sensor.

## Build

Open `CarWithArduino/CarWithArduino.ino` in the Arduino IDE, select **Arduino Uno** under **Tools > Board**, and click **Verify**. The sketch uses the Arduino AVR Boards core with no additional libraries.

With [Arduino CLI](https://docs.arduino.cc/arduino-cli/installation/), run the following from the repository root.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.6
arduino-cli compile --fqbn arduino:avr:uno CarWithArduino
```

## Wiring

The [wiring diagram](Circuit_Connection.png) shows an Uno, two L293D motor drivers and an HC-SR04. Wire the four motor-driver logic inputs and the sensor to these sketch pins.

| Uno pin | Signal |
| --- | --- |
| D2 | HC-SR04 TRIG |
| D3 | HC-SR04 ECHO |
| D10 | Right motor pair forward |
| D11 | Right motor pair reverse |
| D12 | Left motor pair forward |
| D13 | Left motor pair reverse |

Connect the grounds of the Uno, sensor, driver and motor supply. Power the motors through the drivers with a supply rated for them. Attach a Bluetooth serial module's TX to Uno RX (D0) and RX to Uno TX (D1), with a common ground. Follow the module's supply and logic voltage ratings and level-shift the Uno TX signal if needed. The same UART serves USB serial, so disconnect the Bluetooth UART wires when uploading or controlling the car from Serial Monitor.

## Commands

Send uppercase single-byte commands at **9600 baud**. The sketch echoes received bytes when the serial output buffer has room.

| Command | Action |
| --- | --- |
| `F`, `B` | Drive both motor pairs forward or in reverse |
| `L`, `R` | Drive one motor pair forward for a turn |
| `S` | Stop and cancel the active preset |
| `1`–`4` | Start a preset with one second per movement step |

For manual driving, send the direction about every 250 ms while held and send `S` on release. Manual motion stops 750 ms after the last accepted direction. A preset runs after a single command and stops at its final step. An accepted manual command or another preset takes over from the current route.

A reading at or below 50 cm or a missing echo stops forward motion and turns, and cancels presets. A target beyond sensor range can produce a missing echo, so forward motion needs a valid clear reading. When the front clears, send a fresh command to start again. Explicit `B` can back away under the same 750 ms command timeout. The sensor faces forward, so check the space behind the car first.

Range sampling runs about every 60 ms. Each echo wait is capped at 25 ms, so a range sample can add roughly 25 ms to handling a stop byte.

## Bench check

1. Raise the wheels clear of the bench and keep the motor supply switched off while uploading. Once the sketch is running, power the drivers and confirm the wheels stay still.
2. Put a flat target about 1 m in front of the sensor. Send `F`, `B`, `L` and `R` individually to check polarity and steering. A single manual command should time out. Start repeating a direction, then stop sending it and immediately send `S`. Confirm the wheels stop.
3. With the target at 1 m, send `1`, then `S` during a movement step. Confirm the route stops and stays stopped.
4. Start forward motion or a preset, then move the target inside 50 cm. Confirm the wheels stop. Move the target back to 1 m and confirm motion resumes only after a new command. Disconnect the sensor echo wire with power off and repeat the forward command to check the missing-echo case.

## Host checks

The host harness compiles the sketch with minimal Arduino API stubs and checks motor outputs for simulated commands, time and echo pulses. With a C++11 compiler, run these commands from the repository root in a POSIX shell.

```sh
build_dir=$(mktemp -d)
g++ -std=c++11 -Wall -Wextra -Werror -I tests tests/firmware_test.cpp \
    -o "$build_dir/firmware_test" && "$build_dir/firmware_test"
```
