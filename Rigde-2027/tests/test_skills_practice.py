"""Host-only tests. Fake clock, fake mechanisms, no hardware writes."""
import contextlib
import io
import pathlib
import runpy
import sys
import types
import unittest
from unittest.mock import patch

src = pathlib.Path(__file__).resolve().parents[1] / "src"
sys.path.insert(0, str(src))
from skills_practice import OPENING_MS, RUN_MS, PracticeStop, run


def between(t, a, b):
    return a <= t < b


class Fixture:
    def __init__(self, opener=20000):
        self.t = 0
        self.opener = opener
        self.log = []
        self.a = lambda t: between(t, 1000, 16300) or between(t, 16500, 90000)
        self.field = lambda t: False
        self.y = lambda t: False
        self.ready = lambda t: True
        self.opener_error = None

    def now(self): return self.t
    def sleep(self, duration):
        self.t += duration
        if self.t > 100000:
            raise RuntimeError("fixture didn't stop")
    def deadman(self): return self.a(self.t)
    def abort_pressed(self): return self.y(self.t)
    def field_connected(self): return self.field(self.t)
    def neutral(self): return self.ready(self.t)
    def phase(self, name): self.log.append((name, self.t))
    def stop(self): self.log.append(("stop", self.t))

    def opening(self, allowed):
        begin = self.now()
        while self.now() < begin + self.opener and allowed():
            if self.opener_error:
                raise self.opener_error
            self.log.append(("pid write", self.t))
            self.sleep(10)

    def manual_tick(self, allowed):
        if allowed():
            self.log.append(("manual write", self.t))

    def times(self, label):
        return [t for event, t in self.log if event == label]


class SessionTests(unittest.TestCase):
    def test_deadline_and_exclusive_handoff(self):
        f = Fixture()
        self.assertEqual(run(f), "60 seconds elapsed")
        start = f.times("opener")[0]
        opening = f.times("pid write")
        manual = f.times("manual write")
        self.assertEqual(start, 1250)
        self.assertLess(max(opening), start + OPENING_MS)
        self.assertLess(max(manual), start + RUN_MS)
        self.assertGreaterEqual(min(manual), 16500)
        self.assertEqual(f.times("stop")[0], start + OPENING_MS)
        self.assertEqual(f.times("stop")[-1], start + RUN_MS)
        self.assertLess(max(opening), min(manual))

    def test_early_finish_stops_but_does_not_start_driver_early(self):
        f = Fixture(opener=100)
        run(f)
        start = f.times("opener")[0]
        self.assertEqual(f.times("stop")[0], start + 100)
        self.assertGreaterEqual(min(f.times("manual write")), start + OPENING_MS)

    def test_held_at_boot_does_not_start(self):
        f = Fixture()
        f.a = lambda t: True
        f.y = lambda t: t >= 2000
        self.assertEqual(run(f), "not armed")
        self.assertFalse(f.times("opener"))

    def test_non_neutral_at_arm_never_moves(self):
        f = Fixture()
        f.ready = lambda t: False
        f.y = lambda t: t >= 2000
        self.assertEqual(run(f), "not armed")
        self.assertFalse(f.times("pid write"))

    def test_abort_releases_everything_and_never_enters_manual(self):
        for reason, attr, fn, t in [
            ("Y pressed", "y", lambda t: t >= 2010, 2010),
            ("A released during opener", "a", lambda t: between(t,1000,2070) or t>=2400, 2070),
            ("field or switch connected", "field", lambda t: between(t,2090,2100), 2090),
        ]:
            with self.subTest(reason=reason):
                f = Fixture()
                setattr(f, attr, fn)
                self.assertEqual(run(f), reason)
                self.assertEqual(f.times("stop")[-1], t)
                self.assertFalse(f.times("manual write"))
                self.assertEqual(len(f.times("opener")), 1)

    def test_boundary_hold_never_hands_off(self):
        f = Fixture()
        f.ready = lambda t: t < 16000
        run(f)
        self.assertFalse(f.times("manual write"))

    def test_field_attach_in_manual_latches_stop(self):
        f = Fixture()
        f.field = lambda t: between(t,17700,17800)
        self.assertEqual(run(f), "field or switch connected")
        self.assertLess(max(f.times("manual write")), 17700)
        self.assertEqual(f.times("stop")[-1], 17700)

    def test_releasing_manual_deadman_pauses_and_requires_fresh_neutral(self):
        f = Fixture()
        f.a = lambda t: between(t,1000,16300) or between(t,16500,17000) or between(t,17040,17100) or t>=17220
        run(f)
        writes = f.times("manual write")
        self.assertIn(17000, f.times("stop"))
        self.assertFalse(any(17000 <= t < 17220 for t in writes))
        self.assertIn(17220, writes)

    def test_mechanism_failure_stops_without_manual(self):
        f = Fixture()
        f.opener_error = PracticeStop("mechanism did not reach target")
        self.assertEqual(run(f), "mechanism did not reach target")
        self.assertFalse(f.times("manual write"))
        self.assertTrue(f.times("stop"))

    def test_unexpected_status_error_stops(self):
        f = Fixture()
        def field(t):
            if t >= 2200:
                raise IOError("link status error")
            return False
        f.field = field
        with self.assertRaises(IOError):
            run(f)
        self.assertEqual(f.times("stop")[-1], 2200)
        self.assertFalse(f.times("manual write"))


