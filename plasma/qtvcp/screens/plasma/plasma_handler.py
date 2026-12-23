import time
import linuxcnc
from qtvcp.core import (
    Status,
    Action,
)
from OpenGL.GL import glTranslatef
from PyQt5 import QtCore, QtWidgets
from qtvcp.widgets.gcode_graphics import GCodeGraphics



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

# in seconds
MDI_TIMEOUT = 5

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
        
        self.pending_mdi = None
        self.refresh_timer = None
        self.mdi_timed_out = False

    def initialized__(self):
        self.refresh_timer = QtCore.QTimer(self.w)
        self.refresh_timer.setInterval(100)
        self.refresh_timer.timeout.connect(self.check_mdi_completion)
        self.refresh_timer.start()
        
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
        self.w.btnFitTable.clicked.connect(self._fit_table)
        
        # MDI
        self.w.mdiLine.returnPressed.connect(self.submit_mdi)
        self.w.btnMdiExecute.clicked.connect(self.submit_mdi)
        self.w.btnAbortMdi.clicked.connect(self.abort_mdi_command)
        

        # Mode control
        self.w.btnManualMode.clicked.connect(lambda _: self.switch_task_mode(linuxcnc.MODE_MANUAL))
        self.w.btnAutoMode.clicked.connect(lambda _: self.switch_task_mode(linuxcnc.MODE_AUTO))
        self.w.btnMdiMode.clicked.connect(lambda _: self.switch_task_mode(linuxcnc.MODE_MDI))

        # interpreter state
        STATUS.connect("interp-run", lambda *_: print("Interpreter running"))
        STATUS.connect("interp-reading", lambda *_: print("Interpreter reading"))
        STATUS.connect("interp-waiting", lambda *_: print("Interpreter waiting"))
        STATUS.connect("interp-idle", self.show_interp_state)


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

        self._configure_graphics()
        self._connect_graphics_controls()

        # update current state
        STATUS.stat.poll()
        self.update_state()
        self.update_jog_rate(self.w.sldrJogRate.value())
        self.update_jog_distance(self.w.cbJogIncrement.currentIndex())


    def abort_mdi_command(self, *_):
        ACTION.ABORT()
        self.pending_mdi = None


    def check_mdi_completion(self):
        if self.pending_mdi is None:
            return

        serial, deadline = self.pending_mdi
        
        s = STATUS.stat
        s.poll()

        waiting = (
            serial != s.echo_serial_number or
            s.state == linuxcnc.RCS_EXEC or
            s.interp_state != linuxcnc.INTERP_IDLE
        )
        if waiting:
            if time.monotonic() >= deadline and not self.mdi_timed_out:
                self.mdi_timed_out = True
                print("MDI command timed out")
            return


        match s.state:
            case linuxcnc.RCS_ERROR:
                print('Fail to execute MDI command')
                self.pending_mdi = None
            case linuxcnc.RCS_DONE:
                print("MDI success")
                self.pending_mdi = None
 

    def show_interp_state(self, *_):
        s = STATUS.stat
        s.poll()

        print(f"Echo serial: {s.echo_serial_number}")
        print(f"State: {s.state}")
        print(f"Interpreter: {s.interp_state}")       


    def _stationary(self):
        s = STATUS.stat
        return (
            all(
                abs(j["velocity"]) < 1e-6 and not j["homing"]
                for j in s.joint[:2]
            ) and
            (s.interp_state == linuxcnc.INTERP_IDLE) and
            not s.paused and
            bool(s.inpos) and
            not s.queue and
            not self.jogging and
            (abs(s.current_vel) < 1e-6)
        )

    def switch_task_mode(self, mode):
        s = STATUS.stat
        s.poll()
        if s.task_state != linuxcnc.STATE_ON:
            print(f'Cannot request task state change while machine is off')
            return 
        
        if (
            (s.task_mode == mode) or 
            not self._stationary()
        ):
            print(f'Cannot request task state change')
            return
        
        print(f'Switch mode to requested: {TASK_MODES.get(mode, "UNKNOWN")}')
        match mode:
            case linuxcnc.MODE_MANUAL:
                ACTION.SET_MANUAL_MODE()
            case linuxcnc.MODE_MDI:
                ACTION.SET_MDI_MODE()
            case linuxcnc.MODE_AUTO:
                ACTION.SET_AUTO_MODE()
            case _:
                print(f"UNKNOWN task_mode requested: {mode}")
                


    def submit_mdi(self):
        mdiLine = self.w.mdiLine
        text = mdiLine.text().strip()
        if not text:
            return

        if self.pending_mdi is not None:
            return
        
        s = STATUS.stat
        s.poll()
        if s.task_state != linuxcnc.STATE_ON:
            print("MDI rejected: machine is off")
            return
        elif not all(s.homed[:2]):
            print("MDI rejected: not homed")
            return
        elif not self._stationary():
            print("MDI rejected: motion/jogging/homing is not completed")
            return

        result = ACTION.CALL_MDI(text)
        if result == -1:
            print("MDI rejected by QtVCP")
            return
        self.pending_mdi = (
            ACTION.cmd.serial,
            time.monotonic() + MDI_TIMEOUT,
        )
        self.mdi_timed_out = False


        mdiLine.clear()        
        print(f'MDI submitted: {text}')



    def _fit_table(self):
        g = self.w.gcodegraphics
        minimum, maximum = g.soft_limits()
        width = (maximum[0] - minimum[0])
        height = (maximum[1] - minimum[1])
        center_x = (maximum[0] + minimum[0]) / 2
        center_y = (maximum[1] + minimum[1]) / 2
        
        viewport_width = g.width()
        viewport_height = g.height()
        view_port_aspect_ratio = viewport_width/viewport_height
        physical_table_aspect_ration = width/height
        
        visible_width = max(width, height * view_port_aspect_ratio)
        visible_width *= 1.1
        half_width = visible_width / 2
        distance = half_width ** (1 / 0.55555)
        
        print(f'vp_ar: {view_port_aspect_ratio}')
        print(f'pt_ar: {physical_table_aspect_ration}')
        g.makeCurrent()
        g.set_view("z")
        g.reset()
        glTranslatef(-center_x, -center_y, 0)
        # g.set_eyepoint_from_extents(width, height)
        g.set_eyepoint(distance)
        
    def _connect_graphics_controls(self):
        for button, view in (
            (self.w.btnZoomIn, "zoom-in"),
            (self.w.btnZoomOut, "zoom-out"),
            (self.w.btnViewTop, "z"),
            (self.w.btnView3D, "p"),
            (self.w.btnClearPlot, "clear"),
        ):
            button.clicked.connect(lambda checked, v=view: ACTION.SET_GRAPHICS_VIEW(v))


    def _configure_graphics(self):
        # Keep OpenGL out of Designer. QtVCP has already scanned the UI for HAL widgets.
        placeholder = self.w.graphicsPlaceholder
        g = self.w.gcodegraphics = GCodeGraphics(placeholder.parentWidget())
        g.setObjectName("gcodegraphics")
        g.setMinimumSize(placeholder.minimumSize())
        self.w.mainGrid.replaceWidget(placeholder, g)
        placeholder.hide()
        placeholder.deleteLater()
        g._dro = True
        g._dtg = False
        g._overlay = True
        g.hal_init()
        g.set_view("z")
        g.use_relative = False
        g.use_commanded = False
        g.grid_size = 50 / 25.4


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
        homeBtn = self.w.btnHome
        for idx, lbl in enumerate([self.w.lblX, self.w.lblY]):
            lbl.setProperty("homed", bool(STATUS.stat.homed[idx]))
            lbl.style().unpolish(lbl)
            lbl.style().polish(lbl)
            lbl.update()

        if all(STATUS.stat.homed[:2]):
            homeBtn.setProperty("homed", True)
        else:
            homeBtn.setProperty("homed", False)
        homeBtn.style().unpolish(homeBtn)
        homeBtn.style().polish(homeBtn)
        homeBtn.update()
                     
        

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
        
        
        btnEstop = self.w.btnEstop
        btnPower = self.w.btnPower
        btnManualMode = self.w.btnManualMode
        btnAutoMode = self.w.btnAutoMode
        btnMdiMode = self.w.btnMdiMode
        
        match s.task_state:
            case linuxcnc.STATE_ESTOP:
                btnEstop.setProperty("estop_active", True)
                btnPower.setProperty("power_on", False)
            case linuxcnc.STATE_ESTOP_RESET:
                btnEstop.setProperty("estop_active", False)
                btnPower.setProperty("power_on", False)
            case linuxcnc.STATE_ON:
                btnEstop.setProperty("estop_active", False)
                btnPower.setProperty("power_on", True)
            case linuxcnc.STATE_OFF:
                btnEstop.setProperty("estop_active", False)
                btnPower.setProperty("power_on", False)
        
        
        for widget in (
            btnAutoMode,
            btnManualMode,
            btnMdiMode,
        ):
            widget.setProperty("task_mode_active", False)

        match s.task_mode:
            case linuxcnc.MODE_MANUAL:
                btnManualMode.setProperty("task_mode_active", True)
            case linuxcnc.MODE_AUTO:
                btnAutoMode.setProperty("task_mode_active", True)
            case linuxcnc.MODE_MDI:
                btnMdiMode.setProperty("task_mode_active", True) 
            case _:
                pass
        
        for w in (
            btnEstop,
            btnPower,
            btnAutoMode,
            btnManualMode,
            btnMdiMode,
        ):
            w.style().unpolish(w)        
            w.style().polish(w)        
            w.update()
        
        
    def update_position(self, widget, absolute, relative, dtg, joint):
        self.w.lblX.setText(f"X: {relative[0]:.3f} mm")
        self.w.lblY.setText(f"Y: {relative[1]:.3f} mm")



def get_handlers(halcomp, widgets, paths):
    return [HandlerClass(halcomp, widgets, paths)]

