"""BrainSim self-tests. Run from the BrainSim folder:  py -3 -m unittest -v"""

import os
import shutil
import sys
import tempfile
import textwrap
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

from brainsim.compat import mp_float_repr  # noqa: E402
from brainsim.runner import Simulation, load_json  # noqa: E402

ROBOTS = os.path.join(os.path.dirname(HERE), "robots")


class SimTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="brainsim_test_")
        self.sd = os.path.join(self.tmp, "sd")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def run_prog(self, source, ms=1000, robot=None, scenario=None, files=None, **kw):
        path = os.path.join(self.tmp, "main.py")
        with open(path, "w") as f:
            f.write(textwrap.dedent(source))
        for name, text in (files or {}).items():
            with open(os.path.join(self.tmp, name), "w") as f:
                f.write(textwrap.dedent(text))
        robot = robot if robot is not None else load_json(os.path.join(ROBOTS, "default.json"))
        sim = Simulation(path, robot=robot, scenario=scenario, sd_dir=self.sd, lib_dirs=[self.tmp], echo=False, **kw)
        sim.run_headless(ms)
        sim.stop()
        self.sim = sim
        return [text for _, text in sim.world.console if not text.startswith("[sim]")]

    def assertNoErrors(self):
        self.assertEqual([e[2] for e in self.sim.errors], [])


class TestTiming(SimTest):
    def test_wait_without_units_is_seconds(self):
        out = self.run_prog("""
            from vex import *
            t = Timer()
            wait(1)
            print(t.time())
            wait(250, MSEC)
            print(t.time())
        """, ms=3000)
        self.assertNoErrors()
        self.assertAlmostEqual(int(out[0]), 1000, delta=3)
        self.assertAlmostEqual(int(out[1]), 1250, delta=3)

    def test_threads_interleave(self):
        out = self.run_prog("""
            from vex import *
            def worker():
                for i in range(3):
                    print("w", i)
                    wait(100, MSEC)
            Thread(worker)
            for i in range(3):
                print("m", i)
                wait(100, MSEC)
        """, ms=1000)
        self.assertNoErrors()
        self.assertEqual(sorted(out), sorted(["m 0", "w 0", "m 1", "w 1", "m 2", "w 2"]))
        self.assertEqual(set(out[0:2]), {"m 0", "w 0"})


class TestDevices(SimTest):
    def test_spin_for_reaches_target(self):
        out = self.run_prog("""
            from vex import *
            m = Motor(PORT3, GearSetting.RATIO_18_1)
            m.spin_for(FORWARD, 360, DEGREES)
            print(round(m.position(DEGREES)))
        """, ms=4000)
        self.assertNoErrors()
        self.assertAlmostEqual(int(out[0]), 360, delta=3)

    def test_drivetrain_drives_robot(self):
        self.run_prog("""
            from vex import *
            dt = DriveTrain(Motor(PORT1), Motor(PORT10, True), 319.19, 295, 295, MM, 1)
            dt.drive_for(FORWARD, 600, MM)
        """, ms=5000)
        self.assertNoErrors()
        w = self.sim.world
        self.assertAlmostEqual(w.y, 600, delta=30)
        self.assertAlmostEqual(w.x, 0, delta=5)

    def test_brain_screen_print(self):
        self.run_prog("""
            from vex import *
            b = Brain()
            b.screen.print("hello")
            b.screen.print_at("there", 10, 100)
        """, ms=200)
        self.assertNoErrors()
        self.assertEqual(self.sim.screen_text(), ["hello", "there"])

    def test_controller_input_from_scenario(self):
        out = self.run_prog("""
            from vex import *
            c = Controller()
            wait(300, MSEC)
            print(c.axis3.position(), c.buttonA.pressing())
        """, ms=500, scenario={"controller": [{"t": 100, "input": "axis3", "value": 75},
                                              {"t": 100, "input": "a", "value": 1}]})
        self.assertNoErrors()
        self.assertEqual(out[0], "75 True")


