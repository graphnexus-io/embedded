# Sorting exercise scaffold

Bare-metal TM4C123GH6PM project reserved for a sorting exercise. It currently
contains the Bluetooth command receiver baseline copied from project 5; no
sorting algorithm or sorting-specific input and output has been implemented
yet.

## Current hardware

The current baseline receives serial data through a Bluetooth module connected
to UART1. The TM4C123 uses 3.3 V GPIO logic; do not apply 5 V to PB0 or PB1.

| Bluetooth signal | LaunchPad pin | TM4C123 function |
| --- | --- | --- |
| TX | PB0 | U1RX |
| RX | PB1 | U1TX |
| Ground | GND | Common ground |

UART1 is configured for 38400 baud, 8 data bits, one stop bit, and no parity.
UART0 uses PA0/PA1 at 115200 baud for debug output. The current firmware also
uses the onboard RGB LED on PF1-PF3.

## Current commands

| Character | Action | UART1 response |
| --- | --- | --- |
| `0` | Select the red LED | `0` |
| `1` | Select the green LED | `1` |

These commands describe the copied baseline and can be replaced when the sort
input, algorithm, and result format are added.

## Toolchain

The project has no vendor SDK dependency. It requires:

- GNU Arm Embedded GCC
- GNU Make
- OpenOCD
- `gdb-multiarch` for command-line debugging

The linker script, startup code, interrupt vector table, register definitions,
UART drivers, and `printf()` retargeting are included.

## Build

```sh
make
```

The ELF, BIN, HEX, disassembly, and linker map are written to `build/`. The
copied Makefile currently retains the `variables-numbers-passing` output name.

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

## Current program sequence

At reset, the baseline initializes the RGB LED, UART0, UART1, SysTick, and the
FPU. It polls UART1 for commands, mirrors received bytes to UART0, and handles
the `0` and `1` LED commands described above.

The next project-specific step is to define the values to sort, add the sorting
routine, and report the ordered result. UART and SysTick timing currently
assume the TM4C123's default 16 MHz system clock.
