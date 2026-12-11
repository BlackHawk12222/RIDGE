# RIDGE · Offline Skills rehearsal

**Practice/reference only. Do not run this build at an official event.** Use the team's existing competition program for event driving. Under the [Override v2.2 Skills rules](https://manuals.vex.com/v5/override/v2.2/skills/), Driving Skills is a full minute of driver control, not a match with a separate autonomous period. This project does not try to interpret the limits of driver-triggered macros. The branch is an AI-assisted starting point; follow the [Student-Centered Policy](https://library.globalrobotics.org/hc/en-us/articles/51372675292820-Student-Centered-Policy), including student adaptation, verification, understanding and credit before incorporating outside code.

![Asynchronous motor ownership before and after](RIDGE_Practice_Handoff.svg)

## Read this first

The SD-card ACP path can spawn an ASAP loop that writes to the drivetrain independently. RIDGE's autonomous PID functions also write to that drivetrain. A flag honored by regular TankDrive does not control an independent ASAP worker. The original autoload, lift-distance and control-tick tasks can likewise issue mechanism commands outside that flag.

The rehearsal uses a **single serial path** for useful motor commands. It starts no ACP, ASAP, autoload, optical-distance lift, mechanism tick, or competition motor callback. The existing PID route and target order are retained. This is exclusion of ASAP in the rehearsal, **not** a patch to ASAP on main.

1. Field Control and Competition Switch must both be disconnected. No-op competition callbacks are registered solely to detect those connections. The IMU gets a bounded, stationary calibration.
2. Release A; with sticks and controls neutral, hold A for 250 ms. At the end of that hold, one 60-second clock begins.
3. Keep A held through the opener. Drive/turn checks, waits and previously blocking mechanism moves honor the 15-second window; if the route finishes early, the motors stop and wait out the remainder. A release **during** the opener, Y, a field/switch connection, or a mechanism failure aborts rather than entering manual.
4. After the opener, release A and remain neutral for at least 100 ms. Hold A again to enable manual. Release A to pause; the clock keeps running. Pause requires another neutral reset. Y or any field/switch connection ends the whole run without automatic restart.
5. In manual: tank sticks (35% cap); L1/L2 lift; R1/R2 intake; Down/Right direct claw; Up/X toggle the two pneumatic functions. Automatic loading and torque-based homing are not active. Stop is drivetrain brake, lift/claw hold, intake brake; it does not toggle pneumatics. Restart the practice program to rehearse again.

## Specific code paths and checks

- [src/main.py](../src/main.py): `auto` still holds the route; `SkillsOpening` makes the route interruptible; `SkillsRobot` adapts V5 inputs/outputs. Normal callback remains separate from the explicit practice build.
- [src/skills_practice.py](../src/skills_practice.py): single clock, fail-closed state transitions and handoff, no background motor writers.
- [tests/test_skills_practice.py](../tests/test_skills_practice.py): host fixtures including the actual main entry point with mock VEX objects and an inserted SD card. Check no ACP/worker startup, no pre-arm movement, cutoffs, both field connections, start held at boot, aborted opener, held controls at the boundary, manual dead-man and a failing mechanism.
- Run at the repo root: `PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s Rigde-2027/tests -v`.

The existing route allows 10.5 s of individual PID timeouts and 4.1 s of fixed waits, before five previously blocking mechanism moves. It can be truncated; 15 seconds is a budget, not a guarantee that every step finishes. The old loading loop also waits using `lift_far and claw_far`, so it can proceed as soon as **either** is close. If the design needs both ready, verify both targets independently and add a timeout. The old torque reset can wait forever and is deliberately not reused. Neither old path changed on main.

## What remains before any physical rehearsal

This branch was not flashed or run on a V5 Brain. The host fixture cannot establish actuator stop latency, actual controller disconnect behavior, MicroPython packaging, route completion under load, or real clearances. Have the team review and adapt the code; verify a separate, unused practice slot if testing it later. Start with wheels clear, mechanisms supported, no game objects, and an unobstructed stop. Verify real controller release/disconnect, the stop/neutral transition, and clearance before permitting sustained motion. Do not assume that stopping cancels a pneumatic state.

See [collision review](COLLISIONS.md). The new video was not used in these checks.
