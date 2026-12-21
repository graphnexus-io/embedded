import time
import linuxcnc


MACHINE_STATES = {
    linuxcnc.STATE_ESTOP: "E-STOP",
    linuxcnc.STATE_ESTOP_RESET: "E-STOP Reset",
    linuxcnc.STATE_OFF: "OFF",
    linuxcnc.STATE_ON: "ON",
}

TASK_MODES = {
    linuxcnc.MODE_MANUAL: "Manual",
    linuxcnc.MODE_MDI: "MDI",
    linuxcnc.MODE_AUTO: "Auto"
}



def stats():
    s = linuxcnc.stat()
    try:
        while True:
            s.poll()
            _stat_str =f'''Machine state: {MACHINE_STATES.get(s.task_state, "UNKNOWN")}
Task mode: {TASK_MODES.get(s.task_mode, "UNKNOWN")}
Y position: {s.actual_position[1]:.3f} mm
X homed: {bool(s.homed[0])}
Y homed: {bool(s.homed[1])}
Velocity: {s.current_vel:.3f} mm/s
X commanded: {s.position[0]:.3f} mm
X actual: {s.actual_position[0]:.3f} mm
X work offset: {s.g5x_offset[0]:.3f} mm
X work: {s.actual_position[0] - s.g5x_offset[0]:.3f} mm
'''
            print(_stat_str)
            time.sleep(0.1)
            print("\033[H\033[J", end="")
    except KeyboardInterrupt:
        return


if __name__ == '__main__':
    stats()

