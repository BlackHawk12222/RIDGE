"""The `vex` module as the RidgePy / Custom_python firmware provides it.

This follows the firmware in RidgePy/src (vex_module.c, motors.cpp, Drivetrain.cpp,
brain.cpp), not VEXcode, wherever the two differ. Differences that matter:

* wait(x) with no units waits x SECONDS (VEXcode: milliseconds). A negative
  duration becomes 1 of whatever unit was given.
* motor.spin(FORWARD, 50) with no units means 50 RPM (VEXcode: percent).
* stop() with no mode uses BRAKE unless set_stopping() changed it.
* Constants have the firmware's integer values (PORT1 == 1, DEGREES == 29 ...),
  and Color.RED etc. are plain ints.
* Device types print as lowercase names: str(type(m)) == "<class 'motor'>".
  ACPv1.start() and CLEAR rely on that.
* controller.screen.print() only accepts a str.
* brain.sdcard.loadfile() of a missing file raises OSError; savefile() into a
  folder that does not exist raises OSError (it does not create folders).
* Only the classes and methods the firmware exposes exist. Anything else
  raises AttributeError / NameError just like on the robot.
"""

import math
import os
import struct

_K = None       # kernel
_W = None       # world
_CFG = {}

# --------------------------------------------------------------------------- helpers

def _install(kernel, world, cfg):
    global _K, _W, _CFG
    _K, _W, _CFG = kernel, world, cfg or {}
    _COMP.reset()
    _CB.clear()
    world.on_step.append(_on_step)
    import sys as _sys
    world.api = _sys.modules[__name__]


def _api():
    if _K is not None:
        _K.api()


def _sleep_ms(ms):
    if _K is not None:
        _K.sleep_us(ms * 1000.0)


def _now_ms():
    return _K.now_us / 1000.0 if _K else 0.0


_F32 = struct.Struct("f")


def _f(x):
    """Round to a 32-bit float: the firmware returns C floats."""
    try:
        return _F32.unpack(_F32.pack(x))[0]
    except (OverflowError, struct.error):
        return float(x)


def _num(x, what="value"):
    if isinstance(x, bool):
        return float(x)
    if isinstance(x, (int, float)):
        return float(x)
    raise TypeError("can't convert %s to float" % type(x).__name__)


def _int(x):
    if isinstance(x, bool):
        return int(x)
    if isinstance(x, int):
        return x
    if isinstance(x, float):
        raise TypeError("can't convert float to int")
    raise TypeError("can't convert %s to int" % type(x).__name__)


def _mp_name(name):
    """Make str(type(obj)) look like the firmware's: <class 'motor'>."""
    def deco(cls):
        cls.__name__ = name
        cls.__qualname__ = name
        cls.__module__ = "builtins"
        return cls
    return deco


def _spawn(name, fn, args=None):
    if args is None:
        return _K.spawn(name, fn, ())
    return _K.spawn(name, fn, tuple(args) if isinstance(args, (list, tuple)) else (args,))


def _cb_name(fn):
    return getattr(fn, "__name__", "callback")


# --------------------------------------------------------------------------- constants
class vexEnum:
    pass


@_mp_name("ports")
class Ports:
    pass


for _i in range(1, 23):
    setattr(Ports, "PORT%d" % _i, _i)
    globals()["PORT%d" % _i] = _i

PERCENT, RPM, DPS, VOLT = 23, 24, 26, 39
FORWARD, REVERSE = 27, 28
DEGREES, TURNS = 29, 30
NM, INLB, AMPS, WATT = 31, 32, 33, 34
CELSIUS, FAHRENHEIT = 35, 36
SECONDS, MSEC = 37, 38
MM, INCHES, CM = 40, 41, 42
XAXIS, YAXIS, ZAXIS = 52, 53, 54
PITCH, ROLL, YAW = 55, 56, 57
RIGHT, LEFT = 58, 59
COAST, BRAKE, HOLD = 0, 1, 2
PRIMARY, PARTNER, MASTER = 50, 51, 50
RATIO_6_1, RATIO_18_1, RATIO_36_1 = 8, 18, 36
ON, OFF = 1, 0
NONE, SMALL, MEDIUM, LARGE = 0, 1, 2, 3
MV = 60
BLACK, WHITE, RED, GREEN, BLUE = 0x000000, 0xFFFFFF, 0xFF0000, 0x00FF00, 0x0000FF
YELLOW, ORANGE, PURPLE, CYAN, TRANSPARENT = 0xFFFF00, 0xFFA500, 0x800080, 0x00FFFF, 0x1000000
_USE_FILL = -1


def _enum(name, **values):
    cls = type(name, (), dict(values))
    return _mp_name(name.lower())(cls)


VelocityUnits = _enum("VelocityUnits", PERCENT=PERCENT, RPM=RPM, DPS=DPS, VOLT=VOLT)
AngleUnits = _enum("AngleUnits", DEGREES=DEGREES, TURNS=TURNS)
RotationUnits = _enum("RotationUnits", DEG=DEGREES, REV=TURNS)
FontType = _enum("FontType", MONO12=40, MONO15=41, MONO20=42, MONO30=43, MONO40=44, MONO60=45,
                 PROP20=46, PROP30=47, PROP40=48, PROP60=49)
AxisType = _enum("AxisType", XAXIS=XAXIS, YAXIS=YAXIS, ZAXIS=ZAXIS, PITCH=PITCH, ROLL=ROLL, YAW=YAW)
OrientationType = _enum("OrientationType", PITCH=PITCH, ROLL=ROLL, YAW=YAW)
TurnType = _enum("TurnType", RIGHT=RIGHT, LEFT=LEFT)
LedStateType = _enum("LedStateType", ON=ON, OFF=OFF)
ObjectSizeType = _enum("ObjectSizeType", NONE=NONE, SMALL=SMALL, MEDIUM=MEDIUM, LARGE=LARGE)
GearSetting = _enum("GearSetting", RATIO_6_1=RATIO_6_1, RATIO_18_1=RATIO_18_1, RATIO_36_1=RATIO_36_1)
DistanceUnits = _enum("DistanceUnits", MM=MM, INCHES=INCHES, CM=CM)
AnalogUnits = _enum("AnalogUnits", PERCENT=PERCENT, EIGHTBIT=42, TENBIT=43, TWELVEBIT=44)
VexlinkType = _enum("VexlinkType", MANAGER=100, WORKER=101)
CurrentUnits = _enum("CurrentUnits", AMP=AMPS)
PowerUnits = _enum("PowerUnits", WATT=WATT)
TemperatureUnits = _enum("TemperatureUnits", CELSIUS=CELSIUS, FAHRENHEIT=FAHRENHEIT)
TorqueUnits = _enum("TorqueUnits", NM=NM, INLB=INLB)
TimeUnits = _enum("TimeUnits", SECONDS=SECONDS, SEC=SECONDS, MSEC=MSEC)
VoltageUnits = _enum("VoltageUnits", VOLT=VOLT, MV=MV)
PercentUnits = _enum("PercentUnits", PERCENT=PERCENT)
DirectionType = _enum("DirectionType", FORWARD=FORWARD, REVERSE=REVERSE)
BrakeType = _enum("BrakeType", COAST=COAST, BRAKE=BRAKE, HOLD=HOLD)


