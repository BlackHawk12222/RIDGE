# BrainSim: run RidgePy robot programs without a V5 brain

BrainSim runs the same `.py` files you put on the brain (`main_ridge.py`,
`main_clear.py`, the `ACPv1` library) on a Windows PC. It shows the brain
screen, a field with the robot driving around, a controller you can drive
from the keyboard, an Xbox pad or the mouse, every motor and sensor, and the
console. It needs nothing but Python.

It imitates **this team's firmware** (`RidgePy/`, PROS + MicroPython), not
VEXcode. When the brain would behave strangely, BrainSim does the same thing:
for example, `wait(5)` waits 5 seconds and `open("x.txt")` fails. You find
these problems on the PC instead of at a match.

## Setup (once)

1. Install Python from <https://www.python.org/downloads/>, version 3.11 or
   newer (tested with 3.11, 3.12 and 3.13). Keep "tcl/tk and IDLE" and the
   "py launcher" ticked. They are on by default.
2. Nothing else. BrainSim uses only what comes with Python.

## Start it

Double-click one of these in the `BrainSim` folder:

| File | What it opens |
|---|---|
| `Run RIDGE.bat` | the competition robot: `RidgePy/py/main_ridge.py` with `robots/ridge.json` |
| `Run ACP test.bat` | the ACPv1 test program: `RidgePy/py/main_clear.py` with `robots/acp_test.json` |
| `BrainSim.bat` | an empty window: choose a program and robot with the buttons |
| `Check programs.bat` | runs the scripted tests without a window and prints a report |

Or from a terminal in the `BrainSim` folder:

```bash
py -3 -m brainsim --robot robots\ridge.json
```

```bash
py -3 -m brainsim ..\RidgePy\py\main_test.py --robot robots\default.json
```

## The window

* **Brain screen**: 480×272, drawn exactly as the firmware does (fonts,
  colours, `render()` double buffering). Click it to touch it. When the
  program crashes, the error appears here just as on the brain; tap to close it.
* **Controller**: on the keyboard, `W/S` and `A/D` are the left stick
  (axis3 / axis4); `I/K` and `J/L` are the right stick (axis2 / axis1).
  `Q` is L1, `E` L2, `U` R1, `O` R2. The arrow keys are the D-pad. `1 2 3 4`
  are A B X Y. You can also drag the sticks with the mouse. An Xbox / XInput
  gamepad works on its own (the sticks map to the same sticks, LB/LT to L1/L2,
  RB/RT to R1/R2). The three-line controller screen sits under it. The
  dropdown picks whether you are driving the primary or the partner controller.
* **Competition switch**: Not connected / Disabled / Autonomous / Driver,
  plus "Field control". **Run match** plays 15 s of autonomous then 1:45 of
  driver control, like a field. **Skills auto** runs 60 s of autonomous.
* **Field**: a 12 ft field with 2 ft tiles, the robot and its path. Right-click
  to move the robot. `T` clears the path, and `Space` pauses.
* **Devices**: every motor (speed, position, current, temperature, last
  command) and sensor. Double-click to change what a sensor sees: the optical
  colour, a fixed distance-sensor reading, or a forced motor temperature (to
  test overheat code). The 3-wire boxes press limit switches and bumpers, and
  the labels under them show pneumatics and digital outputs.
* **Speed**: 0.25× to 4×, or "max". **Blank SD card on start** wipes the
  simulated SD card first, like a brand-new card. **Open SD folder** shows the
  files the program wrote.

## The simulated SD card

Each robot file names a folder that acts as the SD card, for example
`sdcard/ridge`. `/usd/` on the brain is that folder. The robot file also lists:

* `libraries`: folders the program can import from, as if they were on the
  card. The RIDGE and ACP robots use `RidgePy/py`, so `import ACPv1` picks up
  the repo's copy and edits are tested straight away.
* `folders`: folders that must exist on the card. The firmware cannot create
  folders, and `ACPv1` needs `ACPv1/Config` and `ACPv1/Data`, so make sure
  your real SD card has them too.

## Robot files (`robots/*.json`)

