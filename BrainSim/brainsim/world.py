"""The simulated robot and field: motor physics, drivetrain, sensors, inputs.

Units inside this file: mm, degrees, seconds, RPM. Field origin is the centre of
a 12 ft (3657.6 mm) field, +y points away from the driver station, heading 0
faces +y and heading grows clockwise (same as the VEX inertial sensor).
"""

import math
import random

FIELD_MM = 3657.6
HALF_FIELD = FIELD_MM / 2

CARTRIDGE_RPM = {8: 600.0, 6: 600.0, 18: 200.0, 36: 100.0}
CARTRIDGE_STALL_NM = {600.0: 0.35, 200.0: 1.05, 100.0: 2.1}

COLOR_RGB = {
    "none": 0x000000, "black": 0x000000, "white": 0xFFFFFF, "red": 0xFF0000,
    "green": 0x00FF00, "blue": 0x0000FF, "yellow": 0xFFFF00, "orange": 0xFFA500,
    "purple": 0x800080, "cyan": 0x00FFFF,
}
COLOR_HUE = {"red": 0, "orange": 30, "yellow": 60, "green": 120, "cyan": 180,
             "blue": 240, "purple": 280, "white": 0, "black": 0, "none": 0}


# --------------------------------------------------------------------------- motors
class MotorDevice:
    """One V5 Smart Motor on a port. Physical shaft state; PROS-style commands."""

    I_STALL = 4.0          # A the motor would pull at stall with no limit
    I_LIMIT_MAX = 2.5      # A, V5 maximum
    AMBIENT_C = 25.0

    def __init__(self, port, gear=18, tau=0.06):
        self.port = port
        self.set_gear(gear)
        self.tau = tau                 # mechanical time constant, s (bigger = heavier load)
        self.reversed = False          # device-level reversal (PROS negative port)
        self.pos = 0.0                 # physical shaft degrees
        self.vel = 0.0                 # physical shaft RPM
        self.zero = 0.0                # physical position that reads as 0
        self.mode = "brake"            # voltage | velocity | position | brake
        self.cmd = 0.0                 # volts / rpm / degrees, physical sign
        self.max_rpm = self.free_rpm
        self.brake_mode = 0            # 0 coast, 1 brake, 2 hold
        self.hold_pos = 0.0
        self.i_limit = self.I_LIMIT_MAX
        self.current = 0.0
        self.voltage = 0.0
        self.temp_c = self.AMBIENT_C
        self.temp_override = None
        self.installed = True
        self.coupled = False           # True for drivetrain motors (the side sets vel)
        self.travel = None             # (min, max) physical shaft degrees: a hard stop
        self.last_cmd_name = "stopped"

    def set_gear(self, gear):
        self.gear = gear
        self.free_rpm = CARTRIDGE_RPM.get(int(gear), 200.0)

    # sign helpers: logical (what the program sees) <-> physical shaft
    @property
    def sign(self):
        return -1.0 if self.reversed else 1.0

    def logical_pos(self):
        return (self.pos - self.zero) * self.sign

    def logical_vel(self):
        return self.vel * self.sign

    def set_logical_pos(self, value):
        self.zero = self.pos - value * self.sign

    # PROS-like commands (logical units)
    def move_voltage(self, volts):
        self.mode, self.cmd = "voltage", max(-12.0, min(12.0, volts)) * self.sign
        self.last_cmd_name = "%.1f V" % volts

    def move_velocity(self, rpm):
        self.mode, self.cmd = "velocity", rpm * self.sign
        self.last_cmd_name = "%.0f rpm" % rpm

    def move_absolute(self, target_deg, rpm):
        self.mode = "position"
        self.cmd = self.zero + target_deg * self.sign
        self.max_rpm = abs(rpm) if rpm else self.free_rpm
        self.last_cmd_name = "to %.0f deg" % target_deg

    def move_relative(self, delta_deg, rpm):
        self.move_absolute(self.logical_pos() + delta_deg, rpm)

    def brake(self, mode=None):
        if mode is not None:
            self.brake_mode = mode
        self.mode = "brake"
        self.hold_pos = self.pos
        self.last_cmd_name = ("coast", "brake", "hold")[self.brake_mode] if self.brake_mode in (0, 1, 2) else "stop"

    # physics
    def commanded_volts(self):
        if self.mode == "voltage":
            return self.cmd
        if self.mode == "velocity":
            return self._velocity_loop(self.cmd)
        if self.mode == "position":
            return self._position_loop(self.cmd, self.max_rpm)
        if self.brake_mode == 2:
            return self._position_loop(self.hold_pos, self.free_rpm)
        return None   # coast / brake handled separately

    def _velocity_loop(self, target):
        target = max(-self.free_rpm, min(self.free_rpm, target))
        v = 12.0 * target / self.free_rpm + 3.0 * 12.0 * (target - self.vel) / self.free_rpm
        return max(-12.0, min(12.0, v))

    def _position_loop(self, target, max_rpm):
        err = target - self.pos
        # slow down near the target like the motor's internal profile does
        want = max(-max_rpm, min(max_rpm, err * 4.0))
        if abs(err) < 0.5:
            want = 0.0
        return self._velocity_loop(want)

    def effort(self, dt):
        """Normalised drive effort in [-1, 1] after the current limit; updates electrical state."""
        v = self.commanded_volts()
        if v is None:
            self.voltage = 0.0
            self.current = 0.0
            return None
        self.voltage = v
        i = self.I_STALL * (v / 12.0 - self.vel / self.free_rpm)
        i = max(-self.i_limit, min(self.i_limit, i))
        self.current = i
        return i / self.I_STALL

    def integrate(self, dt, effort, tau):
        if effort is None:
            k = 4.0 if self.brake_mode == 1 else 0.25     # brake shorts the windings, coast freewheels
            self.vel += (0.0 - self.vel) * min(1.0, dt * k / tau)
        else:
            self.vel += self.free_rpm * effort / tau * dt
        if abs(self.vel) < 1e-3:
            self.vel = 0.0
        self.pos += self.vel * 6.0 * dt
        if self.travel:
            lo, hi = self.travel
            if self.pos < lo or self.pos > hi:
                self.pos = max(lo, min(hi, self.pos))
                self.vel = 0.0          # against the hard stop: stalled

    def heat(self, dt):
        if self.temp_override is not None:
            self.temp_c = self.temp_override
            return
        self.temp_c += dt * (self.current ** 2 * 0.04 - (self.temp_c - self.AMBIENT_C) / 200.0)

    def step(self, dt):
        e = self.effort(dt)
        self.integrate(dt, e, self.tau)
        self.heat(dt)

    # read-outs (logical)
    def torque_nm(self):
        stall = CARTRIDGE_STALL_NM.get(self.free_rpm, 1.05)
        return abs(self.current) / self.I_LIMIT_MAX * stall

    def power_w(self):
        return self.torque_nm() * abs(self.vel) * 2 * math.pi / 60.0

    def efficiency(self):
        elec = abs(self.voltage * self.current)
        return 0.0 if elec < 1e-6 else max(0.0, min(100.0, self.power_w() / elec * 100.0))