class FakeVex:
    def __init__(self, field=False, switch=False):
        self.ms = 0
        self.go_field = field
        self.go_switch = switch
        self.calls = []
        self.threads = 0
        self.event_binds = 0

    def module(self):
        rt = self
        m = types.ModuleType("vex")
        class Device:
            def __init__(self, *args):
                self.target = 0
            def __getattr__(self, name):
                return lambda *args: 0
            def spin(self, *args):
                rt.calls.append((rt.ms, "spin", args))
            def spin_to_position(self, target, *args):
                assert args[-1] is False, "actuator call must not block"
                self.target = target
                rt.calls.append((rt.ms, "move", args))
            def position(self, *args):
                return self.target
            def is_done(self):
                return True
            def stop(self, *args):
                rt.calls.append((rt.ms, "stop", args))
            def set(self, value):
                rt.calls.append((rt.ms, "air", (value,)))
        class Brain:
            screen = Device()
            three_wire_port = types.SimpleNamespace(a="intake", b="claw")
            sdcard = types.SimpleNamespace(is_inserted=lambda: True, exists=lambda x: True)
        class Button:
            def __init__(self, name): self.name = name
            def pressing(self):
                return self.name == "A" and (between(rt.ms,1000,16300) or rt.ms>=16500)
        class Controller:
            def __getattr__(self,n):
                if n.startswith("button"):
                    return Button(n[6:])
                return types.SimpleNamespace(position=lambda: 0)
            def __init__(self,*args): pass
        class Timer:
            def __init__(self): self.start = rt.ms
            def time(self,*args): return rt.ms - self.start
        class Competition:
            def __init__(self,*args): pass
            def is_field_control(self): return rt.go_field
            def is_competition_switch(self): return rt.go_switch
        class Event:
            def __call__(self,*args): rt.event_binds += 1
        def thread(*args):
            rt.threads += 1
            raise AssertionError("background writer started")
        def wait(amount,units="MSEC"):
            rt.ms += amount*(1000 if units=="SECONDS" else 1)
            if rt.ms>90000: raise TimeoutError("controller fixture hung")
        for name,obj in locals().copy().items():
            if name[0].isupper() and name != "Device":
                setattr(m,name,obj)
        for name in ("Motor","MotorGroup","DigitalOut","Rotation","Inertial","Distance","DriveTrain","Optical","Color"):
            setattr(m,name,Device)
        for name in ("PRIMARY","PARTNER","MM","PERCENT","MSEC","SECONDS","DEGREES","BRAKE","HOLD","VOLT","FORWARD","REVERSE"):
            setattr(m,name,name)
        m.Ports = types.SimpleNamespace(**{"PORT"+str(i):i for i in range(1,22)})
        m.GearSetting = types.SimpleNamespace(RATIO_6_1=6,RATIO_18_1=18)
        m.wait, m.Thread = wait, thread
        m.sleep = wait
        return m


class MainEntryTests(unittest.TestCase):
    def launch(self, runtime):
        fake_acp = types.ModuleType("ACPv1")
        fake_acp.start = lambda *args, **kwargs: self.fail("ASAP/ACP started")
        with patch.dict(sys.modules, {"vex":runtime.module(), "ACPv1":fake_acp}), contextlib.redirect_stdout(io.StringIO()) as log:
            runpy.run_path(str(src / "main.py"))
        return log.getvalue()

    def test_actual_main_with_mock_vex_has_one_writer_and_cuts_off(self):
        r = FakeVex()
        log = self.launch(r)
        self.assertIn("Offline skills result: 60 seconds elapsed",log)
        self.assertIn("manual enabled",log)
        self.assertEqual(r.threads,0)
        self.assertEqual(r.event_binds,0)
        motion = [(t,k) for t,k,_ in r.calls if k != "stop"]
        self.assertTrue(motion)
        self.assertGreaterEqual(min(t for t,_ in motion),1250)
        self.assertLess(max(t for t,_ in motion),16250)
        self.assertTrue(any(k=="move" for _,k in motion))

    def test_actual_main_refuses_both_field_types_without_motion(self):
        for f,s in [(True,False),(False,True)]:
            with self.subTest(field=f,switch=s):
                r = FakeVex(field=f,switch=s)
                log = self.launch(r)
                self.assertIn("disconnect field/switch",log)
                self.assertFalse(any(k!="stop" for _,k,_ in r.calls))
                self.assertEqual(r.threads,0)


if __name__ == "__main__":
    unittest.main()