@_mp_name("color")
class Color:
    BLACK, WHITE, RED, GREEN, BLUE = BLACK, WHITE, RED, GREEN, BLUE
    YELLOW, ORANGE, PURPLE, CYAN, TRANSPARENT = YELLOW, ORANGE, PURPLE, CYAN, TRANSPARENT

    def __init__(self, red, green, blue):
        r, g, b = _int(red), _int(green), _int(blue)
        if not (0 <= r <= 255 and 0 <= g <= 255 and 0 <= b <= 255):
            raise ValueError("RGB values must be between 0 and 255")
        self.value = (r << 16) | (g << 8) | b


def _color_value(c):
    if isinstance(c, Color):
        return c.value
    if isinstance(c, str):
        s = c[1:] if c.startswith("#") else c
        if len(s) != 6:
            raise ValueError("color string must be #RRGGBB")
        return int(s, 16)
    return _int(c)


# --------------------------------------------------------------------------- wait / misc

def wait(duration, units=SECONDS):
    d = _num(duration)
    if d < 0.0:
        d = 1.0          # firmware: "Clamp negative loop remainder to 1 ms" (it is 1 of `units`)
    if units == SECONDS:
        _sleep_ms(d * 1000.0)
    elif units == MSEC:
        _sleep_ms(d)
    else:
        raise ValueError("invalid wait duration or time units")


abs = abs  # the firmware re-exports abs


# --------------------------------------------------------------------------- threads & events
@_mp_name("Thread")
class Thread:
    def __init__(self, callback, args=None):
        if not callable(callback):
            raise TypeError("thread callback must be callable")
        self._task = _spawn(_cb_name(callback), callback, args)

    def is_done(self):
        return self._task.done

    def stop(self):
        _K.request_stop(self._task)

    def __del__(self):
        pass


@_mp_name("Event")
class Event:
    def __init__(self, callback=None, arg=None, *rest):
        self._handlers = []
        if callback is not None:
            self._add(callback, arg, _given=(arg is not None))

    def _add(self, callback, arg=None, _given=False):
        self._handlers.append((callback, arg, _given))

    def __call__(self, callback, arg=None):
        self._add(callback, arg, arg is not None)
        return callback

    def set(self, callback, arg=None):
        self._add(callback, arg, arg is not None)

    def clear(self):
        self._handlers = []

    def _spawn_all(self):
        out = []
        for cb, arg, given in list(self._handlers):
            out.append(_spawn(_cb_name(cb), cb, arg if given else None))
        return out

    def broadcast(self):
        _api()
        self._spawn_all()

    def broadcast_and_wait(self):
        _api()
        tasks = self._spawn_all()
        while not all(t.done for t in tasks):
            _sleep_ms(2)


# --------------------------------------------------------------------------- timer
@_mp_name("timer")
class Timer:
    def __init__(self):
        self._start = _now_ms()

    def time(self, units=MSEC):
        _api()
        ms = _now_ms() - self._start
        if units == MSEC:
            return int(ms)
        return _f(ms / 1000.0)

    def clear(self):
        self._start = _now_ms()

    reset = clear

    def value(self):
        return _f((_now_ms() - self._start) / 1000.0)

    def system(self):
        return int(_now_ms())

    def system_high_res(self):
        return int(_K.now_us) if _K else 0

    def event(self, callback, delay, arg=None):
        when = _now_ms() + _num(delay)
        _CB.timers.append((when, callback, arg))


# --------------------------------------------------------------------------- callbacks hub
class _Callbacks:
    def __init__(self):
        self.clear()

    def clear(self):
        self.buttons = []      # (controller_state, button, "pressed"/"released", cb, arg)
        self.axes = []         # (controller_state, axis, cb, arg)
        self.screen = []       # ("pressed"/"released", cb, arg)
        self.watch = []        # (getter, last_value_box, cb, arg, min_change)
        self.timers = []
        self.adi = []          # (letter, "pressed"/"released", cb, arg)
        self.prev_touch = False
        self.prev_adi = {}


_CB = _Callbacks()


def _fire(cb, arg):
    _spawn(_cb_name(cb), cb, None if arg is None else (arg,))


def _on_step(dt):
    """Runs every physics step: competition changes and edge-triggered callbacks."""
    now = _now_ms()
    for entry in _CB.buttons:
        st, name, kind, cb, arg = entry
        cur, prev = st.buttons.get(name, False), st.prev_buttons.get(name, False)
        if kind == "pressed" and cur and not prev:
            _fire(cb, arg)
        elif kind == "released" and prev and not cur:
            _fire(cb, arg)
    for st, name, cb, arg in _CB.axes:
        if st.axes.get(name, 0) != st.prev_axes.get(name, 0):
            _fire(cb, arg)
    for st in _W.controllers.values():
        st.prev_buttons = dict(st.buttons)
        st.prev_axes = dict(st.axes)
    touch = _W.screen.touch
    if touch != _CB.prev_touch:
        for kind, cb, arg in _CB.screen:
            if (kind == "pressed") == touch:
                _fire(cb, arg)
        _CB.prev_touch = touch
    for letter, kind, cb, arg in _CB.adi:
        cur = _W.adi_in.get(letter, False)
        prev = _CB.prev_adi.get((letter, kind), False)
        if cur != prev:
            if (kind == "pressed") == cur:
                _fire(cb, arg)
            _CB.prev_adi[(letter, kind)] = cur
    for w in _CB.watch:
        getter, box, cb, arg, delta = w
        val = getter()
        if box[0] is None:
            box[0] = val
        elif val is not None and abs(val - box[0]) >= delta:
            box[0] = val
            _fire(cb, arg)
    if _CB.timers:
        due = [t for t in _CB.timers if t[0] <= now]
        _CB.timers = [t for t in _CB.timers if t[0] > now]
        for _, cb, arg in due:
            _fire(cb, arg)
    for m in list(_MOTOR_OBJS):
        m._tick(now)
    for imu in _W.inertials.values():
        if imu.calibrating_until >= 0 and now >= imu.calibrating_until:
            imu.calibrating_until = -1
            raw = _W_rotation()
            imu.heading_offset = -raw
            imu.rotation_offset = -raw


def _W_rotation():
    return getattr(_W, "rotation_total", 0.0)


# --------------------------------------------------------------------------- competition
class _CompState:
    DRIVER, AUTON, PRE_AUTON, DISABLED = 0, 1, 2, 3

    def reset(self):
        self.callbacks = None
        self.pending = None
        self.thread = None
        self.connected = False
        self.field = False
        self.mode = "driver"       # driver | auton | disabled
        self.history = []

    def __init__(self):
        self.reset()

    def queue(self, event):
        self.history.append((_now_ms(), event))
        self.dispatch(event)

    def dispatch(self, event):
        if self.callbacks is None:
            self.pending = event
            return
        if self.thread is not None:
            _K.request_stop(self.thread)
            self.thread = None
        cb = self.callbacks[event]
        if cb is None:
            self.pending = event
            return
        self.thread = _spawn(_cb_name(cb), cb, None)


_COMP = _CompState()


def _competition_boot(cfg):
    """What PROS does at power-on, before main.py starts."""
    mode = (cfg or {}).get("mode", "none")
    if mode in ("none", "off", None):
        _COMP.connected = False
        _COMP.mode = "driver"
        _COMP.queue(_COMP.DRIVER)          # no switch: PROS goes straight to opcontrol()
    else:
        _COMP.connected = True
        _COMP.field = bool(cfg.get("field", False))
        _COMP.mode = "disabled"
        _COMP.queue(_COMP.PRE_AUTON)
        _COMP.queue(_COMP.DISABLED)
        if mode != "disabled":
            _competition_set(mode)


