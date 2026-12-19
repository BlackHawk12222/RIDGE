"""Set up one simulated brain and run a program on it."""

import json
import os
import sys
import threading
import time
import traceback

from . import vexapi
from .compat import ProgramEnv, format_exception
from .kernel import Kernel
from .world import World

HERE = os.path.dirname(os.path.abspath(__file__))
SIM_ROOT = os.path.dirname(HERE)


def load_json(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def resolve(base_file, path):
    """Paths in a robot/scenario file are relative to that file."""
    if not path:
        return path
    if os.path.isabs(path):
        return path
    return os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(base_file)), path))


class Simulation:
    def __init__(self, program, robot=None, robot_path=None, scenario=None, sd_dir=None, lib_dirs=None,
                 sdcard_inserted=None, run_ms=None, speed=1.0, echo=True, api_cost_us=None, fresh_sd=False,
                 competition=None):
        self.robot = dict(robot or {})
        if scenario:
            # a scenario may also carry ports/drive (V5Sim test files do)
            for key in ("ports", "drive", "start", "objects", "competition_switch"):
                if key in scenario and key not in self.robot:
                    self.robot[key] = scenario[key]
        self.program = os.path.abspath(program)
        self.echo = echo
        sd_cfg = self.robot.get("sdcard", {})
        if sd_dir is None:
            sd_dir = resolve(robot_path, sd_cfg["dir"]) if robot_path and sd_cfg.get("dir") else os.path.join(SIM_ROOT, "sdcard")
        if fresh_sd and os.path.isdir(sd_dir):
            import shutil
            shutil.rmtree(sd_dir)
        os.makedirs(sd_dir, exist_ok=True)
        for folder in sd_cfg.get("folders", []):
            os.makedirs(os.path.join(sd_dir, *folder.split("/")), exist_ok=True)
        if lib_dirs is None:
            lib_dirs = [resolve(robot_path, d) for d in sd_cfg.get("libraries", [])] if robot_path else []
            if not lib_dirs:
                lib_dirs = [os.path.dirname(self.program)]
        if sdcard_inserted is None:
            sdcard_inserted = bool(sd_cfg.get("inserted", True))

        self.world = World(self.robot)
        sim_cfg = self.robot.get("sim", {})
        if scenario:
            sim_cfg = dict(sim_cfg, **scenario.get("sim", {}))
        self.kernel = Kernel(self.world, api_cost_us=api_cost_us or float(sim_cfg.get("api_call_us_brainsim", 5.0)))
        self.world.kernel = self.kernel
        self.kernel.error_handler = self._on_error
        self.kernel.set_speed(speed)
        self.cfg = {
            "sdcard_dir": sd_dir,
            "sdcard_inserted": sdcard_inserted,
            "imu_calibration_ms": float(self.robot.get("imu_calibration_ms", 2000)),
        }
        vexapi._MOTOR_OBJS.clear()
        vexapi._install(self.kernel, self.world, self.cfg)
        self.env = ProgramEnv(self.kernel, self.world, sd_dir, lib_dirs, console=self._console)
        self.env.sd_inserted = sdcard_inserted
        self.env.vex_module = vexapi
        self.errors = []
        self.run_ms = run_ms
        if scenario:
            self.world.load_timeline(scenario)
            if run_ms is None:
                self.run_ms = scenario.get("run_ms", sim_cfg.get("run_ms"))
        self.sd_dir = sd_dir
        self.lib_dirs = lib_dirs
        self._watchdog_stop = False
        self.started = False
        self.competition = competition

    # ------------------------------------------------------------------ output
    def _console(self, text):
        if "\033[2J" in text:
            text = text.replace("\033[2J", "")
            self.world.log("[console cleared]")
            if not text.strip():
                return
        for line in text.rstrip("\n").split("\n") if text.strip() else []:
            self.world.log(line)
            if self.echo:
                try:
                    print("[%8.3f] %s" % (self.world.t, line), flush=True)
                except Exception:
                    pass

    def _on_error(self, task, exc_info):
        text = "".join(format_exception(exc_info))
        where = "main script" if task.kind == "main" else "thread '%s'" % task.name
        self.errors.append((self.world.t, where, text))
        self.world.events.append((self.world.t, "error in %s: %s" % (where, text.strip().splitlines()[-1])))
        self._console("ERROR in %s:\n%s" % (where, text))
        # The firmware shows an error popup on the brain screen.
        self.world.screen.error_text = "%s\n%s" % (where, text.strip().splitlines()[-1])
        self.world.screen.version += 1

    # ------------------------------------------------------------------ run
    def _main(self):
        try:
            self.env.run_main(self.program)
        except (SystemExit,):
            pass
        except BaseException as e:
            from .kernel import ThreadStopped, SimShutdown
            if isinstance(e, (ThreadStopped, SimShutdown)):
                raise
            self._on_error(self.main_task, sys.exc_info())
        # Like the firmware: the main task stays alive to run callbacks.
        while True:
            self.kernel.sleep_us(15000)

    def start(self):
        vexapi._competition_boot(self.competition or self.robot.get("competition", {"mode": "none"}))
        self.main_task = self.kernel.spawn("main", self._main, kind="main")
        self.kernel.start(self.main_task)
        self.started = True
        threading.Thread(target=self._watchdog, daemon=True, name="brainsim-watchdog").start()

    def _watchdog(self):
        warned_at = None
        while not self._watchdog_stop and not self.kernel.shutting_down:
            time.sleep(0.5)
            if self.kernel.paused or self.kernel.finished.is_set():
                continue
            stuck = time.perf_counter() - self.kernel.last_progress_real
            if stuck > 3.0 and warned_at != self.kernel.last_progress_real:
                warned_at = self.kernel.last_progress_real
                task = self.kernel.current
                frames = sys._current_frames()
                stack = ""
                if task is not None and task.thread.ident in frames:
                    stack = "".join(traceback.format_stack(frames[task.thread.ident])[-4:])
                self._console("[sim] Thread '%s' has run for %.0f s of real time without wait() or any "
                              "device call. On the brain this loop hogs the CPU; here it freezes the "
                              "simulation. Add a wait(..., MSEC) inside the loop.\n%s"
                              % (getattr(task, "name", "?"), stuck, stack))

    def run_headless(self, run_ms):
        self.kernel.set_speed(0)
        self.kernel.stop_at_us = run_ms * 1000.0
        self.start()
        real_limit = max(60.0, run_ms / 1000.0 * 4)
        finished = self.kernel.finished.wait(real_limit)
        if not finished:
            self._console("[sim] stopped: the program did not reach %d ms of brain time within %.0f s of real time" % (run_ms, real_limit))
        return finished

    def stop(self):
        self._watchdog_stop = True
        self.kernel.shutdown()

    # ------------------------------------------------------------------ results
    def screen_text(self):
        return [c[3] for c in self.world.screen.visible if c[0] == "text"]

    def report(self):
        w = self.world
        lines = []
        lines.append("=== BrainSim report: %s ===" % os.path.basename(self.program))
        lines.append("brain time: %.2f s" % w.t)
        lines.append("robot pose: x=%.0f mm  y=%.0f mm  heading=%.1f deg  (start x=%.0f y=%.0f)" % (
            w.x, w.y, w.heading, float(w.robot.get("start", {}).get("x", 0)), float(w.robot.get("start", {}).get("y", 0))))
        lines.append("threads alive: %s" % ", ".join(sorted(t.name for t in self.kernel.tasks if not t.done)))
        counts = {}
        for t in self.kernel.tasks:
            counts[t.name] = counts.get(t.name, 0) + 1
        dup = {k: v for k, v in counts.items() if v > 1 and k not in ("callback", "<lambda>")}
        if dup:
            lines.append("threads started more than once: %s" % ", ".join("%s x%d" % kv for kv in sorted(dup.items())))
        lines.append("competition: %s%s" % (vexapi._COMP.mode, " (switch connected)" if vexapi._COMP.connected else ""))
        lines.append("motors:")
        for port in sorted(w.motors):
            m = w.motors[port]
            lines.append("  PORT%-2d %3d rpm cartridge  pos %9.1f deg  vel %7.1f rpm  %5.2f A  %4.1f C  [%s]" % (
                port, m.free_rpm, m.logical_pos(), m.logical_vel(), abs(m.current), m.temp_c, m.last_cmd_name))
        if w.rotations:
            lines.append("rotation sensors: " + ", ".join("PORT%d=%.1f deg" % (p, r.position()) for p, r in sorted(w.rotations.items())))
        if w.adi_out:
            lines.append("3-wire outputs: " + ", ".join("%s=%s" % (k, int(v)) for k, v in sorted(w.adi_out.items())))
        txt = [t for t in self.screen_text() if t.strip()]
        if txt:
            lines.append("brain screen text: " + " | ".join(txt[-12:]))
        for name, c in w.controllers.items():
            rows = ["".join(r).rstrip() for r in c.screen]
            if any(rows):
                lines.append("controller %s screen: %s" % (name, " | ".join(rows)))
        if w.events:
            lines.append("notes:")
            for t, e in w.events:
                lines.append("  [%7.3f s] %s" % (t, e))
        lines.append("errors: %d" % len(self.errors))
        for t, where, text in self.errors:
            lines.append("  [%7.3f s] %s" % (t, where))
            for ln in text.rstrip().splitlines():
                lines.append("      " + ln)
        return "\n".join(lines)
