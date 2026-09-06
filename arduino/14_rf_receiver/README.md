# Arduino Mega nRF24L01+ receiver

This sketch receives the five-byte `HELLO` payload sent by the TM4C123
transmitter and prints it to the Serial Monitor.

## Required library

Install **RF24 by TMRh20** using the Arduino IDE Library Manager. `SPI.h` is
provided by the Arduino AVR core.

## Wiring

| Arduino Mega 2560 | nRF24 / HW-200 |
|---|---|
| 5V | VCC on the regulated adapter |
| GND | GND |
| 52 / SCK | SCK |
| 51 / MOSI | MOSI / MO |
| 50 / MISO | MISO / MI |
| 8 | CSN |
| 7 | CE |

The 5 V connection is only for the input of the HW-200/YL-105 regulator
adapter. Connect a bare nRF24L01+ module directly to regulated 3.3 V instead.

## Radio configuration

- Channel 40
- Address bytes `D2 F0 F0 F0 F0`
- Five-byte address width
- 2 Mbps RF data rate
- One-byte CRC
- Auto acknowledgement enabled
- Static five-byte payloads on receive pipe 0

## Upload and test

1. Open `sketch/sketch.ino` in the Arduino IDE.
2. Select **Arduino Mega or Mega 2560** and the correct serial port.
3. Install **RF24 by TMRh20** if it is not already installed.
4. Upload the sketch.
5. Open Serial Monitor at **115200 baud**.
6. Reset or run the TM4C transmitter.

Successful reception prints:

```text
Received: HELLO
HEX: 48 45 4C 4C 4F
```