def _competition_set(mode, field=None):
    """Called by the GUI / scenario timeline to flip the competition switch."""
    mode = {"autonomous": "auton", "auto": "auton", "drive": "driver", "usercontrol": "driver"}.get(mode, mode)
    if field is not None:
        _COMP.field = bool(field)
    if mode in ("none", "off"):
        _COMP.connected = False
        _COMP.field = False
        if _COMP.mode != "driver":
            _COMP.mode = "driver"
            _COMP.queue(_COMP.DRIVER)
        return
    if not _COMP.connected:
        if mode == "driver" and not field:
            return              # "driver" with no switch is what the robot already does
        _COMP.connected = True
    if mode == _COMP.mode:
        return
    _COMP.mode = mode
    _W.log("[sim] competition -> %s" % mode)
    _COMP.queue({"driver": _COMP.DRIVER, "auton": _COMP.AUTON, "disabled": _COMP.DISABLED}[mode])


@_mp_name("competition")
class Competition:
    def __init__(self, driver=None, autonomous=None):
        for cb in (driver, autonomous):
            if cb is not None and not callable(cb):
                raise TypeError("competition callback must be callable or None")
        _COMP.callbacks = [driver, autonomous, None, None]
        if _COMP.pending is not None:
            p, _COMP.pending = _COMP.pending, None
            _COMP.dispatch(p)

    def _set(self, index, cb):
        if cb is not None and not callable(cb):
            raise TypeError("competition callback must be callable or None")
        if _COMP.callbacks is None:
            _COMP.callbacks = [None, None, None, None]
        _COMP.callbacks[index] = cb
        if _COMP.pending is not None:
            p, _COMP.pending = _COMP.pending, None
            _COMP.dispatch(p)

    def autonomous(self, callback):
        self._set(1, callback)

    def drivercontrol(self, callback):
        self._set(0, callback)

    driver_control = drivercontrol

    def pre_auton(self, callback):
        self._set(2, callback)

    def disabled(self, callback):
        self._set(3, callback)

    def is_autonomous(self):
        _api()
        return _COMP.mode == "auton"

    def is_driver_control(self):
        _api()
        return _COMP.mode == "driver"

    def is_enabled(self):
        _api()
        return _COMP.mode != "disabled"

    def is_disabled(self):
        _api()
        return _COMP.mode == "disabled"

    def is_competition_switch(self):
        _api()
        return _COMP.connected and not _COMP.field

    def is_field_control(self):
        _api()
        return _COMP.connected and _COMP.field


# --------------------------------------------------------------------------- brain
_FONT_H = {40: 14, 41: 18, 42: 22, 43: 33, 44: 44, 45: 52, 46: 22, 47: 33, 48: 44, 49: 52}
_FONT_W = {40: 6, 41: 7, 42: 10, 43: 15, 44: 20, 45: 30, 46: 10, 47: 15, 48: 20, 49: 30}


def _format_values(values, sep, precision):
    out = []
    for v in values:
        if isinstance(v, float):
            out.append("%.*f" % (precision, v))
        else:
            out.append(str(v))
    return sep.join(out)


class _ScreenState:
    def __init__(self):
        self.row, self.col = 1, 1
        self.font = 42
        self.pen = 0xFFFFFF
        self.fill = 0x000000
        self.pen_width = 1
        self.bg = 0x000000
        self.ox = self.oy = 0


_SCREEN_STATE = _ScreenState()


@_mp_name("screen")
class _BrainScreen:
    def __init__(self):
        self._s = _SCREEN_STATE

    def _d(self):
        return _W.screen

    def print(self, *values, sep=" ", precision=2):
        _api()
        s = self._s
        text = _format_values(values, sep if sep is not None else " ", precision)
        x = (s.col - 1) * _FONT_W[s.font] + s.ox
        y = (s.row - 1) * _FONT_H[s.font] + s.oy
        self._d().submit(("text", x, y, text, s.font, s.pen, s.bg))
        s.col += len(text)

    def print_at(self, text, x, y, sep=None, precision=2, opaque=True):
        _api()
        s = self._s
        t = _format_values((text,), "", precision)
        if sep is not None and not isinstance(sep, str):
            raise TypeError("can't convert %s to str" % type(sep).__name__)
        self._d().submit(("text", int(_num(x)) + s.ox, int(_num(y)) + s.oy, t, s.font, s.pen, s.bg if opaque else None))

    def set_cursor(self, row, col):
        self._s.row, self._s.col = _int(row), _int(col)

    def next_row(self):
        self._s.row += 1
        self._s.col = 1

    def clear_row(self, row=None, color=None):
        _api()
        s = self._s
        r = s.row if row is None else _int(row)
        c = s.bg if color is None else _color_value(color) & 0xFFFFFF
        h = _FONT_H[s.font]
        self._d().submit(("rect", 0, (r - 1) * h + s.oy, 480, h, None, c, 0))

    def row(self):
        return self._s.row

    def column(self):
        return self._s.col

    def get_string_width(self, string):
        return len(str(string)) * _FONT_W[self._s.font]

    def get_string_height(self, string):
        return _FONT_H[self._s.font]

    def clear_line(self, line=None):
        self.clear_row(line)

    def new_line(self):
        self.next_row()

    def clear_screen(self, color=BLACK):
        _api()
        c = _color_value(color)
        self._s.bg = 0 if c & TRANSPARENT else c & 0xFFFFFF
        self._d().submit(("clear", self._s.bg))

    def set_font(self, font):
        f = _int(font)
        if f not in _FONT_H:
            raise ValueError("Invalid screen font")
        self._s.font = f

    def set_pen_width(self, value):
        self._s.pen_width = _int(value)

    def set_pen_color(self, color):
        self._s.pen = _color_value(color)

    def set_fill_color(self, color):
        self._s.fill = _color_value(color)

    def set_origin(self, x, y):
        self._s.ox, self._s.oy = _int(x), _int(y)

    def draw_pixel(self, x, y):
        _api()
        self._d().submit(("pixel", int(x) + self._s.ox, int(y) + self._s.oy, self._s.pen))

    def draw_line(self, x1, y1, x2, y2):
        _api()
        s = self._s
        self._d().submit(("line", int(x1) + s.ox, int(y1) + s.oy, int(x2) + s.ox, int(y2) + s.oy, s.pen, max(1, s.pen_width)))

    def draw_rectangle(self, x, y, width, height, color=_USE_FILL):
        _api()
        s = self._s
        w, h = int(_num(width)), int(_num(height))
        if w <= 0 or h <= 0:
            return
        fill = s.fill if color == _USE_FILL else _color_value(color)
        self._d().submit(("rect", int(_num(x)) + s.ox, int(_num(y)) + s.oy, w, h, s.pen, fill, s.pen_width))

    def draw_circle(self, x, y, radius, color=_USE_FILL):
        _api()
        s = self._s
        r = int(_num(radius))
        if r <= 0:
            return
        fill = s.fill if color == _USE_FILL else _color_value(color)
        self._d().submit(("circle", int(_num(x)) + s.ox, int(_num(y)) + s.oy, r, s.pen, fill, s.pen_width))

    def draw_image_from_file(self, filename, x, y):
        _api()
        path = _sd_path(filename)
        if not os.path.exists(path):
            return False
        self._d().submit(("image", path, int(x) + self._s.ox, int(y) + self._s.oy))
        return True

    def render(self):
        _api()
        self._d().render()
        return True

    def set_clip_region(self, x, y, width, height):
        pass

    def pressing(self):
        _api()
        return bool(_W.screen.touch)

    def x_position(self):
        _api()
        return int(_W.screen.touch_x)

    def y_position(self):
        _api()
        return int(_W.screen.touch_y)

    def pressed(self, callback, arg=None):
        _CB.screen.append(("pressed", callback, arg))

    def released(self, callback, arg=None):
        _CB.screen.append(("released", callback, arg))


