"""Auto Configuration Package. Call start() and fill inputs."""

from .ASAP import *
from .CLEARv2 import *
from vex import *
import sys

# Filler function.
def _none():
    pass

brain=Brain()
cla: Thread

if not brain.sdcard.exists("ACPv1/Config/ACPv1config.txt"):
    brain.sdcard.savefile("ACPv1/Config/ACPv1config.txt")

# Devices found by start(). Kept as the real objects, so the driver never has to
# eval() names back out of the config file (which ran in the wrong scope and
# crashed with a SyntaxError on eval("") when a device wasn't found).
_ACP = {}

def _error_to_sd(filename, e):
    """Writes the exception text to the SD card and the console."""
    import uio
    brain.sdcard.savefile(filename)
    exeption_string=uio.StringIO(500)
    sys.print_exception(e, exeption_string)  # type: ignore
    print(exeption_string.getvalue())
    brain.sdcard.appendfile(filename, bytearray("<System ERROR> Python Runtime Error. \n %s "%(exeption_string.getvalue()), "utf-8"))
    del exeption_string, uio

# Function for the driver control.
def ACP_driver():

    print("Driver function called")

    if not _ACP:
        raise RuntimeError("ACPv1: start() has not run, no devices found.")

    LeftMotors = _ACP["LeftMotors"]
    RightMotors = _ACP["RightMotors"]
    controller = _ACP["controller"]
    XOdom = _ACP["XOdom"]
    YOdom = _ACP["YOdom"]          # None when no horizontal tracking wheel is found.
    inertial = _ACP["inertial"]

    if not LeftMotors or not RightMotors:
        raise RuntimeError("ACPv1: no Left/Right motors found. Motor names need 'Left'/'left' or 'Right'/'right'.")
    if controller is None:
        raise RuntimeError("ACPv1: no controller found.")
    if XOdom is None:
        raise RuntimeError("ACPv1: no Xodom rotation sensor found. Name it Xodom, XOdom or xodom.")
    if inertial is None:
        raise RuntimeError("ACPv1: no Inertial sensor found in main.py.")
    if not inertial.installed():
        raise RuntimeError("ACPv1: Inertial sensor '%s' is not plugged in (check its port)." % _ACP["names"]["inertial"])

    # Calibration starts in start(); only wait here if it hasn't finished yet.
    while inertial.is_calibrating():
        wait(20, MSEC)

    print("Variable selection suscessful, starting ASAP with vars %s"%(_ACP["names"]))

    Start(LeftMotors, RightMotors, _ACP["GearRatio"], _ACP["Wheelsize_MM"], _ACP["MotorMax_RPM"], controller, XOdom, _ACP["OdomWheelSize_MM"], _ACP["StickType"], inertial, YOdom)

def _match(name, options):
    name = name.lower()
    for opt in options:
        if opt in name:
            return True
    return False

# Primary start method for the ACPv1 package. Call this in main.py to start the package.
def start(GearRatio, Wheelsize_MM, MotorMax_RPM, OdomWheelSize_MM, StickType="Tank", AtonFunc=_none) -> Competition:
    global comp, cla

    ObjList=dir()  # Get a list of all objects in the current scope (main.py's names on the brain).

    # Device objects, plus their names for the config file and printouts.
    # Locals start with "_acp_" so eval() can never pick up one of these instead of
    # the device in main.py with the same name (e.g. a local called inertial).
    _acp_right = []
    _acp_left = []
    _acp_names = {"LeftMotors": [], "RightMotors": [], "controller": "", "XOdom": "", "YOdom": "", "inertial": ""}
    _acp_controller = None
    _acp_inertial = None
    _acp_xodom = None
    _acp_yodom = None

    # Auto finds the motors, controller, Inertial, and odometry sensors by their class,
    # not by the class's printed name (which differs between VEXos versions).
    for _acp_item in ObjList:
        try:
            _acp_obj=eval(_acp_item)
        except Exception:
            continue

        if isinstance(_acp_obj, Controller):
            if "interface" in _acp_item.lower():
                Thread(CLEARv2.ControllerInterface.start, [_acp_obj])  # type: ignore
            elif _acp_controller is None:
                _acp_controller=_acp_obj
                _acp_names["controller"]=_acp_item
        elif isinstance(_acp_obj, Motor):
            if "right" in _acp_item.lower():
                _acp_right.append(_acp_obj)
                _acp_names["RightMotors"].append(_acp_item)
            elif "left" in _acp_item.lower():
                _acp_left.append(_acp_obj)
                _acp_names["LeftMotors"].append(_acp_item)
        elif isinstance(_acp_obj, Rotation):
            if _match(_acp_item, ("xodom", "vertical", "vertiacal")):
                _acp_xodom=_acp_obj
                _acp_names["XOdom"]=_acp_item
            elif _match(_acp_item, ("yodom", "horizontal", "horzontal")):
                _acp_yodom=_acp_obj
                _acp_names["YOdom"]=_acp_item
        elif isinstance(_acp_obj, Inertial):
            _acp_inertial=_acp_obj
            _acp_names["inertial"]=_acp_item

    print("ACPv1 found: %s"%(_acp_names))

    # Calibrate at program start (robot sitting still) instead of when driver control begins.
    if _acp_inertial is not None and _acp_inertial.installed():
        _acp_inertial.calibrate()

    _ACP.clear()
    _ACP.update({
        "LeftMotors": _acp_left, "RightMotors": _acp_right, "controller": _acp_controller,
        "XOdom": _acp_xodom, "YOdom": _acp_yodom, "inertial": _acp_inertial, "names": _acp_names,
        "GearRatio": float(GearRatio), "Wheelsize_MM": float(Wheelsize_MM), "MotorMax_RPM": int(MotorMax_RPM),
        "OdomWheelSize_MM": float(OdomWheelSize_MM), "StickType": str(StickType).strip(),
    })

    # Config file is kept as a record of what was found (the driver no longer reads it back).
    brain.sdcard.savefile("ACPv1/Config/ACPv1config.txt", bytearray("LeftMotors: %s\nRightMotors: %s\nGearRatio: %1.5f\nWheelsize_MM: %1.5f\nMotorMax_RPM: %d\ncontroller: %s\nXodom: %s\nOdomWheelSize_MM: %1.5f\nStickType: %s\ninertial: %s\nYOdom: %s"%(_acp_names["LeftMotors"], _acp_names["RightMotors"], GearRatio, Wheelsize_MM, MotorMax_RPM, _acp_names["controller"], _acp_names["XOdom"], OdomWheelSize_MM, StickType, _acp_names["inertial"], _acp_names["YOdom"]), "utf-8"))

    def ACP_driver_handle():
        try:
            ACP_driver()
        except Exception as e:
            _error_to_sd("ErrorACPDriver.txt", e)
            raise e

    # Start the driver control and the autonomous function.
    comp=Competition(ACP_driver_handle, AtonFunc)

    # Start the CLA thread for the CLEARv2 package.
    try:
        cla=CLEARv2.CLA.CLAStart()
    except Exception as e:
        _error_to_sd("ErrorCLA.txt", e)

    return comp

record = False

def _thread_handle_re(name, MainDict):
    CLEARv2.RE.recording.start(MainDict, name)

def start_recording(name, MainDict):
    global record
    record = True
    Thread(lambda: _thread_handle_re(name, MainDict))
    while record:
        wait(100, MSEC)

    CLEARv2.RE.recording.stop()
    CLEARv2.RE.Encode.execute(name)

def stop_recording():
    global record
    record = False

