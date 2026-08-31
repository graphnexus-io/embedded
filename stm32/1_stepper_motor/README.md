# STM32 Stepper Motor Controller

Timer-driven stepper motor controller for the ST NUCLEO-G474RE. The firmware
generates step pulses in hardware with TIM2, accepts motion commands through
the board's ST-LINK virtual serial port, and reports when each move finishes.
A Python Tkinter GUI is included for sending commands and viewing responses.

## Features

- Non-blocking PWM step generation using TIM2 channel 1.
- Configurable pulse count, direction, and speed for each move.
- Newline-terminated ASCII protocol over LPUART1 at `115200` baud.
- Input validation for pulse count, direction, RPM, and busy state.
- Desktop GUI for serial-port selection and motion control.

## Hardware

- ST NUCLEO-G474RE development board.
- Step/direction motor driver compatible with the motor, such as a DM542-style
  driver.
- Stepper motor and a correctly sized external motor power supply.
- A level shifter or line driver when required by the stepper driver's input
  voltage/current specifications.

Firmware pin assignments:

| Signal | STM32 pin | Configuration |
| --- | --- | --- |
| STEP/PULSE | PA0 | TIM2 channel 1 PWM output |
| DIR | PA4 | Push-pull GPIO output |
| Serial TX | PA2 | LPUART1 TX to ST-LINK VCP |
| Serial RX | PA3 | LPUART1 RX from ST-LINK VCP |

The firmware does not control a driver `ENABLE` input. Wire that input for the
required enabled state or add a dedicated output before use. Connect the
controller and driver signal grounds, and verify the driver's logic interface
before applying motor power. STM32 GPIO uses 3.3 V logic and must not be
connected directly to an incompatible input.

## Firmware

The STM32Cube project is in [`firmware/`](firmware/). It targets an
STM32G474RET6 at 170 MHz and was generated with STM32CubeG4 firmware package
`1.6.3`. The important application sources are under `firmware/Core/Src` and
`firmware/Core/Inc`; HAL and CMSIS sources are vendored so the repository is
self-contained.

The motor is configured for `800` input pulses per revolution in `App.cpp`.
This value must match the driver's microstep setting. Requested speed is
limited to 1–300 RPM and moves to 1–1,000,000 pulses.

### Main motor-control source files

| File | Responsibility |
| --- | --- |
| [`Core/Src/main.c`](firmware/Core/Src/main.c) | Initializes the 170 MHz system clock, PA4 direction output, TIM2 PWM, and LPUART1. Its PWM callback passes each completed step pulse into the application layer. |
| [`Core/Src/App.cpp`](firmware/Core/Src/App.cpp) | Owns the `Motor` instance, receives and validates serial commands, applies the requested RPM and direction, starts moves, rejects commands while busy, and sends `OK`, `DONE`, or `ERR` responses. Change `DEFAULT_PULSES_PER_REVOLUTION` here to match the driver. |
| [`Core/Inc/Stepper.hpp`](firmware/Core/Inc/Stepper.hpp) | Declares the `Motor` interface and the pulse-count, speed, busy, and completion state used by the controller. |
| [`Core/Src/Stepper.cpp`](firmware/Core/Src/Stepper.cpp) | Implements the motor behavior. It converts RPM into a TIM2 frequency, sets PA4 for direction, starts PWM on TIM2 channel 1, counts pulse interrupts, and stops PWM at the requested pulse count. |
| [`Core/Src/stm32g4xx_it.c`](firmware/Core/Src/stm32g4xx_it.c) | Handles the TIM2 interrupt and dispatches it to the STM32 HAL, which ultimately invokes the motor pulse callback in `main.c`. |
| [`Core/Inc/main.h`](firmware/Core/Inc/main.h) | Contains generated pin definitions, including `DIR` on PA4. The STEP output is configured as TIM2 channel 1 on PA0. |

Motor commands flow through the firmware as follows:

1. The GUI or a serial terminal sends `MOVE <pulses> <direction> <rpm>`.
2. `App_Loop()` in `App.cpp` reads the line and validates its four fields.
3. `Motor::setSpeed()` calculates the pulse frequency using
   `frequency = rpm × pulses_per_revolution / 60`.