def _sd_root():
    return _CFG.get("sdcard_dir", "sdcard")


def _sd_path(filename):
    name = str(filename)
    if name.startswith("/usd/"):
        name = name[5:]
    return os.path.join(_sd_root(), *name.replace("\\", "/").split("/"))


def _sd_check():
    if not _CFG.get("sdcard_inserted", True):
        raise OSError(19, "No SD card")


@_mp_name("sdcard")
class _SdCard:
    def is_inserted(self):
        _api()
        return bool(_CFG.get("sdcard_inserted", True))

    def loadfile(self, filename, buffer=None):
        _api()
        _sd_check()
        path = _sd_path(filename)
        if not os.path.isfile(path):
            raise OSError(2, "ENOENT")
        with open(path, "rb") as f:
            data = f.read()
        if buffer is not None:
            if len(buffer) < len(data):
                raise ValueError("buffer too small")
            buffer[:len(data)] = data
            return len(data)
        return bytearray(data)

    def savefile(self, filename, buffer=None):
        _api()
        _sd_check()
        path = _sd_path(filename)
        if not os.path.isdir(os.path.dirname(path) or "."):
            raise OSError(2, "ENOENT")
        data = bytes(memoryview(buffer)) if buffer is not None else b""
        with open(path, "wb") as f:
            f.write(data)
        return None

    def appendfile(self, filename, buffer):
        _api()
        _sd_check()
        path = _sd_path(filename)
        if not os.path.isdir(os.path.dirname(path) or "."):
            raise OSError(2, "ENOENT")
        with open(path, "ab") as f:
            f.write(bytes(memoryview(buffer)))
        return None

    def exists(self, filename):
        _api()
        return _CFG.get("sdcard_inserted", True) and os.path.exists(_sd_path(filename))

    def filesize(self, filename):
        _api()
        p = _sd_path(filename)
        return os.path.getsize(p) if os.path.isfile(p) else 0

    size = filesize

    def draw_image_from_file(self, filename, x, y):
        return _BrainScreen().draw_image_from_file(filename, x, y)


@_mp_name("battery")
class _Battery:
    def voltage(self, units=VOLT):
        _api()
        v = 12.2 + 0.6 * _W.battery_pct / 100.0
        return _f(v * 1000 if units == MV else v)

    def current(self, units=AMPS):
        _api()
        return _f(sum(abs(m.current) for m in _W.motors.values()) + 0.3)

    def capacity(self, units=PERCENT):
        _api()
        return int(_W.battery_pct)

    def temperature(self, units=CELSIUS):
        _api()
        return 30 if units != FAHRENHEIT else 86


@_mp_name("threewireport")
class _ThreeWirePort:
    def __init__(self, letter):
        self.letter = letter


@_mp_name("three_wire_port")
class _ThreeWirePorts:
    def __init__(self):
        for ch in "abcdefgh":
            setattr(self, ch, _ThreeWirePort(ch))


@_mp_name("brain")
class Brain:
    def __init__(self):
        self.screen = _BrainScreen()
        self.sdcard = _SdCard()
        self.battery = _Battery()
        self.three_wire_port = _ThreeWirePorts()
        self.timer = Timer()


# --------------------------------------------------------------------------- controller
@_mp_name("axis")
class _Axis:
    def __init__(self, st, name):
        self._st, self._name = st, name

    def position(self, units=PERCENT):
        _api()
        return self._st.axes[self._name] if self._st.connected else 0

    def changed(self, callback, arg=None):
        _CB.axes.append((self._st, self._name, callback, arg))


@_mp_name("button")
class _Button:
    def __init__(self, st, name):
        self._st, self._name = st, name

    def pressing(self):
        _api()
        return bool(self._st.buttons[self._name]) if self._st.connected else False

    def pressed(self, callback, arg=None):
        _CB.buttons.append((self._st, self._name, "pressed", callback, arg))

    def released(self, callback, arg=None):
        _CB.buttons.append((self._st, self._name, "released", callback, arg))


@_mp_name("screen")
class _ControllerScreen:
    def __init__(self, st):
        self._st = st

    def print(self, text, sep="", precision=2):
        _api()
        if not isinstance(text, str):
            raise TypeError("controller.screen.print() needs a str; got %s (the brain firmware does not convert it)" % type(text).__name__)
        st = self._st
        row, col = st.cursor
        if 1 <= row <= 3:
            for ch in text:
                if ch == "\n":
                    break
                if 1 <= col <= 19:
                    st.screen[row - 1][col - 1] = ch
                col += 1
        st.cursor = [row, col]
        st.screen_version += 1

    def set_cursor(self, row, col):
        self._st.cursor = [_int(row), _int(col)]

    def column(self):
        return self._st.cursor[1]

    def row(self):
        return self._st.cursor[0]

    def clear_screen(self):
        _api()
        self._st.screen = [[" "] * 19 for _ in range(3)]
        self._st.cursor = [1, 1]
        self._st.screen_version += 1

    def clear_row(self, row=None):
        _api()
        r = self._st.cursor[0] if row is None else _int(row)
        if 1 <= r <= 3:
            self._st.screen[r - 1] = [" "] * 19
        self._st.screen_version += 1

    def next_row(self):
        self._st.cursor = [self._st.cursor[0] + 1, 1]


@_mp_name("controller")
class Controller:
    def __init__(self, kind=PRIMARY):
        st = _W.controllers["partner" if kind == PARTNER else "primary"]
        self._st = st
        for a in ("axis1", "axis2", "axis3", "axis4"):
            setattr(self, a, _Axis(st, a))
        for b in st.BUTTONS:
            setattr(self, b, _Button(st, b))
        self.screen = _ControllerScreen(st)

    def rumble(self, pattern):
        _api()
        self._st.rumble = str(pattern)
        _W.log("[controller %s] rumble %s" % (self._st.name, pattern))


# --------------------------------------------------------------------------- motors
def _gear_max_rpm(dev):
    return dev.free_rpm


def _vel_to_rpm(v, units, max_rpm):
    if units == RPM:
        return v
    if units == PERCENT:
        return v * max_rpm / 100.0
    if units == DPS:
        return v / 6.0
    if units == VOLT:
        return v * max_rpm / 12.0
    raise ValueError("Invalid argument type")


def _angle_deg(value, units):
    if units == DEGREES:
        return value
    if units == TURNS:
        return value * 360.0
    raise ValueError("Invalid argument type")


_MOTOR_OBJS = []


