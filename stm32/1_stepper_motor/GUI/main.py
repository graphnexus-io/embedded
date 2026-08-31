import tkinter as tk
from tkinter import ttk, messagebox
import serial
import serial.tools.list_ports

BAUD_RATE = 115200
MIN_RPM = 1
MAX_RPM = 300
MAX_PULSES = 1_000_000


class StepperGui:
    def __init__(self, root):
        self.root = root
        self.root.title("STM32 Stepper Controller")

        self.ser = None
        self.receive_buffer = bytearray()

        self.port_var = tk.StringVar()
        self.pulses_var = tk.StringVar(value="800")
        self.direction_var = tk.StringVar(value="CW")
        self.speed_var = tk.StringVar(value="120")
        self.status_var = tk.StringVar(value="Disconnected")

        self.build_ui()
        self.refresh_ports()
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(50, self.poll_serial)

    def build_ui(self):
        frame = ttk.Frame(self.root, padding=16)
        frame.grid(row=0, column=0, sticky="nsew")

        ttk.Label(frame, text="Serial port:").grid(row=0, column=0, sticky="w")
        self.port_box = ttk.Combobox(frame, textvariable=self.port_var, width=20)
        self.port_box.grid(row=0, column=1, padx=8, pady=4)

        ttk.Button(frame, text="Refresh", command=self.refresh_ports).grid(
            row=0, column=2, padx=4
        )

        ttk.Button(frame, text="Connect", command=self.connect).grid(
            row=0, column=3, padx=4
        )

        ttk.Label(frame, text="Pulses:").grid(row=1, column=0, sticky="w")
        ttk.Entry(frame, textvariable=self.pulses_var, width=20).grid(
            row=1, column=1, padx=8, pady=4
        )

        ttk.Label(frame, text="Direction:").grid(row=2, column=0, sticky="w")
        direction_box = ttk.Combobox(
            frame,
            textvariable=self.direction_var,
            values=["CW", "CCW"],
            width=17,
            state="readonly",
        )
        direction_box.grid(row=2, column=1, padx=8, pady=4)

        ttk.Label(frame, text="Speed RPM:").grid(row=3, column=0, sticky="w")
        ttk.Entry(frame, textvariable=self.speed_var, width=20).grid(
            row=3, column=1, padx=8, pady=4
        )

        self.move_button = ttk.Button(frame, text="Send Move", command=self.send_move)
        self.move_button.grid(
            row=4, column=0, columnspan=4, sticky="ew", pady=10
        )

        ttk.Label(frame, textvariable=self.status_var).grid(
            row=5, column=0, columnspan=4, sticky="w", pady=4
        )

        self.output = tk.Text(frame, width=60, height=12)
        self.output.grid(row=6, column=0, columnspan=4, pady=8)

    def refresh_ports(self):
        ports = [p.device for p in serial.tools.list_ports.comports()]
        self.port_box["values"] = ports

        if "/dev/ttyACM0" in ports:
            self.port_var.set("/dev/ttyACM0")
        elif ports:
            self.port_var.set(ports[0])

    def connect(self):
        port = self.port_var.get()

        if not port:
            messagebox.showerror("Error", "Select serial port first")
            return

        try:
            if self.ser and self.ser.is_open:
                self.ser.close()

            self.ser = serial.Serial(port, BAUD_RATE, timeout=0)
            self.ser.reset_input_buffer()
            self.receive_buffer.clear()
            self.move_button.state(["!disabled"])
            self.status_var.set(f"Connected to {port}")
            self.log(f"Connected to {port}")

        except serial.SerialException as e:
            messagebox.showerror("Serial error", str(e))
            self.status_var.set("Connection failed")

    def send_move(self):
        if not self.ser or not self.ser.is_open:
            messagebox.showerror("Error", "Serial port is not connected")
            return

        try:
            pulses = int(self.pulses_var.get())
            if not 1 <= pulses <= MAX_PULSES:
                raise ValueError
        except ValueError:
            messagebox.showerror(
                "Error", f"Pulses must be an integer from 1 to {MAX_PULSES}"
            )
            return

        try:
            rpm = int(self.speed_var.get())
            if not MIN_RPM <= rpm <= MAX_RPM:
                raise ValueError
        except ValueError:
            messagebox.showerror(
                "Error", f"Speed must be an integer from {MIN_RPM} to {MAX_RPM} RPM"
            )
            return

        direction = self.direction_var.get()

        command = f"MOVE {pulses} {direction} {rpm}\n"

        try:
            self.ser.write(command.encode("ascii"))
            self.log(f"> {command.strip()}")
            self.move_button.state(["disabled"])
            self.status_var.set("Move requested")

        except serial.SerialException as e:
            messagebox.showerror("Serial error", str(e))
            self.disconnect()

    def poll_serial(self):
        try:
            if self.ser and self.ser.is_open:
                waiting = self.ser.in_waiting
                if waiting:
                    self.receive_buffer.extend(self.ser.read(waiting))

                while b"\n" in self.receive_buffer:
                    raw_response, _, remainder = self.receive_buffer.partition(b"\n")
                    self.receive_buffer = bytearray(remainder)
                    response = raw_response.decode("ascii", errors="replace").strip()
                    if response:
                        self.log(f"< {response}")
                        if response.startswith("DONE") or response.startswith("ERR"):
                            self.move_button.state(["!disabled"])
                            self.status_var.set(response)
        except serial.SerialException as e:
            self.log(f"Serial connection lost: {e}")
            self.disconnect()
        finally:
            self.root.after(50, self.poll_serial)

    def disconnect(self):
        if self.ser and self.ser.is_open:
            self.ser.close()
        self.ser = None
        self.move_button.state(["!disabled"])
        self.status_var.set("Disconnected")

    def close(self):
        self.disconnect()
        self.root.destroy()

    def log(self, text):
        self.output.insert(tk.END, text + "\n")
        self.output.see(tk.END)


if __name__ == "__main__":
    root = tk.Tk()
    app = StepperGui(root)
    root.mainloop()
