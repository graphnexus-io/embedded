# Bluetooth command receiver

Bare-metal command receiver for the Texas Instruments EK-TM4C123GXL
LaunchPad. It receives single-character commands from a serial Bluetooth
module through UART1, controls the onboard RGB LED, echoes recognized commands
back to the module, and mirrors all received bytes to the UART0 debug console.

## Connections

The TM4C123 uses 3.3 V GPIO logic. Do not apply 5 V to PB0 or PB1, and verify
the supply and signal requirements of the particular Bluetooth module.

| Bluetooth signal | LaunchPad pin | TM4C123 function |
| --- | --- | --- |
| TX | PB0 | U1RX |
| RX | PB1 | U1TX |
| Ground | GND | Common ground |

UART1 is configured for 38400 baud, 8 data bits, one stop bit, and no parity.
UART0 uses PA0/PA1 at 115200 baud and is normally available through the
LaunchPad's debug USB connection.

The firmware uses the onboard RGB LED on PF1-PF3, so no external LED wiring is
required.

## Commands

| Character | Action | UART1 response |
| --- | --- | --- |
| `0` | Select the red LED | `0` |
| `1` | Select the green LED | `1` |

Other characters are shown on UART0 but do not change the LED or produce a
UART1 response.

## Toolchain

The project has no vendor SDK dependency. It requires:

- GNU Arm Embedded GCC
- GNU Make
- OpenOCD
- `gdb-multiarch` for command-line debugging

The linker script, startup code, interrupt vector table, peripheral register
definitions, UART drivers, and `printf()` retargeting are included.

## Build

```sh
make
```

The ELF, BIN, HEX, disassembly, and linker map are written to `build/`. The
current Makefile retains the `variables-numbers-passing` output name.

## Flash

Connect the LaunchPad's debug USB port and run:

```sh
make flash
```

The Makefile uses OpenOCD's `board/ti_ek-tm4c123gxl.cfg` configuration and
programs `build/variables-numbers-passing.elf` through the onboard ICDI
debugger.

## Debug

Start OpenOCD in one terminal:

```sh
make openocd
```

Start GDB in a second terminal:

```sh
make debug
```

Then connect from GDB:

```text
target extended-remote :3333
monitor reset halt
load
break main
continue
```

## Program sequence

At reset, the firmware enables the FPU and initializes the RGB LED, UART0,
UART1, and SysTick. It prints an initialization message to UART0 and then polls
UART1 without blocking. Every received byte is copied to UART0. Commands `0`
and `1` select the red and green LEDs respectively and are acknowledged through
UART1.

The UART divisors assume the TM4C123's default 16 MHz system clock.
