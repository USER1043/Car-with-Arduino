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
