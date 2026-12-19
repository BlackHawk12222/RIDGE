"""Command line:  py -3 -m brainsim [run] PROGRAM.py [--robot R.json] [--scenario S.json] ...

With no --headless a window opens. With --headless the program runs as fast as
possible for --ms milliseconds of brain time, a report is printed, and the exit
code is 1 if the program raised an error (handy for checking code before a match).
"""

import argparse
import os
import sys

from .runner import SIM_ROOT, Simulation, load_json, resolve


def build_parser():
    p = argparse.ArgumentParser(prog="brainsim", description="VEX V5 brain simulator for RidgePy programs")
    p.add_argument("program", nargs="?", help="the .py file that would run on the brain (default: the robot file's 'program')")
    p.add_argument("--robot", "-r", help="robot description JSON (ports, drive, SD card)")
    p.add_argument("--scenario", "-s", help="scripted controller/touch/sensor/competition inputs JSON")
    p.add_argument("--headless", action="store_true", help="no window: run, print a report, exit")
    p.add_argument("--ms", type=int, help="brain milliseconds to run headless (default: scenario run_ms or 15000)")
    p.add_argument("--speed", type=float, default=1.0, help="window mode speed, 1 = real time, 0 = as fast as possible")
    p.add_argument("--sd", help="folder used as the SD card (default: from the robot file)")
    p.add_argument("--fresh-sd", action="store_true", help="empty the simulated SD card first (like a new card)")
    p.add_argument("--no-sd", action="store_true", help="run as if no SD card is inserted")
    p.add_argument("--competition", choices=["none", "disabled", "auton", "driver"],
                   help="competition switch state at power-on (default: from the robot file)")
    p.add_argument("--field", action="store_true", help="with --competition: field control instead of a switch")
    p.add_argument("--quiet", "-q", action="store_true", help="headless: do not echo the console while running")
    return p


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv and argv[0] == "run":
        argv = argv[1:]
    args = build_parser().parse_args(argv)

    robot = load_json(args.robot) if args.robot else {}
    program = args.program
    if not program and robot.get("program"):
        program = resolve(args.robot, robot["program"])
    scenario = load_json(args.scenario) if args.scenario else None
    competition = {"mode": args.competition, "field": args.field} if args.competition else None

    if not args.headless:
        from . import gui
        gui.main(program and os.path.abspath(program), args.robot and os.path.abspath(args.robot),
                 args.scenario and os.path.abspath(args.scenario), args.speed, args.fresh_sd)
        return 0

    if not program:
        print("brainsim: give a program, or a --robot file that names one", file=sys.stderr)
        return 2
    if not os.path.isfile(program):
        print("brainsim: no such program: %s" % program, file=sys.stderr)
        return 2
    sim = Simulation(program, robot=robot, robot_path=args.robot, scenario=scenario, sd_dir=args.sd,
                     sdcard_inserted=False if args.no_sd else None, echo=not args.quiet,
                     fresh_sd=args.fresh_sd, competition=competition)
    run_ms = args.ms or sim.run_ms or 15000
    sim.run_headless(run_ms)
    report = sim.report()          # before stop(): stopping ends every thread
    sim.stop()
    print()
    print(report)
    return 1 if sim.errors else 0


if __name__ == "__main__":
    sys.exit(main())