# --------------------------------------------------------------------------- other devices
class RotationDevice:
    def __init__(self, port):
        self.port = port
        self.raw = 0.0           # degrees, physical
        self.offset = 0.0
        self.reversed = False
        self.rpm = 0.0
        self.tracking = None     # dict from robot config, or None (reads 0)
        self.installed = True

    def position(self):
        s = -1.0 if self.reversed else 1.0
        return (self.raw - self.offset) * s

    def set_position(self, value):
        s = -1.0 if self.reversed else 1.0
        self.offset = self.raw - value * s


class InertialDevice:
    def __init__(self, port):
        self.port = port
        self.calibrating_until = -1.0
        self.heading_offset = 0.0
        self.rotation_offset = 0.0
        self.accel = [0.0, 0.0, 1.0]
        self.gyro = [0.0, 0.0, 0.0]
        self.installed = True


class DistanceDevice:
    def __init__(self, port):
        self.port = port
        self.override = None     # mm, or None to raycast
        self.mount = {"x": 0.0, "y": 0.0, "angle": 0.0}
        self.last = 9999.0
        self.velocity = 0.0
        self.installed = True


class OpticalDevice:
    def __init__(self, port):
        self.port = port
        self.color = "none"
        self.proximity = 0       # 0..255-ish, bigger = closer
        self.light_on = False
        self.light_power = 0
        self.installed = True


class GpsDevice:
    def __init__(self, port):
        self.port = port
        self.origin = (0.0, 0.0)
        self.installed = True