@_mp_name("motor")
class Motor:
    def __init__(self, port, gears=18, reverse=False, **kw):
        port = _int(port)
        if isinstance(gears, bool):
            reverse, gears = gears, 18
        gears = kw.get("gears", gears)
        reverse = kw.get("reverse", reverse)
        self._port = port
        self._dev = _W.motor(port)
        if _W.device_kind(port) not in (None, "motor"):
            _W.warn_once(("port", port), "PORT%d is used as a motor but the robot config says it is a %s" % (port, _W.device_kind(port)))
        self._dev.set_gear(_int(gears))
        self._dev.reversed = bool(reverse)
        self._velocity = 50.0
        self._vunits = PERCENT
        self._stopping = BRAKE
        self._timeout_ms = -1.0
        self._gen = 0
        self._deadline = None     # (gen, ms, action)
        self._move = (0, 0.0, 0.0, 0.0)  # kind, target, start_ms, end_ms
        _MOTOR_OBJS.append(self)

    def __repr__(self):
        return "<motor object>"

    # --- internals
    def _devs(self):
        return [self._dev]

    def _speed(self, velocity, units):
        if velocity == 601:
            velocity, units = self._velocity, self._vunits
        return _num(velocity), units

    def _tick(self, now):
        if self._deadline and self._deadline[0] == self._gen and now >= self._deadline[1]:
            action = self._deadline[2]
            self._deadline = None
            for d in self._devs():
                d.brake(self._stopping if action == "stop" else None)

    def _arm_timeout(self):
        self._gen += 1
        if self._timeout_ms > 0:
            self._deadline = (self._gen, _now_ms() + self._timeout_ms, "brake")

    def _wait_position(self, target):
        start = _now_ms()
        while abs(self._pos_raw() - target) > 3.0:
            if _now_ms() - start > 150 and abs(self._dev.logical_vel()) < 1.0:
                break
            if self._timeout_ms > 0 and _now_ms() - start >= self._timeout_ms:
                self._brake_all(None)
                break
            _sleep_ms(10)

    def _pos_raw(self):
        return self._dev.logical_pos()

    def _brake_all(self, mode):
        for d in self._devs():
            d.brake(mode)

    # --- commands
    def spin(self, direction, velocity=601, units=RPM):
        _api()
        v, u = self._speed(velocity, units)
        sign = -1.0 if direction == REVERSE else 1.0
        self._gen += 1
        self._move = (3, 0, 0, 0)
        for d in self._devs():
            if u == VOLT:
                d.move_voltage(sign * v)
            else:
                d.move_velocity(sign * _vel_to_rpm(v, u, d.free_rpm))

    def spin_for(self, direction, value, units=DEGREES, velocity=601, units_v=RPM, wait=True):
        _api()
        if units in (SECONDS, MSEC):
            return self._spin_for_time(direction, value, units, velocity, units_v, wait)
        v, u = self._speed(velocity, units_v)
        deg = _angle_deg(_num(value), units)
        rpm = abs(_vel_to_rpm(v, u, self._dev.free_rpm))
        if direction == REVERSE:
            deg = -deg
        target = self._pos_raw() + deg
        for d in self._devs():
            d.move_relative(deg, rpm)
        self._arm_timeout()
        self._move = (1, target, _now_ms(), 0)
        if wait and deg != 0 and rpm > 0:
            self._wait_position(target)

    def _spin_for_time(self, direction, value, units, velocity, units_v, wait):
        ms = _num(value) * (1000.0 if units == SECONDS else 1.0)
        ms = max(0.0, ms)
        self.spin(direction, velocity, units_v)
        gen = self._gen
        self._move = (2, 0, _now_ms(), _now_ms() + ms)
        if wait:
            _sleep_ms(ms)
            if self._gen == gen:
                self.stop()
        else:
            self._deadline = (gen, _now_ms() + ms, "stop")

    def spin_to_position(self, rotation, units=DEGREES, velocity=601, units_v=RPM, wait=True):
        _api()
        v, u = self._speed(velocity, units_v)
        deg = _angle_deg(_num(rotation), units)
        rpm = abs(_vel_to_rpm(v, u, self._dev.free_rpm))
        for d in self._devs():
            d.move_absolute(deg, rpm)
        self._arm_timeout()
        self._move = (1, deg, _now_ms(), 0)
        if wait and rpm > 0:
            self._wait_position(deg)

    def stop(self, mode=-1):
        _api()
        self._gen += 1
        self._move = (0, 0, 0, 0)
        self._brake_all(self._stopping if mode == -1 else _int(mode))

    def set_position(self, value, units):
        _api()
        deg = _angle_deg(_num(value), units)
        for d in self._devs():
            d.set_logical_pos(deg)

    def set_velocity(self, velocity, units):
        self._velocity, self._vunits = _num(velocity), _int(units)

    def set_max_stopping(self, *args):
        pass

    def set_stopping(self, mode):
        self._stopping = _int(mode)

    def set_max_torque(self, value, units):
        _api()
        v = _num(value)
        for d in self._devs():
            max_nm = {600.0: 0.35, 200.0: 1.05, 100.0: 2.1}.get(d.free_rpm, 1.05)
            max_inlb = {600.0: 3.1, 200.0: 9.29, 100.0: 18.59}.get(d.free_rpm, 9.29)
            if units == AMPS:
                ma = v * 1000.0
            elif units == NM:
                ma = v / max_nm * 2500.0
            elif units == INLB:
                ma = v / max_inlb * 2500.0
            elif units == PERCENT:
                ma = v * 25.0
            else:
                raise ValueError("Invalid argument type")
            d.i_limit = max(0.0, min(2500.0, ma)) / 1000.0

    def set_timeout(self, value, units):
        v = _num(value)
        self._timeout_ms = v * 1000.0 if units == SECONDS else v

    def get_timeout(self):
        return int(self._timeout_ms) if self._timeout_ms > 0 else 0

    def set_reversed(self, value):
        for d in self._devs():
            d.reversed = bool(value)

    def reset_position(self):
        _api()
        for d in self._devs():
            d.set_logical_pos(0.0)

    def is_done(self):
        _api()
        kind, target, start, end = self._move
        now = _now_ms()
        if kind == 0:
            return True
        if kind == 1:
            if abs(self._pos_raw() - target) <= 3.0:
                self._move = (0, 0, 0, 0)
                return True
            if self._timeout_ms > 0 and now - start >= self._timeout_ms:
                return True
            return now - start > 150 and abs(self._dev.logical_vel()) < 1.0
        if kind == 2:
            return now >= end
        return abs(self._dev.logical_vel()) < 1.0

    def is_spinning(self):
        _api()
        return abs(self._dev.logical_vel()) >= 1.0

    # --- readings (first motor for a group, like the firmware)
    def position(self, units=DEGREES):
        _api()
        p = self._dev.logical_pos()
        if units == TURNS:
            return _f(p / 360.0)
        return _f(p)

    def velocity(self, units=RPM):
        _api()
        rpm = self._dev.logical_vel()
        if units == PERCENT:
            return _f(rpm / (self._dev.free_rpm / 100.0))
        if units == DPS:
            return _f(rpm * 6.0)
        return _f(rpm)

    def current(self, units=AMPS):
        _api()
        a = abs(self._dev.current)
        return _f(a / 2.5 * 100.0 if units == PERCENT else a)

    def power(self, units=WATT):
        _api()
        return _f(self._dev.power_w())

    def torque(self, units=NM):
        _api()
        nm = self._dev.torque_nm()
        if units == INLB:
            return _f(nm * 8.8507)
        return _f(nm)

    def efficiency(self, units=PERCENT):
        _api()
        return _f(self._dev.efficiency())

    def temperature(self, units=CELSIUS):
        _api()
        c = self._dev.temp_c
        if units == CELSIUS:
            return int(round(c))
        if units == FAHRENHEIT:
            return int(round(c * 1.8 + 32.0))
        if units == PERCENT:
            return int(round(max(0.0, min(100.0, (c - 20.0) * 2.0))))
        raise ValueError("Invalid argument type")

    def installed(self):
        _api()
        return self._dev.installed


