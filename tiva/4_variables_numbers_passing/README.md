# Variables and numbers across C and assembly

Bare-metal TM4C123GH6PM exercise demonstrating function calls and numeric data
shared between C and Arm Thumb assembly. The program enables the Cortex-M4F
floating-point unit, calls an assembly summation routine, prints integer and
floating-point results through UART0, and cycles the onboard RGB LED.

## Hardware

No external circuit is required. The program uses these LaunchPad resources:

| Resource | LaunchPad pin | Purpose |
| --- | --- | --- |
| UART0 RX | PA0 | Serial input support |
| UART0 TX | PA1 | Serial output at 115200 baud |
| Red LED | PF1 | RGB status cycle |
| Blue LED | PF2 | RGB status cycle |
| Green LED | PF3 | RGB status cycle |

UART0 is normally exposed as a serial port through the LaunchPad's debug USB
connection.

## Toolchain

The project has no vendor SDK dependency. It requires:

- GNU Arm Embedded GCC with hard-float Cortex-M4F support
- GNU Make
- OpenOCD
- `gdb-multiarch` for command-line debugging

The project includes its linker script, startup code, interrupt vector table,
register definitions, assembly exercises, and a minimal `_write()` system call
that routes `printf()` output to UART0.

## Build

```sh
make
```

The ELF, BIN, HEX, disassembly, and linker map are written to `build/` using
the `variables-numbers-passing` target name.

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

At reset, `enable_fpu()` enables CP10 and CP11, and `local_sum()` uses a stack
frame in assembly to add the integers from 1000 down to 1. The firmware prints
that sum and a floating-point circle-area calculation through UART0.

It then repeatedly selects the red, blue, and green onboard LEDs for 500 ms
each while printing `R`, `B`, and `G`. SysTick timing and UART divisors assume
the default 16 MHz system clock.

`src/asm/exercise.s` also contains additional examples of integer arguments,
floating-point arguments and return values, register use, loops, read-only
data, and BSS storage. Linker garbage collection removes unused examples from
the final image.