4. `Motor::step()` sets the direction pin and starts TIM2 PWM on PA0.
5. Each PWM pulse causes a TIM2 interrupt. `Motor::onTimerPeriodElapsed()`
   counts those interrupts and stops TIM2 when the target is reached.
6. `App_Loop()` observes the completion flag and sends `DONE` over serial.

The PWM timer uses a 1 MHz tick. Pulse generation and counting happen in
hardware and interrupts, so the main loop remains available for serial input
while the motor is moving.

### Build with STM32CubeIDE

1. Install STM32CubeIDE with STM32G4 support.
2. Open `firmware/stepper_motor.ioc` and create/import the project when
   prompted.
3. Confirm the NUCLEO-G474RE target and generate code if needed.
4. Build and flash the Debug configuration with the onboard ST-LINK.

Build directories and machine-specific Eclipse metadata are intentionally
excluded from Git.

### Build from the command line

Install GNU Make and the Arm GNU toolchain, including both
`arm-none-eabi-gcc` and `arm-none-eabi-g++`, then run:

```bash
cd embedded/stm32/1_stepper_motor/firmware
make
```

The ELF, Intel HEX, and raw binary files are written to `firmware/build/`.
Run `make clean` to remove them.

## How to use

1. With all power disconnected, wire PA0 to the driver's STEP/PULSE input and
   PA4 to its DIR input. Connect signal ground and put the driver's ENABLE
   input into its required enabled state.
2. Configure the driver's current limit and microstep switches for the motor.
   If the resulting setting is not 800 pulses per revolution, update
   `DEFAULT_PULSES_PER_REVOLUTION` in `firmware/Core/Src/App.cpp`.
3. Build and flash the firmware using STM32CubeIDE or the command-line process
   above, then reset the NUCLEO board.
4. Connect the motor power supply only after checking the signal wiring and
   driver configuration.
5. Start the Python GUI from `GUI/`, select the ST-LINK virtual serial port,
   and click **Connect**.
6. Enter a pulse count and an RPM from 1 to 300, select `CW` or `CCW`, and click
   **Send Move**. Wait for the `DONE` response before sending another move.

At the default 800 pulses per revolution, `800` pulses requests one motor
revolution, `400` requests half a revolution, and `1600` requests two. The
actual shaft direction depends on the motor wiring and driver; in the current
firmware `CW` drives PA4 low and `CCW` drives PA4 high.

To control the board without the GUI, open a `115200 8N1` serial terminal with
newline/LF line endings. If `pyserial` is installed, Linux users can run:

```bash
python -m serial.tools.miniterm /dev/ttyACM0 115200 --eol LF
```

Replace `/dev/ttyACM0` with the detected device or use the corresponding COM
port on Windows, then enter a command such as `MOVE 800 CW 60`.

## Serial protocol

Commands are ASCII text terminated by `\n`:

```text
MOVE <pulses> <CW|CCW> <rpm>
```

Example:

```text
> MOVE 800 CW 60
< OK MOVE pulses=800 dir=CW rpm=60
< DONE pulses=800
```

The controller replies with `ERR ...` for malformed, out-of-range, or busy
requests. Motion uses a fixed speed without acceleration, so start with a low
RPM and verify mechanics before increasing it.

## Python GUI

See the [GUI README](GUI/) for installation and usage. The GUI sends the same
serial command shown above and remains responsive while a move is running.

## Troubleshooting

- No serial device: use a data-capable USB cable and check that the ST-LINK VCP
  driver is installed.
- Port opens but there is no response: reset the board, confirm `115200 8N1`,
  and close other programs using the port.
- Motor does not move: verify the STEP/DIR pins, common signal ground, driver
  enable state, current limit, motor supply, and required input voltage.
- Wrong distance: set `DEFAULT_PULSES_PER_REVOLUTION` to the driver's pulses per
  revolution and rebuild.
- Wrong direction: swap the motor direction mapping in `App.cpp` or reverse one
  motor winding pair while power is off.
- Motor stalls: reduce RPM; this demonstration does not implement an
  acceleration ramp.