class TestCompetition(SimTest):
    def test_no_switch_runs_driver(self):
        out = self.run_prog("""
            from vex import *
            def driver(): print("driver")
            def auto(): print("auto")
            comp = Competition(driver, auto)
        """, ms=300)
        self.assertNoErrors()
        self.assertEqual(out, ["driver"])

    def test_switch_runs_autonomous(self):
        out = self.run_prog("""
            from vex import *
            def driver(): print("driver")
            def auto(): print("auto")
            comp = Competition(driver, auto)
        """, ms=2000, scenario={"competition": [{"t": 500, "mode": "auton"}]},
            competition={"mode": "disabled"})
        self.assertNoErrors()
        self.assertEqual(out[-1], "auto")
        self.assertNotIn("driver", out)


class TestMicroPythonRules(SimTest):
    def test_float_printing(self):
        self.assertEqual(mp_float_repr(-81.19078063964844), "-81.19078")
        self.assertEqual(mp_float_repr(2.0), "2.0")
        self.assertEqual(mp_float_repr(0.1), "0.1")
        out = self.run_prog("""
            x = 1.1
            print(x * 3, str(0.1), f"{0.25}", "%s" % 0.5)
        """, ms=100)
        self.assertNoErrors()
        self.assertEqual(out[0], "3.3 0.1 0.25 0.5")

    def test_dir_inside_function_sees_main_globals(self):
        out = self.run_prog("""
            marker = 1
            def f():
                local_only = 2
                return "marker" in dir(), "local_only" in dir()
            print(f())
        """, ms=100)
        self.assertNoErrors()
        self.assertEqual(out[0], "(True, False)")

    def test_open_needs_usd_prefix(self):
        out = self.run_prog("""
            try:
                open("log.txt", "w")
                print("opened")
            except OSError:
                print("OSError")
            with open("/usd/log.txt", "w") as f:
                f.write("ok")
            print(open("/usd/log.txt").read())
        """, ms=100)
        self.assertNoErrors()
        self.assertEqual(out[:1], ["OSError"])
        self.assertEqual(out[-1], "ok")
        self.assertTrue(os.path.isfile(os.path.join(self.sd, "log.txt")))

    def test_unknown_module_is_import_error(self):
        out = self.run_prog("""
            try:
                import numpy
            except ImportError:
                print("ImportError")
        """, ms=100)
        self.assertEqual(out, ["ImportError"])

    def test_library_import_from_sd(self):
        out = self.run_prog("""
            import helper
            print(helper.VALUE)
        """, ms=100, files={"helper.py": "VALUE = 42\n"})
        self.assertNoErrors()
        self.assertEqual(out, ["42"])

    def test_error_is_reported(self):
        self.run_prog("""
            from vex import *
            wait(100, MSEC)
            raise ValueError("boom")
        """, ms=300)
        self.assertEqual(len(self.sim.errors), 1)
        self.assertIn("ValueError: boom", self.sim.errors[0][2])
        self.assertIn("ValueError", self.sim.world.screen.error_text)


class TestRepoPrograms(unittest.TestCase):
    """The team's real programs boot without crashing the main script."""

    def run_robot(self, robot_file, scenario_file, ms):
        base = os.path.dirname(HERE)
        robot_path = os.path.join(base, "robots", robot_file)
        robot = load_json(robot_path)
        program = os.path.normpath(os.path.join(os.path.dirname(robot_path), robot["program"]))
        if not os.path.isfile(program):
            self.skipTest("program not found: %s" % program)
        tmp = tempfile.mkdtemp(prefix="brainsim_sd_")
        try:
            scenario = load_json(os.path.join(base, "scenarios", scenario_file))
            sim = Simulation(program, robot=robot, robot_path=robot_path, scenario=scenario, sd_dir=tmp,
                             echo=False, fresh_sd=True)
            # the robot file's folders are created inside the SD dir given here as well
            self.assertTrue(sim.run_headless(ms))
            sim.stop()
            return sim
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def test_ridge_driver(self):
        sim = self.run_robot("ridge.json", "ridge_driver.json", 6000)
        self.assertEqual([e for e in sim.errors if e[1] == "main script"], [])

    def test_acp_drive(self):
        sim = self.run_robot("acp_test.json", "acp_drive.json", 6000)
        self.assertEqual([e for e in sim.errors if e[1] == "main script"], [])
        self.assertGreater(sim.world.y, -1200 + 300)   # it drove forward


if __name__ == "__main__":
    unittest.main()
