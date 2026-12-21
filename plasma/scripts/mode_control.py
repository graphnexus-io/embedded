import linuxcnc
import sys


MODE_ARG_MAP = {
    'm':  linuxcnc.MODE_MANUAL,
    'a':  linuxcnc.MODE_AUTO,
    'd':  linuxcnc.MODE_MDI,
    
}

TASK_MODES = {
    linuxcnc.MODE_MANUAL: "Manual",
    linuxcnc.MODE_MDI: "MDI",
    linuxcnc.MODE_AUTO: "Auto"
}


def change_mode(m):
    c = linuxcnc.command()
    s = linuxcnc.stat()
    s.poll()
    
    print(f'Current mode: {TASK_MODES.get(s.task_mode , "UNKNOWN")}')
    print(f'Requested mode: {TASK_MODES.get(m , "UNKNOWN")}')
    
    if s.task_mode == m:
        return True
    
    c.mode(m)
    res  = c.wait_complete()
    if res == linuxcnc.RCS_ERROR or res == -1:
        print('Command execution failed', file=sys.stderr)
        return False

    s.poll()
    print(f'Confirmed mode: {TASK_MODES.get(s.task_mode , "UNKNOWN")}')
    if s.task_mode == m:
        return True
    return False


if __name__ == '__main__':
    argv = sys.argv[1:]
    if len(argv) != 1 or argv[0] not in MODE_ARG_MAP:
        print("usage: mode.py <a|m|d>")
        sys.exit(1)
    m = argv[0]
    change_mode(MODE_ARG_MAP[m])