class ControllerState:
    AXES = ("axis1", "axis2", "axis3", "axis4")
    BUTTONS = ("buttonA", "buttonB", "buttonX", "buttonY", "buttonUp", "buttonDown",
               "buttonLeft", "buttonRight", "buttonL1", "buttonL2", "buttonR1", "buttonR2")

    def __init__(self, name):
        self.name = name
        self.connected = True
        self.axes = {a: 0 for a in self.AXES}
        self.buttons = {b: False for b in self.BUTTONS}
        self.sources = {}                 # input source -> {name: value}; merged each step
        self.prev_axes = dict(self.axes)
        self.prev_buttons = dict(self.buttons)
        self.screen = [[" "] * 19 for _ in range(3)]   # 3 rows x 19 columns
        self.cursor = [1, 1]
        self.rumble = ""
        self.screen_version = 0

    def set_source(self, source, values):
        self.sources[source] = values

    def merge(self):
        axes = {a: 0 for a in self.AXES}
        buttons = {b: False for b in self.BUTTONS}
        for vals in list(self.sources.values()):
            for k, v in vals.items():
                if k in axes:
                    if abs(v) > abs(axes[k]):
                        axes[k] = int(max(-100, min(100, v)))
                elif k in buttons and v:
                    buttons[k] = True
        self.axes, self.buttons = axes, buttons


class BrainScreen:
    """Display-list model of the 480x272 brain screen (same rules as the firmware)."""

    W, H = 480, 272
    MAX_ITEMS = 3000

    def __init__(self):
        self.visible = []        # what is on screen now
        self.frame = []          # waiting for render() once double buffering is on
        self.render_mode = False
        self.version = 0
        self.touch = False
        self.touch_x = 0
        self.touch_y = 0
        self.error_text = None

    def submit(self, cmd):
        if self.render_mode:
            if cmd[0] == "clear":
                self.frame = [cmd]
            else:
                self.frame.append(cmd)
            return
        if cmd[0] == "clear":
            self.visible = [cmd]
        else:
            self.visible.append(cmd)
            if len(self.visible) > self.MAX_ITEMS:
                self.visible = self.visible[-self.MAX_ITEMS:]
        self.version += 1

    def render(self):
        if self.render_mode:
            # A frame only adds onto what is shown unless it starts with a clear.
            if self.frame and self.frame[0][0] == "clear":
                self.visible = list(self.frame)
            else:
                self.visible = (self.visible + self.frame)[-self.MAX_ITEMS:]
            self.frame = []
            self.version += 1
        self.render_mode = True