They describe the robot for the physics: which port has which motor and
cartridge, which motors are the drive (a negative port means that motor is
mounted backwards), wheel size, gear ratio (wheel turns per motor turn), track
width, where tracking wheels and distance sensors sit, and where the robot
starts. `robots/ridge.json` has notes explaining every value that was
estimated from the code. **Measure the real robot and correct these** and the
simulation gets closer to reality, especially `gear_ratio` and
`wheel_diameter_mm`.

Motors on a mechanism with hard stops (a lift or arm) can have `travel_deg`,
so the motor stops at the end of its travel as it does on the robot.

## Scenario files (`scenarios/*.json`): scripted tests

A scenario plays inputs at set times (in brain milliseconds):

```json
{
  "run_ms": 16000,
  "touch":      [{"t": 4000, "x": 150, "y": 150}],
  "controller": [{"t": 10000, "input": "axis3", "value": 100},
                 {"t": 12000, "input": "a", "value": 1}],
  "partner":    [{"t": 12000, "input": "r1", "value": 1}],
  "sensors":    [{"t": 5000, "port": 4, "color": "red"},
                 {"t": 6000, "port": 6, "distance_mm": 120},
                 {"t": 7000, "adi": "a", "value": 1}],
  "competition":[{"t": 1000, "mode": "auton", "field": true},
                 {"t": 16000, "mode": "driver"}]
}
```

Load one with the **Scenario...** button, or run it with no window. The
program runs as fast as the PC can, then a report is printed: robot position,
motors, screen text, notes and errors. The exit code is 1 if the program
crashed.

```bash
py -3 -m brainsim --headless --robot robots\ridge.json --scenario scenarios\ridge_auto.json
```

Other options: `--ms 30000` sets how long to run, `--fresh-sd` starts with a
blank card, `--no-sd` runs with no card, `--competition disabled --field`
sets the competition switch at power-on, and `-q` stops the console being
echoed.

## How close to the real brain is it?

These parts are taken from the firmware source in `RidgePy/` and should match:

* **Threads**: one runs at a time and they swap at `wait()`, like the
  firmware's MicroPython lock. A loop with no `wait()` hogs the brain, and
  BrainSim warns you about it.
* **The `vex` module**: every class, method, default and constant, including
  the odd ones listed next.
  * `wait(x)` with no unit is **seconds**.
  * `spin()` with no unit is RPM.
  * `stop()` brakes.
  * Motor groups report their first motor.
  * `timer.time()` is whole milliseconds.
  * `print_at`'s 4th argument must be a string.
  * `loadfile` of a missing file raises `OSError`.
  * `savefile` will not create folders.
* **Competition**: with no switch, PROS starts *driver control* as soon as
  `Competition(...)` is created. With a switch, the robot starts disabled.
  Changing mode stops the previous mode's thread.
* **MicroPython rules**:
  * `dir()` / `eval()` inside a function see the main script's variables. ACPv1
    relies on this.
  * Only `/usd/...` paths reach the SD card.
  * Floats print with 32-bit precision (`-81.19078`).
  * Only modules that exist on the brain can be imported.

These are estimates, and real results will differ:

* **Physics**: motor speed and torque curves, robot mass, wheel slip, battery
  sag. Use BrainSim to find logic bugs and to see roughly what happens, not to
  tune PID numbers. A program that drives straight here can still drift on
  carpet.
* **Speed**: maths runs in 64-bit on the PC but in 32-bit on the brain. A
  program's speed on the PC is only roughly the brain's speed. Each `vex` call
  is counted as 5 µs.
* **Not simulated**: the vision and AI vision sensors, VEXlink radio
  (`is_linked()` is always False), the 3-wire encoders, potentiometers and line
  trackers (these read 0 and print a note), and images on the screen (a box is
  drawn in their place).

## What BrainSim found in the current code

These came from running the repo's programs in BrainSim. Each one would also
happen on the real brain.

1. **`RidgePy/py/main.py` is the firmware speed benchmark, not the robot
   program.** `tools/pack_py.py` builds `py/main.py` into the firmware, so a
   freshly flashed brain runs the benchmark. `main_ridge.py` has to be copied
   to `main.py` (or `pack_py.py` changed) before a build meant for matches.
