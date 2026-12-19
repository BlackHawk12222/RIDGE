"""Xbox-style gamepad input on Windows through XInput (ctypes, nothing to install).

Mapping to the V5 controller:
  left stick  -> axis4 (x) / axis3 (y)      right stick -> axis1 (x) / axis2 (y)
  LB / LT     -> L1 / L2                    RB / RT     -> R1 / R2
  A B X Y     -> A B X Y                    D-pad       -> Up Down Left Right
On other systems, or with no pad plugged in, poll() returns None.
"""

import ctypes
import sys


class _GAMEPAD(ctypes.Structure):
    _fields_ = [("wButtons", ctypes.c_ushort), ("bLeftTrigger", ctypes.c_ubyte),
                ("bRightTrigger", ctypes.c_ubyte), ("sThumbLX", ctypes.c_short),
                ("sThumbLY", ctypes.c_short), ("sThumbRX", ctypes.c_short),
                ("sThumbRY", ctypes.c_short)]


class _STATE(ctypes.Structure):
    _fields_ = [("dwPacketNumber", ctypes.c_uint), ("Gamepad", _GAMEPAD)]


_BUTTONS = {
    0x0001: "buttonUp", 0x0002: "buttonDown", 0x0004: "buttonLeft", 0x0008: "buttonRight",
    0x0100: "buttonL1", 0x0200: "buttonR1",
    0x1000: "buttonA", 0x2000: "buttonB", 0x4000: "buttonX", 0x8000: "buttonY",
}


class Gamepad:
    def __init__(self, index=0, deadzone=0.08):
        self.index = index
        self.deadzone = deadzone
        self.dll = None
        if sys.platform == "win32":
            for name in ("xinput1_4", "xinput1_3", "xinput9_1_0"):
                try:
                    self.dll = getattr(ctypes.windll, name)
                    break
                except (OSError, AttributeError):
                    continue

    @property
    def available(self):
        return self.dll is not None

    def _axis(self, raw):
        v = max(-1.0, raw / 32767.0)
        if abs(v) < self.deadzone:
            return 0
        return int(round(v * 100))

    def poll(self):
        """Controller values as {name: value}, or None when no pad is connected."""
        if self.dll is None:
            return None
        st = _STATE()
        if self.dll.XInputGetState(self.index, ctypes.byref(st)) != 0:
            return None
        g = st.Gamepad
        out = {"axis4": self._axis(g.sThumbLX), "axis3": self._axis(g.sThumbLY),
               "axis1": self._axis(g.sThumbRX), "axis2": self._axis(g.sThumbRY)}
        for bit, name in _BUTTONS.items():
            out[name] = bool(g.wButtons & bit)
        out["buttonL2"] = g.bLeftTrigger > 60
        out["buttonR2"] = g.bRightTrigger > 60
        return out