# --------------------------------------------------------------------------- the world
class World:
    def __init__(self, robot):
        self.robot = robot or {}
        self.t = 0.0
        self.motors = {}
        self.rotations = {}
        self.inertials = {}
        self.distances = {}
        self.opticals = {}
        self.gps = {}
        self.adi_out = {}          # "a".."h" -> bool (DigitalOut / Pneumatics)
        self.adi_in = {}           # "a".."h" -> bool (Limit / Bumper / DigitalIn), set from the GUI
        self.controllers = {"primary": ControllerState("primary"), "partner": ControllerState("partner")}
        self.controllers["partner"].connected = bool(self.robot.get("partner_controller", False))
        self.screen = BrainScreen()
        self.console = []          # (sim time s, text)
        self.console_version = 0
        self.timeline = []
        self.script_state = {"primary": {}, "partner": {}}
        self.kernel = None
        self.api = None            # the vex module, set by the runner (for callbacks)
        self.battery_pct = 100.0
        self.events = []           # notable things for the report: (t, text)
        self.warned = set()
        self.on_step = []          # callbacks run every physics step (vex module hooks)
        self.commands = []         # (fn, args) queued by the GUI, run at the next step

        drive = self.robot.get("drive", {})
        self.drive_left = [int(p) for p in drive.get("left", [])]
        self.drive_right = [int(p) for p in drive.get("right", [])]
        self.wheel_mm = float(drive.get("wheel_diameter_mm", 101.6))
        self.drive_ratio = float(drive.get("gear_ratio", 1.0))      # wheel rpm = motor rpm * ratio
        self.track_mm = float(drive.get("track_width_mm", 300.0))
        self.drive_tau = float(drive.get("tau_s", 0.25))
        self.robot_size = drive.get("size_mm", [450.0, 450.0])
        self.side_rpm = {"left": 0.0, "right": 0.0}

        start = self.robot.get("start", {})
        self.x = float(start.get("x", 0.0))
        self.y = float(start.get("y", 0.0))
        self.heading = float(start.get("heading", 0.0))
        self.v = 0.0
        self.omega = 0.0           # deg/s
        self.rotation_total = 0.0  # unwrapped degrees turned since power-on (what the IMU integrates)
        self.accel_fwd = 0.0
        self.d_fwd = self.d_side = self.d_theta = 0.0
        self.trail = []
        self.objects = self.robot.get("objects", [])
        self.noise = float(self.robot.get("sensor_noise", 0.0))
        self.rng = random.Random(1234)

        ports = self.robot.get("ports", {})
        for key, spec in ports.items():
            port = int(key)
            kind = spec if isinstance(spec, str) else spec.get("type", "")
            spec = spec if isinstance(spec, dict) else {}
            if kind == "motor":
                m = self.motor(port)
                if "gear" in spec:
                    m.set_gear(int(spec["gear"]))
                m.tau = float(spec.get("tau_s", m.tau))
                if "travel_deg" in spec:
                    m.travel = (float(spec["travel_deg"][0]), float(spec["travel_deg"][1]))
                if "temperature_c" in spec:
                    m.temp_c = float(spec["temperature_c"])
            elif kind == "rotation":
                r = self.rotation(port)
                if "tracking" in spec:
                    r.tracking = spec["tracking"]
            elif kind in ("imu", "inertial"):
                self.inertial(port)
            elif kind == "distance":
                d = self.distance(port)
                d.mount.update(spec.get("mount", {}))
            elif kind == "optical":
                self.optical(port).color = spec.get("color", "none")
            elif kind == "gps":
                self.gps_dev(port)
        for p in self.drive_left + self.drive_right:
            m = self.motor(abs(p))
            m.coupled = True
            m.tau = self.drive_tau

    # devices are created on first use (from the robot config or from the program)
    def motor(self, port):
        if port not in self.motors:
            self.motors[port] = MotorDevice(port)
        return self.motors[port]

    def rotation(self, port):
        if port not in self.rotations:
            self.rotations[port] = RotationDevice(port)
        return self.rotations[port]

    def inertial(self, port):
        if port not in self.inertials:
            self.inertials[port] = InertialDevice(port)
        return self.inertials[port]

    def distance(self, port):
        if port not in self.distances:
            self.distances[port] = DistanceDevice(port)
        return self.distances[port]

    def optical(self, port):
        if port not in self.opticals:
            self.opticals[port] = OpticalDevice(port)
        return self.opticals[port]

    def gps_dev(self, port):
        if port not in self.gps:
            self.gps[port] = GpsDevice(port)
        return self.gps[port]

    def device_kind(self, port):
        for kind, table in (("motor", self.motors), ("rotation", self.rotations),
                            ("inertial", self.inertials), ("distance", self.distances),
                            ("optical", self.opticals), ("gps", self.gps)):
            if port in table:
                return kind
        return None

    # messages
    def log(self, text):
        self.console.append((self.t, text))
        if len(self.console) > 5000:
            del self.console[:1000]
        self.console_version += 1

    def warn_once(self, key, text):
        if key in self.warned:
            return
        self.warned.add(key)
        self.log("[sim] " + text)
        self.events.append((self.t, text))

    # ------------------------------------------------------------------ step
    def post(self, fn, *args):
        """Queue fn(*args) to run inside the simulation (thread-safe for the GUI)."""
        self.commands.append((fn, args))

    def step(self, dt):
        self.t += dt
        while self.commands:
            fn, args = self.commands.pop(0)
            try:
                fn(*args)
            except Exception as e:
                self.log("[sim] GUI command failed: %s" % e)
        self._apply_timeline()
        for c in self.controllers.values():
            c.merge()

        # motors that are not part of the drivetrain spin freely
        for m in self.motors.values():
            if not m.coupled:
                m.step(dt)
        self._step_drive(dt)
        self._step_sensors(dt)
        self.battery_pct = max(0.0, self.battery_pct - dt * (0.002 + 0.0006 * sum(abs(m.current) for m in self.motors.values())))
        for hook in self.on_step:
            hook(dt)

    def _side(self, ports, dt):
        """All motors on one drivetrain side turn together; returns wheel-forward motor rpm."""
        if not ports:
            return 0.0
        efforts = []
        for p in ports:
            m = self.motor(abs(p))
            e = m.effort(dt)
            mounted = 1.0 if p > 0 else -1.0       # negative port = shaft runs backwards when wheel goes forward
            efforts.append((m, e, mounted))
        rpm = sum(m.vel * mounted for m, _, mounted in efforts) / len(efforts)
        free = efforts[0][0].free_rpm
        active = [e * mounted for _, e, mounted in efforts if e is not None]
        if active:
            effort = sum(active) / len(efforts)
            rpm += free * effort / self.drive_tau * dt
            # motors left coasting add drag
            coasting = len(efforts) - len(active)
            rpm -= rpm * min(1.0, dt * 0.25 * coasting / len(efforts) / self.drive_tau)
        else:
            k = 4.0 if any(m.brake_mode == 1 for m, _, _ in efforts) else 0.25
            if any(m.brake_mode == 2 for m, _, _ in efforts):
                k = 6.0
            rpm += (0.0 - rpm) * min(1.0, dt * k / self.drive_tau)
        if abs(rpm) < 1e-3:
            rpm = 0.0
        for m, _, mounted in efforts:
            m.vel = rpm * mounted
            m.pos += m.vel * 6.0 * dt
            m.heat(dt)
        return rpm

    def _step_drive(self, dt):
        lr = self._side(self.drive_left, dt)
        rr = self._side(self.drive_right, dt)
        self.side_rpm = {"left": lr, "right": rr}
        circ = math.pi * self.wheel_mm
        vl = lr * self.drive_ratio / 60.0 * circ      # mm/s
        vr = rr * self.drive_ratio / 60.0 * circ
        v = (vl + vr) / 2.0
        omega = math.degrees((vl - vr) / self.track_mm) if self.track_mm else 0.0
        old_v = self.v
        h = math.radians(self.heading + omega * dt / 2)
        nx = self.x + v * math.sin(h) * dt
        ny = self.y + v * math.cos(h) * dt
        # walls: the robot stops, the wheels keep slipping
        half = max(self.robot_size) / 2.0
        lim = HALF_FIELD - half
        bumped = abs(nx) > lim or abs(ny) > lim
        nx = max(-lim, min(lim, nx))
        ny = max(-lim, min(lim, ny))
        real_dx, real_dy = nx - self.x, ny - self.y
        self.x, self.y = nx, ny
        self.heading = (self.heading + omega * dt) % 360.0
        self.rotation_total += omega * dt
        self.omega = omega
        moved = math.hypot(real_dx, real_dy) / dt if dt else 0.0
        if bumped:
            v = moved if v >= 0 else -moved
        self.accel_fwd = (v - old_v) / dt if dt else 0.0
        self.v = v
        # how far the robot really moved along and across its own axes this step
        hr = math.radians(self.heading)
        self.d_fwd = real_dx * math.sin(hr) + real_dy * math.cos(hr)
        self.d_side = real_dx * math.cos(hr) - real_dy * math.sin(hr)
        self.d_theta = math.radians(omega * dt)
        if not self.trail or math.hypot(self.trail[-1][0] - self.x, self.trail[-1][1] - self.y) > 15:
            self.trail.append((self.x, self.y))
            if len(self.trail) > 4000:
                del self.trail[:500]

    def _noise(self, scale):
        return self.rng.gauss(0.0, scale * self.noise) if self.noise else 0.0

    def _step_sensors(self, dt):
        for r in self.rotations.values():
            tr = r.tracking
            if not tr:
                continue
            circ = math.pi * float(tr.get("wheel_diameter_mm", 50.8))
            offset = float(tr.get("offset_mm", 0.0))
            if tr.get("axis", "forward") == "forward":
                travel = self.d_fwd - offset * self.d_theta        # offset: + to the right of centre
            else:
                travel = self.d_side + offset * self.d_theta       # offset: + ahead of centre
            deg = travel / circ * 360.0 * (-1.0 if tr.get("mounted_reversed") else 1.0)
            r.raw += deg + self._noise(0.05)
            r.rpm = deg / dt / 6.0 if dt else 0.0
        for imu in self.inertials.values():
            g = 9806.65
            imu.accel = [self.accel_fwd / g + self._noise(0.01), 0.0 + self._noise(0.01), 1.0]
            imu.gyro = [0.0, 0.0, self.omega]
        for d in self.distances.values():
            if d.override is not None:
                new = float(d.override)
            else:
                new = self._raycast(d.mount)
            d.velocity = (new - d.last) / 1000.0 / dt if dt and d.last < 9000 and new < 9000 else 0.0
            d.last = new

    def _raycast(self, mount):
        h = math.radians(self.heading)
        mx, my = float(mount.get("x", 0.0)), float(mount.get("y", 0.0))   # x right, y forward of centre
        ox = self.x + mx * math.cos(h) + my * math.sin(h)
        oy = self.y - mx * math.sin(h) + my * math.cos(h)
        a = math.radians(self.heading + float(mount.get("angle", 0.0)))
        dx, dy = math.sin(a), math.cos(a)
        best = 9999.0
        for wall, (n, c) in enumerate(((dx, HALF_FIELD - ox), (-dx, HALF_FIELD + ox), (dy, HALF_FIELD - oy), (-dy, HALF_FIELD + oy))):
            if n > 1e-9:
                best = min(best, c / n)
        for obj in self.objects:
            r = float(obj.get("r", 50.0))
            cx, cy = float(obj["x"]) - ox, float(obj["y"]) - oy
            proj = cx * dx + cy * dy
            if proj <= 0:
                continue
            perp2 = cx * cx + cy * cy - proj * proj
            if perp2 <= r * r:
                best = min(best, proj - math.sqrt(r * r - perp2))
        if best > 2000.0:          # the V5 distance sensor sees about 2 m
            return 9999.0
        return max(20.0, best + self._noise(5.0))

    # ------------------------------------------------------------------ scripted input
    def load_timeline(self, scenario):
        tl = []
        for ev in scenario.get("controller", []):
            tl.append((float(ev["t"]) / 1000.0, "controller", ev))
        for ev in scenario.get("partner", []):
            tl.append((float(ev["t"]) / 1000.0, "partner", ev))
        for ev in scenario.get("touch", []):
            tl.append((float(ev["t"]) / 1000.0, "touch", ev))
        for ev in scenario.get("sensors", []):
            tl.append((float(ev["t"]) / 1000.0, "sensor", ev))
        for ev in scenario.get("competition", []):
            tl.append((float(ev["t"]) / 1000.0, "competition", ev))
        tl.sort(key=lambda e: e[0])
        self.timeline = tl
        self.script_state = {"primary": {}, "partner": {}}

    def add_competition_events(self, events):
        """events: [(seconds from now, mode, field)]"""
        for dt, mode, field in events:
            self.timeline.append((self.t + dt, "competition", {"mode": mode, "field": field}))
        self.timeline.sort(key=lambda e: e[0])

    BUTTON_NAMES = {"a": "buttonA", "b": "buttonB", "x": "buttonX", "y": "buttonY",
                    "up": "buttonUp", "down": "buttonDown", "left": "buttonLeft", "right": "buttonRight",
                    "l1": "buttonL1", "l2": "buttonL2", "r1": "buttonR1", "r2": "buttonR2"}

    def _apply_timeline(self):
        while self.timeline and self.timeline[0][0] <= self.t + 1e-9:
            _, kind, ev = self.timeline.pop(0)
            if kind in ("controller", "partner"):
                who = "primary" if kind == "controller" else "partner"
                name = str(ev["input"]).lower()
                name = self.BUTTON_NAMES.get(name, name)
                st = self.script_state[who]
                st[name] = ev.get("value", 0)
                self.controllers[who].set_source("script", st)
            elif kind == "touch":
                # a touch lasts `ms` (default 150 ms)
                self.screen.touch, self.screen.touch_x, self.screen.touch_y = True, int(ev["x"]), int(ev["y"])
                self.timeline.append((self.t + float(ev.get("ms", 150)) / 1000.0, "untouch", {}))
                self.timeline.sort(key=lambda e: e[0])
            elif kind == "untouch":
                self.screen.touch = False
            elif kind == "sensor":
                port = int(ev["port"])
                if "color" in ev:
                    self.optical(port).color = ev["color"]
                if "proximity" in ev:
                    self.optical(port).proximity = int(ev["proximity"])
                if "distance_mm" in ev:
                    self.distance(port).override = ev["distance_mm"]
                if "temperature_c" in ev:
                    self.motor(port).temp_override = ev["temperature_c"]
                if "adi" in ev:
                    self.adi_in[str(ev["adi"]).lower()] = bool(ev.get("value", 1))
            elif kind == "competition":
                if self.api is not None:
                    self.api._competition_set(ev["mode"], ev.get("field", None))
