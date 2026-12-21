import linuxcnc
from qtvcp.core import (
    Status,
    Action,
)
from PyQt5 import QtCore, QtWidgets



STATUS = Status()
ACTION = Action()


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

JOG_INCREMENTS = (0.0, 10.0, 1.0, 0.1, 0.01)
DEFAULT_JOG_INC_IDX = 2
CONTINUOUS_JOG_IDX = 0

class HandlerClass:
    def __init__(self, halcomp, widgets, paths):
        self.h = halcomp
        self.w = widgets
        self.paths = paths
        
        # mm/sec this value should be converted from mm/min to mm/s
        # see update_jog_rate
        self.jog_rate = 0.0 
        self.jog_distance_idx = DEFAULT_JOG_INC_IDX
        self.jogging = set()


    def initialized__(self):
        # initial values
        self.w.lblMachineState.setText("Machine State: UNKNOWN")
        self.w.lblTaskMode.setText("Task Mode: UNKNOWN")
        
        # buttons handlers
        self.w.btnEstop.clicked.connect(self.toggle_estop)
        self.w.btnPower.clicked.connect(self.toggle_power)
        self.w.btnHome.clicked.connect(self.home)

        for w, j, d in (
            (self.w.btnJogXPlus, 0, 1),
            (self.w.btnJogXMinus, 0, -1),
            (self.w.btnJogYPlus, 1, 1),
            (self.w.btnJogYMinus, 1, -1),
        ):
            w.pressed.connect(
                lambda j=j, d=d: self._jog(j, d, True)
            )
            w.released.connect(
                lambda j=j, d=d: self._jog(j, d, False)
            )

        self.w.sldrJogRate.valueChanged.connect(self.update_jog_rate)
        self.w.cbJogIncrement.currentIndexChanged.connect(self.update_jog_distance)

        # state and position handlers
        STATUS.connect("current-position", self.update_position)
        for event in (
            "state-on",
            "state-off",
            "state-estop",
            "state-estop-reset",
            "mode-manual",
            "mode-auto",
            "mode-mdi",
        ):
            STATUS.connect(event, self.update_state)
        for event in (
            "homed",
            "unhomed",
        ):
            STATUS.connect(event, self.update_homing)
        for event in (
            "state-off",
            "state-estop",  
        ):
            STATUS.connect(event, self._stop_all_jogs)
        QtWidgets.QApplication.instance().applicationStateChanged.connect(
            self._application_state_changed
        )
        

        # update current state
        STATUS.stat.poll()
        self.update_state()
        self.update_jog_rate(self.w.sldrJogRate.value())
        self.update_jog_distance(self.w.cbJogIncrement.currentIndex())
    
    
    def _stop_all_jogs(self, *_):
        for j in tuple(self.jogging):
            print(f"STOP joint={j}")
            try:
                ACTION.STOP_JOG(j)
            # TODO: such errors should be logged
            except Exception:
                pass

        self.jogging.clear()
        

    def _application_state_changed(self, state):
        if state != QtCore.Qt.ApplicationActive:
            self._stop_all_jogs()

    def closing_cleanup__(self):
        self._stop_all_jogs()          


    def update_jog_distance(self, idx):
        self.jog_distance_idx = idx


    def update_jog_rate(self, value):
        self.w.lblJogRate.setText(f"{value} mm/min")
        # convert mm/min to mm/s
        self.jog_rate = value / 60.0


    def _jog(self, j, d, pressed):
        print(f'Jogging j={j}, d={d}, pressed={pressed}, jogging={self.jogging}')
        if pressed is False:
            if j in self.jogging:
                ACTION.STOP_JOG(j)
                self.jogging.discard(j)
            return
        
        
        STATUS.stat.poll()
        if (
            (STATUS.stat.task_state != linuxcnc.STATE_ON) or
            (STATUS.stat.task_mode != linuxcnc.MODE_MANUAL) or
            (STATUS.stat.interp_state != linuxcnc.INTERP_IDLE) or
            (not all(STATUS.stat.homed[:2]))
        ):
            return
        
        if self.jog_distance_idx == CONTINUOUS_JOG_IDX:
            self.jogging.add(j)
        
        ACTION.JOG(j, d, self.jog_rate, JOG_INCREMENTS[self.jog_distance_idx])

    def update_homing(self, *_):
        STATUS.stat.poll()
        for idx, lbl in enumerate([self.w.lblX, self.w.lblY]):
            lbl.setProperty("homed", bool(STATUS.stat.homed[idx]))
            lbl.style().unpolish(lbl)
            lbl.style().polish(lbl)
            lbl.update()


    def toggle_estop(self):
        STATUS.stat.poll()
        ACTION.SET_ESTOP_STATE(
            STATUS.stat.task_state != linuxcnc.STATE_ESTOP,
        )
    
    
    def toggle_power(self):
        STATUS.stat.poll()
        if STATUS.stat.task_state == linuxcnc.STATE_ESTOP:
            return 
        ACTION.SET_MACHINE_STATE(
            STATUS.stat.task_state != linuxcnc.STATE_ON
        )
    
    
    def home(self):
        STATUS.stat.poll()
        if STATUS.stat.task_state != linuxcnc.STATE_ON:
            print('INFO: power on machine to be able to home axis')
            return
        if STATUS.stat.interp_state == linuxcnc.INTERP_IDLE:
            ACTION.SET_MACHINE_HOMING(-1)
        else:
            print('INFO: interpreter is not idle')
            

    def update_state(self, *_):
        s = STATUS.stat
        self.w.lblMachineState.setText(f"Machine State: {MACHINE_STATES.get(s.task_state, 'UNKNOWN')}")
        self.w.lblTaskMode.setText(f"Task Mode: {TASK_MODES.get(s.task_mode, 'UNKNOWN')}")

    def update_position(self, widget, absolute, relative, dtg, joint):
        self.w.lblX.setText(f"X: {relative[0]:.3f} mm")
        self.w.lblY.setText(f"Y: {relative[1]:.3f} mm")



def get_handlers(halcomp, widgets, paths):
    return [HandlerClass(halcomp, widgets, paths)]