@_mp_name("motorgroup")
class MotorGroup(Motor):
    def __init__(self, *motors):
        if not motors:
            raise TypeError("MotorGroup needs at least one motor")
        for m in motors:
            if not isinstance(m, Motor) or isinstance(m, MotorGroup):
                raise TypeError("MotorGroup takes Motor objects")
        self._motors = list(motors)
        self._dev = motors[0]._dev
        self._port = motors[0]._port
        self._velocity = 50.0
        self._vunits = PERCENT
        self._stopping = BRAKE
        self._timeout_ms = -1.0
        self._gen = 0
        self._deadline = None
        self._move = (0, 0.0, 0.0, 0.0)
        _MOTOR_OBJS.append(self)

    def __repr__(self):
        return "<motorgroup object>"

    def _devs(self):
        return [m._dev for m in self._motors]

    def _wait_position(self, target):
        start = _now_ms()
        while abs(self._pos_raw() - target) > 3.0:
            if _now_ms() - start > 150 and abs(self._dev.logical_vel()) < 1.0:
                break
            if self._timeout_ms > 0 and _now_ms() - start >= self._timeout_ms:
                self._brake_all(None)
                break
            _sleep_ms(10)

    def spin_for(self, direction, value, units=DEGREES, velocity=601, units_v=RPM, wait=True):
        # Each motor moves relative to its own position, like PROS move_relative on a group.
        return Motor.spin_for(self, direction, value, units, velocity, units_v, wait)

    def count(self):
        return len(self._motors)

    @property
    def installed(self):
        raise AttributeError("'motorgroup' object has no attribute 'installed'")


# --------------------------------------------------------------------------- drivetrain
@_mp_name("drivetrain")
class DriveTrain:
    def __init__(self, left, right, wheel_travel=300.0, track_width=320.0, wheel_base=320.0, units=MM, gear_ratio=1.0):
        for side in (left, right):
            if not isinstance(side, Motor):
                raise TypeError("drivetrain sides must be Motor or MotorGroup")
        if min(wheel_travel, track_width, wheel_base, gear_ratio) <= 0:
            raise ValueError("drivetrain dimensions and gear ratio must be positive")
        scale = {MM: 1.0, INCHES: 25.4, CM: 10.0}
        if units not in scale:
            raise ValueError("Unsupported drivetrain distance unit")
        self._l = left._devs()
        self._r = right._devs()
        self._travel = _num(wheel_travel) * scale[units]
        self._track = _num(track_width) * scale[units]
        self._ratio = _num(gear_ratio)
        self._drive_v, self._drive_u = 50.0, PERCENT
        self._turn_v, self._turn_u = 50.0, PERCENT
        self._stopping = BRAKE
        self._timeout = -1.0
        self._target = None
        self._continuous = False
        self._lo = self._avg_pos(self._l)
        self._ro = self._avg_pos(self._r)
        self._heading_off = 0.0
        self._rotation_off = 0.0
        if _W.drive_left and set(abs(p) for p in _W.drive_left) != set(d.port for d in self._l):
            _W.warn_once("dt-left", "DriveTrain left side uses ports %s but the robot config says %s" % (
                [d.port for d in self._l], [abs(p) for p in _W.drive_left]))
        if _W.drive_right and set(abs(p) for p in _W.drive_right) != set(d.port for d in self._r):
            _W.warn_once("dt-right", "DriveTrain right side uses ports %s but the robot config says %s" % (
                [d.port for d in self._r], [abs(p) for p in _W.drive_right]))

    @staticmethod
    def _avg_pos(devs):
        return devs[0].logical_pos()

    def _max_rpm(self, devs):
        return devs[0].free_rpm

    def _rpm(self, devs, v, u):
        if u == RPM:
            return round(v)
        if u == PERCENT:
            return round(self._max_rpm(devs) * v / 100.0)
        if u == DPS:
            return round(v / 6.0)
        if u == VOLT:
            return round(self._max_rpm(devs) * v / 12.0)
        raise ValueError("Drivetrain velocity must be specified in RPM, percent, or DPS")

    def _command(self, devs, v, u):
        for d in devs:
            if u == VOLT:
                d.move_voltage(v)
            else:
                d.move_velocity(self._rpm(devs, v, u))

    def _deg_for(self, mm):
        return mm * 360.0 * self._ratio / self._travel

    def _move_relative(self, ldeg, rdeg, v, u, wait):
        lt = self._avg_pos(self._l) + ldeg
        rt = self._avg_pos(self._r) + rdeg
        self._target = (lt, rt)
        self._continuous = False
        rl = abs(self._rpm(self._l, v, u))
        rr = abs(self._rpm(self._r, v, u))
        for d in self._l:
            d.move_relative(ldeg, rl)
        for d in self._r:
            d.move_relative(rdeg, rr)
        if wait:
            start = _now_ms()
            while not self._reached():
                if self._timeout >= 0 and _now_ms() - start >= self._timeout:
                    self.stop()
                    return
                _sleep_ms(5)
            self._target = None

    def _reached(self):
        if self._target is None:
            return True
        lt, rt = self._target
        return abs(self._avg_pos(self._l) - lt) <= 3.0 and abs(self._avg_pos(self._r) - rt) <= 3.0

    def drive(self, direction, velocity=-1, units=PERCENT):
        _api()
        v, u = (self._drive_v, self._drive_u) if velocity < 0 else (_num(velocity), units)
        if direction == REVERSE:
            v = -v
        self._target, self._continuous = None, True
        self._command(self._l, v, u)
        self._command(self._r, v, u)

    def drive_for(self, direction, distance, units=MM, velocity=-1, units_v=PERCENT, wait=True):
        _api()
        v, u = (self._drive_v, self._drive_u) if velocity < 0 else (_num(velocity), units_v)
        mm = _num(distance) * {MM: 1.0, INCHES: 25.4, CM: 10.0}.get(units, 1.0)
        if direction == REVERSE:
            mm = -mm
        deg = self._deg_for(mm)
        self._move_relative(deg, deg, v, u, wait)

    def turn(self, direction, velocity=-1, units=PERCENT):
        _api()
        v, u = (self._turn_v, self._turn_u) if velocity < 0 else (_num(velocity), units)
        s = 1.0 if direction == RIGHT else -1.0
        self._target, self._continuous = None, True
        self._command(self._l, s * v, u)
        self._command(self._r, -s * v, u)

    def turn_for(self, direction, angle, units=DEGREES, velocity=-1, units_v=PERCENT, wait=True):
        _api()
        v, u = (self._turn_v, self._turn_u) if velocity < 0 else (_num(velocity), units_v)
        deg = _angle_deg(_num(angle), units)
        s = 1.0 if direction == RIGHT else -1.0
        wheel_mm = s * math.pi * self._track * deg / 360.0
        md = self._deg_for(wheel_mm)
        self._move_relative(md, -md, v, u, wait)

    def turn_to_heading(self, heading, units=DEGREES, velocity=-1, units_v=PERCENT, wait=True):
        target = _angle_deg(_num(heading), units) % 360.0
        delta = target - self.heading()
        if delta > 180:
            delta -= 360
        elif delta < -180:
            delta += 360
        self.turn_for(RIGHT if delta >= 0 else LEFT, abs(delta), DEGREES, velocity, units_v, wait)

    def turn_to_rotation(self, rotation, units=DEGREES, velocity=-1, units_v=PERCENT, wait=True):
        delta = _angle_deg(_num(rotation), units) - self.rotation()
        self.turn_for(RIGHT if delta >= 0 else LEFT, abs(delta), DEGREES, velocity, units_v, wait)

    def stop(self, mode=-1):
        _api()
        m = self._stopping if mode == -1 else _int(mode)
        for d in self._l + self._r:
            d.brake(m)
        self._target, self._continuous = None, False

    def set_drive_velocity(self, velocity, units=PERCENT):
        self._drive_v, self._drive_u = _num(velocity), units

    def set_turn_velocity(self, velocity, units=PERCENT):
        self._turn_v, self._turn_u = _num(velocity), units

    def set_stopping(self, mode):
        self._stopping = _int(mode)

    def set_timeout(self, value, units=MSEC):
        v = _num(value)
        self._timeout = -1.0 if v <= 0 else (v * 1000.0 if units == SECONDS else v)

    def get_timeout(self):
        return -1 if self._timeout < 0 else int(self._timeout)

    def _raw_rotation(self):
        ld = self._avg_pos(self._l) - self._lo
        rd = self._avg_pos(self._r) - self._ro
        return (ld - rd) * self._travel / (2.0 * math.pi * self._track * self._ratio)

    def set_heading(self, value, units=DEGREES):
        self._heading_off = _angle_deg(_num(value), units) - self._raw_rotation()

    def set_rotation(self, value, units=DEGREES):
        self._rotation_off = _angle_deg(_num(value), units) - self._raw_rotation()
        self._heading_off = self._rotation_off

    def heading(self, units=DEGREES):
        _api()
        d = (self._raw_rotation() + self._heading_off) % 360.0
        return _f(d / 360.0 if units == TURNS else d)

    def rotation(self, units=DEGREES):
        _api()
        d = self._raw_rotation() + self._rotation_off
        return _f(d / 360.0 if units == TURNS else d)

    def velocity(self, units=RPM):
        _api()
        rpm = (self._l[0].logical_vel() + self._r[0].logical_vel()) / 2.0
        if units == DPS:
            return _f(rpm * 6)
        if units == PERCENT:
            return _f(rpm * 100.0 / self._l[0].free_rpm)
        return _f(rpm)

    def is_done(self):
        _api()
        if self._target is not None:
            if not self._reached():
                return False
            self._target = None
            return True
        return not self._continuous

    def is_moving(self):
        _api()
        if self._target is not None:
            return not self._reached()
        return self._continuous or abs(self._l[0].vel) >= 1 or abs(self._r[0].vel) >= 1


