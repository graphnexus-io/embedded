# Two-way nRF24L01+ radio terminal

Bare-metal two-way text terminal for two Texas Instruments EK-TM4C123GXL
LaunchPads fitted with nRF24L01+ radio modules. Text entered through UART0 is
split into fixed-size radio frames, transmitted to the second board, rebuilt,
and printed on its serial terminal.

## Connections

The TM4C123 and nRF24L01+ use 3.3 V logic. Do not connect the radio module to
5 V or apply 5 V to a LaunchPad GPIO pin.

| nRF24L01+ signal | LaunchPad pin | TM4C123 function |
| --- | --- | --- |
| SCK | PA2 | SSI0 clock |
| MISO | PA4 | SSI0 receive |
| MOSI | PA5 | SSI0 transmit |
| CSN | PB0 | GPIO output |
| CE | PB1 | GPIO output |
| VCC | 3V3 | 3.3 V supply |
| GND | GND | Ground |

The radio's IRQ pin is not used; firmware polls the status and FIFO registers.
Place a decoupling capacitor close to the radio module because transmit current
steps can disturb weak 3.3 V supplies.

UART0 uses PA0/PA1 at 115200 baud and is normally available through the
LaunchPad's debug USB connection. PF1 is also configured as a GPIO output but
is not part of the terminal protocol.

## Toolchain

The project has no vendor SDK dependency. It requires:

- GNU Arm Embedded GCC
- GNU Make
- OpenOCD
- `gdb-multiarch` for command-line debugging

The linker script, startup code, interrupt vector table, peripheral register
definitions, SSI driver, and radio protocol code are included in the project.

## Build

```sh
make
```

The ELF, BIN, HEX, disassembly, and linker map are written to `build/`. The
current Makefile names the output image `binary-led`.

## Flash

Connect the LaunchPad's debug USB port and run:

```sh
make flash
```

The Makefile uses OpenOCD's `board/ti_ek-tm4c123gxl.cfg` configuration and
programs `build/binary-led.elf` through the onboard ICDI debugger. Flash the
same firmware onto two identically wired boards to form a radio link.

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

At reset, the firmware initializes UART0, SysTick, SSI0, and the radio. Both
radios use channel 40, a 2 Mbps data rate, automatic acknowledgement on pipe 0,
and the same five-byte address.

Type up to 100 characters in a serial terminal and press Enter. The message is
divided into 32-byte frames containing a four-byte header and up to 28 data
bytes. The receiving board validates the frame order, reconstructs the text,
and prints it as `Received: ...`. Backspace editing is supported before a
message is sent.

SysTick timing assumes the TM4C123's default 16 MHz system clock.
