# Python GUI

Tkinter desktop controller for the STM32 stepper firmware. It connects to the
NUCLEO-G474RE ST-LINK virtual serial port at `115200` baud, sends `MOVE`
commands, and displays the firmware's `OK`, `DONE`, and `ERR` responses.

## Install

Python 3.9 or newer is recommended. Tkinter is included with standard Windows
Python installations but is commonly a separate Linux package.

Ubuntu/Debian:

```bash
sudo apt install python3 python3-venv python3-tk
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

Windows PowerShell:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

## Run

With the virtual environment active:

```bash
python main.py
```

Select the board's serial port, click **Connect**, enter the pulse count and
speed, choose a direction, and click **Send Move**. The firmware accepts
1–1,000,000 pulses and 1–300 RPM.

On Linux, add your user to the serial-port group if the port exists but cannot
be opened:

```bash
sudo usermod -a -G dialout "$USER"
```

Log out and back in after changing group membership. Also close STM32CubeIDE's
serial terminal or any other application that has the port open.