2. **Driver control starts twice.** `main_ridge.py` line 1012 creates
   `Competition(driver, auto)`. With no field switch, that starts `driver()`
   right away, and `driver()` starts the autoloader and `TankDrive`. Then
   lines 1028–1030 start them again. Two `TankDrive` loops and two
   `autoload` loops run at once and fight over the motors. The report shows
   "threads started more than once: autoload x2". Pick one place to start
   them, preferably only `driver()`.
3. **The ACP choice is never used.** `UseACP` is checked at line 1015, right
   after `prog_setup` starts in its own thread and long before anyone has
   tapped "use ACP?", so it is always `False` there.
4. **Autonomous drives about 40% of the distance it should.** `DriveTrain(...,
   319.19, 330.2, 254, MM, 0.75)` says the wheels travel 319 mm per turn
   (that is a 4" wheel), but the robot description elsewhere (`ACPv1.start(...,
   Wheelsize_MM=69.85)`) says 2.75" wheels. With 2.75" wheels and a 0.75
   ratio, `drive_for(REVERSE, 500, MM)` moved about 200 mm and `turn_for(RIGHT,
   90)` turned about 31°. Check the real wheel size and the meaning of the
   0.75 ratio (motor turns per wheel turn, or the reverse), then fix
   `robots/ridge.json` and the `DriveTrain` line together.
5. **Odometry Y runs backwards.** `main_ridge.py` line 568, `PosY = PosY + -1
   *Change_y`: driving forward makes the Y position go down. This is fine if it
   is intended, but `X` is not flipped.
6. **ACPv1 file paths without `/usd/` fail on the brain.** `open()` on the
   brain is passed straight to the C library. Only paths starting with
   `/usd/` reach the SD card.
   * `ACPv1/CLEARv2/CLA.py` uses `open("Log.csv")` at lines 878, 1328, 1338,
     1410 and 1420, and `open("ACPv1/Data/loghistory.txt")` at 1388, 1406 and
     1440. Line 878 runs at import whenever a `Log.csv` already exists, and
     the `auto_start` thread crashes at line 1440 on every boot.
   * `ACPv1/PIDC.py` line 122 (`open(self.filename, "wb")`) cannot save tuning
     results.
   * Fix: add `"/usd/"` in front of each of these paths. `brain.sdcard.*`
     calls already add it themselves.
7. **`ACPv1.start()` crashes when `Log.csv` exists**: `AttributeError: module
   'ACPv1.CLEARv2.CLA' has no attribute 'CLAStart'`. This follows from item 6:
   CLA's import fails halfway through, so `CLAStart` is never defined.
8. **A brand-new SD card makes `import ACPv1` crash**, because `ACPv1/Config`
   and `ACPv1/Data` do not exist and the firmware cannot create folders. Create
   them on every card.
9. **`wait(100 - ...)` in `CLA.py` line 1558 waits about 100 seconds**, not
    100 ms. With no unit, `wait` uses seconds on this firmware. Add `MSEC`.
10. **`ACPv1/General/Interface.py` lines 22, 31 and 42**:
    `print_at(Text, x, y, True)` passes `True` as the separator. The firmware
    raises `TypeError` there. Use `opaque=True` if that was the intent.
11. The `ACPv1` folders under `RidgePy/py`, `Old Code` and `V5Sim` are
    different versions of the library. Make sure the SD card has the one you
    tested.

## Files

```
BrainSim/
  brainsim/        the simulator (pure Python)
    kernel.py      brain time and thread switching
    world.py       motors, sensors, drivetrain physics, field
    vexapi.py      the `vex` module as the firmware provides it
    compat.py      MicroPython behaviour: imports, open(), dir(), float printing
    runner.py      sets up a run and writes the report
    gui.py         the window          gamepad.py  Xbox pad (Windows)
  robots/          robot descriptions   scenarios/  scripted inputs
  sdcard/          simulated SD cards (made when you run; not in git)
  tests/           self-tests:  py -3 -m unittest discover -s tests
```