# --------------------------------------------------------------------------- smart sensors
def _watch(getter, cb, arg, delta):
    _CB.watch.append((getter, [None], cb, arg, delta))


@_mp_name("rotation")
class Rotation:
    def __init__(self, port, reverse=False):
        self._dev = _W.rotation(_int(port))
        self._dev.reversed = bool(reverse)
        if self._dev.tracking is None:
            _W.warn_once(("rot", self._dev.port), "Rotation sensor on PORT%d has no 'tracking' entry in the robot config, so it always reads 0" % self._dev.port)

    def set_position(self, value, units=DEGREES):
        _api()
        self._dev.set_position(_angle_deg(_num(value), units))

    def angle(self, units=DEGREES):
        _api()
        a = self._dev.position() % 360.0
        return _f(a / 360.0 if units == TURNS else a)

    def position(self, units=DEGREES):
        _api()
        p = self._dev.position()
        return _f(p / 360.0 if units == TURNS else p)

    def velocity(self, units=RPM):
        _api()
        rpm = self._dev.rpm * (-1.0 if self._dev.reversed else 1.0)
        return _f(rpm * 6 if units == DPS else rpm)

    def reset_position(self):
        _api()
        self._dev.set_position(0.0)

    def set_reversed(self, value):
        p = self._dev.position()
        self._dev.reversed = bool(value)
        self._dev.set_position(p)

    def changed(self, callback, arg=None):
        _watch(lambda: self._dev.position(), callback, arg, 1.0)

    def installed(self):
        return True


@_mp_name("inertial")
class Inertial:
    def __init__(self, port=None):
        self._dev = _W.inertial(_int(port) if port is not None else 0)
        self._turn = RIGHT

    def _raw(self):
        r = _W_rotation()
        return -r if self._turn == LEFT else r

    def _calibrating(self):
        return self._dev.calibrating_until >= 0

    def heading(self, units=DEGREES):
        _api()
        if self._calibrating():
            return _f(0.0)
        h = (self._raw() + self._dev.heading_offset) % 360.0
        return _f(h / 360.0 if units == TURNS else h)

    def rotation(self, units=DEGREES):
        _api()
        if self._calibrating():
            return _f(0.0)
        r = self._raw() + self._dev.rotation_offset
        return _f(r / 360.0 if units == TURNS else r)

    def gyro_rate(self, axis, units=DPS):
        _api()
        if axis not in (XAXIS, YAXIS, ZAXIS):
            raise ValueError("axis must be XAXIS, YAXIS, or ZAXIS")
        v = {XAXIS: 0.0, YAXIS: 0.0, ZAXIS: _W.omega}[axis]
        return _f(v / 6.0 if units == RPM else v)

    def orientation(self, axis, units=DEGREES):
        _api()
        if axis == YAW:
            y = (self._raw() + self._dev.heading_offset + 180.0) % 360.0 - 180.0
            return _f(y)
        return _f(0.0)

    def acceleration(self, axis):
        _api()
        i = {XAXIS: 0, YAXIS: 1, ZAXIS: 2}.get(axis)
        if i is None:
            raise ValueError("axis must be XAXIS, YAXIS, or ZAXIS")
        return _f(self._dev.accel[i])

    def set_heading(self, value, units=DEGREES):
        _api()
        self._dev.heading_offset = _angle_deg(_num(value), units) - self._raw()

    def set_rotation(self, value, units=DEGREES):
        _api()
        self._dev.rotation_offset = _angle_deg(_num(value), units) - self._raw()

    def reset_heading(self):
        self.set_heading(0)

    def reset_rotation(self):
        self.set_rotation(0)

    def calibrate(self):
        _api()
        self._dev.calibrating_until = _now_ms() + float(_CFG.get("imu_calibration_ms", 2000))

    def is_calibrating(self):
        _api()
        return self._calibrating()

    def changed(self, callback, arg=None):
        _watch(lambda: self._raw(), callback, arg, 1.0)

    def collision(self, callback, arg=None):
        _W.warn_once("collision", "Inertial.collision() callbacks are registered but never fire in the simulator")

    def set_turn_type(self, turntype):
        self._turn = _int(turntype)

    def get_turn_type(self):
        return self._turn

    def installed(self):
        return True


_COLOR_INT = {"none": BLACK, "black": BLACK, "white": WHITE, "red": RED, "green": GREEN, "blue": BLUE,
              "yellow": YELLOW, "orange": ORANGE, "purple": PURPLE, "cyan": CYAN}
_COLOR_HUE = {"red": 0, "orange": 30, "yellow": 60, "green": 120, "cyan": 180, "blue": 240,
              "purple": 280, "white": 0, "black": 0, "none": 0}


@_mp_name("optical")
class Optical:
    def __init__(self, port):
        self._dev = _W.optical(_int(port))

    def set_light(self, state):
        _api()
        self._dev.light_on = bool(state == ON or state is True)

    def set_light_power(self, value, units=PERCENT):
        _api()
        self._dev.light_power = _num(value)

    def _near(self):
        return self._dev.color != "none" or self._dev.proximity > 100

    def is_near_object(self):
        _api()
        return self._near()

    def color(self):
        _api()
        return _COLOR_INT.get(self._dev.color, BLACK)

    def brightness(self, readraw=False):
        _api()
        return _f(0.0 if self._dev.color in ("none", "black") else 60.0)

    def hue(self):
        _api()
        return _f(float(_COLOR_HUE.get(self._dev.color, 0)))

    def object_detected(self, callback, arg=None):
        _watch(lambda: 1.0 if self._near() else 0.0, lambda *a: self._near() and callback(*a), arg, 1.0)

    def object_lost(self, callback, arg=None):
        _watch(lambda: 1.0 if self._near() else 0.0, lambda *a: (not self._near()) and callback(*a), arg, 1.0)


@_mp_name("distance")
class Distance:
    def __init__(self, port):
        self._dev = _W.distance(_int(port))

    def object_distance(self, units=MM):
        _api()
        mm = self._dev.last
        if units == INCHES:
            return _f(mm / 25.4)
        if units == CM:
            return _f(mm / 10.0)
        return _f(mm)

    def object_velocity(self):
        _api()
        return _f(self._dev.velocity)

    def object_size(self):
        _api()
        return NONE if self._dev.last >= 9000 else MEDIUM

    def is_object_detected(self):
        _api()
        return self._dev.last < 9000

    def changed(self, callback, arg=None):
        _watch(lambda: self._dev.last, callback, arg, 5.0)


@_mp_name("gps")
class Gps:
    def __init__(self, port, origin_x=0, origin_y=0, units=MM, heading_offset=0, *args):
        self._dev = _W.gps_dev(_int(port))

    def set_origin(self, x=0, y=0, units=MM):
        self._dev.origin = (_num(x), _num(y))

    def set_location(self, *args, **kw):
        _W.warn_once("gps-set", "Gps.set_location() is ignored by the simulator")

    def x_position(self, units=MM):
        _api()
        return _f(_W.x - self._dev.origin[0])

    def y_position(self, units=MM):
        _api()
        return _f(_W.y - self._dev.origin[1])

    def heading(self, units=DEGREES):
        _api()
        return _f(_W.heading)

    def acceleration(self, axis):
        _api()
        return _f(0.0)

    def gyro_rate(self, axis, units=DPS):
        _api()
        return _f(_W.omega if axis == ZAXIS else 0.0)

    def orientation(self, axis, units=DEGREES):
        _api()
        return _f(0.0)

    def changed(self, callback, arg=None):
        _watch(lambda: _W.x + _W.y, callback, arg, 5.0)


# --------------------------------------------------------------------------- 3-wire
def _adi_letter(port):
    if isinstance(port, _ThreeWirePort):
        return port.letter
    raise TypeError("expected a brain.three_wire_port.<a-h> port")


@_mp_name("digitalout")
class DigitalOut:
    def __init__(self, port):
        self._l = _adi_letter(port)
        _W.adi_out.setdefault(self._l, False)

    def set(self, value):
        _api()
        _W.adi_out[self._l] = bool(value)

    def value(self):
        _api()
        return 1 if _W.adi_out.get(self._l) else 0


@_mp_name("pneumatics")
class Pneumatics(DigitalOut):
    def open(self):
        self.set(True)

    def close(self):
        self.set(False)


class _AdiInput:
    def __init__(self, port):
        self._l = _adi_letter(port)
        _W.adi_in.setdefault(self._l, False)

    def value(self):
        _api()
        return 1 if _W.adi_in.get(self._l) else 0

    def pressing(self):
        _api()
        return bool(_W.adi_in.get(self._l))

    def pressed(self, callback, arg=None):
        _CB.adi.append((self._l, "pressed", callback, arg))

    def released(self, callback, arg=None):
        _CB.adi.append((self._l, "released", callback, arg))


DigitalIn = _mp_name("digitalin")(type("DigitalIn", (_AdiInput,), {}))
Limit = _mp_name("limit")(type("Limit", (_AdiInput,), {}))
Bumper = _mp_name("bumper")(type("Bumper", (_AdiInput,), {}))


class _Unsimulated:
    _kind = "device"

    def __init__(self, *args, **kw):
        _W.warn_once(("unsim", self._kind), "%s is not simulated: every reading is 0" % self._kind)

    def __getattr__(self, name):
        if name.startswith("_"):
            raise AttributeError(name)

        def method(*args, **kw):
            _api()
            return 0
        return method


def _unsim(name):
    cls = type(name, (_Unsimulated,), {"_kind": name})
    return _mp_name(name.lower())(cls)


AnalogIn = _unsim("AnalogIn")
Encoder = _unsim("Encoder")
Gyro = _unsim("Gyro")
Led = _unsim("Led")
Light = _unsim("Light")
Line = _unsim("Line")
ObjectDetector = _unsim("ObjectDetector")
Potentiometer = _unsim("Potentiometer")
PotentiometerV2 = _unsim("PotentiometerV2")
Pwm = _unsim("Pwm")
Sonar = _unsim("Sonar")
Accelerometer = _unsim("Accelerometer")
AddressableLed = _unsim("AddressableLed")


# --------------------------------------------------------------------------- links
@_mp_name("messagelink")
class MessageLink:
    def __init__(self, port, name="", linktype=100, wired=False):
        _W.warn_once("vexlink", "VEXlink radio is not simulated: is_linked() is False and nothing is received")

    def is_linked(self):
        _api()
        return False

    def send(self, *args):
        _api()
        return 0

    def receive(self, *args):
        _api()
        return None


@_mp_name("seriallink")
class SerialLink(MessageLink):
    pass


# Names the firmware's `vex` module exports (from vex_module.c). Nothing else.
__all__ = [
    "wait", "abs", "Competition", "Motor", "MotorGroup", "DriveTrain", "MessageLink", "SerialLink",
    "Timer", "Thread", "Event", "Brain", "Controller", "Rotation", "Inertial", "Optical", "Distance",
    "Gps", "DigitalOut", "AnalogIn", "Bumper", "DigitalIn", "Encoder", "Gyro", "Led", "Light", "Limit",
    "Line", "ObjectDetector", "Potentiometer", "PotentiometerV2", "Pwm", "Sonar", "Accelerometer",
    "AddressableLed", "Ports", "VelocityUnits", "AngleUnits", "FontType", "AxisType", "TurnType",
    "LedStateType", "ObjectSizeType", "Color", "DistanceUnits", "AnalogUnits", "GearSetting",
    "VexlinkType", "OrientationType", "CurrentUnits", "PowerUnits", "TemperatureUnits", "TorqueUnits",
    "TimeUnits", "RotationUnits", "VoltageUnits", "PercentUnits", "DirectionType", "BrakeType",
    "Pneumatics", "MV", "RATIO_6_1", "RATIO_18_1", "RATIO_36_1", "PRIMARY", "PARTNER", "COAST",
    "BRAKE", "HOLD", "PERCENT", "RPM", "VOLT", "DPS", "FORWARD", "REVERSE", "DEGREES", "TURNS",
    "NM", "INLB", "AMPS", "WATT", "CELSIUS", "FAHRENHEIT", "SECONDS", "MSEC", "MASTER", "XAXIS",
    "YAXIS", "ZAXIS", "PITCH", "ROLL", "YAW", "RIGHT", "LEFT", "ON", "OFF", "NONE", "SMALL",
    "MEDIUM", "LARGE", "MM", "INCHES", "CM", "BLACK", "WHITE", "RED", "GREEN", "BLUE", "YELLOW",
    "ORANGE", "PURPLE", "CYAN", "TRANSPARENT",
] + ["PORT%d" % _i for _i in range(1, 23)]
