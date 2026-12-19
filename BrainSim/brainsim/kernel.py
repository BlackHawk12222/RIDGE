"""Virtual brain time and thread scheduling.

The real brain runs MicroPython with a GIL: only one Python thread runs at a
time, and threads hand over control when they call wait() (or when a device
call releases the GIL). BrainSim copies that: every program thread is a real
OS thread, but only the thread holding the "baton" runs. A thread gives the
baton away when it calls wait(), when it finishes, or after it has used up a
short time slice of device calls.

Time is virtual. It only moves forward when every thread is waiting (then it
jumps to the next wake-up) or when device calls cost a few microseconds each.
So a 15 second autonomous takes 15 seconds in the window (real-time mode) or
well under a second in headless mode, and gives the same result every run.
"""

import heapq
import itertools
import sys
import threading
import time


class ThreadStopped(BaseException):
    """Raised inside a program thread that was stopped (Thread.stop(), mode change)."""


class SimShutdown(BaseException):
    """Raised inside program threads when the simulator is closing."""


class Task:
    def __init__(self, kernel, name, fn, args, kind="thread"):
        self.kernel = kernel
        self.name = name
        self.fn = fn
        self.args = args
        self.kind = kind
        self.wake_us = kernel.now_us
        self.done = False
        self.stop_requested = False
        self.slice_start = kernel.now_us
        self.waits = 0
        self.thread = threading.Thread(target=self._run, daemon=True, name="brain:" + name)
        self.thread.brainsim_kernel = kernel
        self.on_done = []

    def _run(self):
        k = self.kernel
        with k.cv:
            while k.current is not self and not k.shutting_down:
                k.cv.wait()
        if k.shutting_down:
            return
        k._local.task = self
        try:
            if self.stop_requested:
                raise ThreadStopped()
            self.fn(*self.args)
        except (ThreadStopped, SimShutdown):
            pass
        except SystemExit:
            pass
        except BaseException:  # report like the firmware does, the rest keeps running
            k.report_error(self, sys.exc_info())
        finally:
            self.done = True
            for cb in self.on_done:
                try:
                    cb(self)
                except Exception:
                    pass
            if not k.shutting_down:
                try:
                    k._switch(self, requeue=False)
                except SimShutdown:
                    pass


class Kernel:
    """Holds virtual time and decides which program thread runs."""

    def __init__(self, world, tick_us=1000, api_cost_us=5.0, slice_us=2000):
        self.world = world
        self.tick_us = tick_us              # physics step
        self.api_cost_us = api_cost_us      # cost of one device call
        self.slice_us = slice_us            # a thread that never waits is paused after this
        self.now_us = 0.0
        self._next_tick = tick_us
        self.cv = threading.Condition()
        self.current = None
        self._heap = []
        self._seq = itertools.count()
        self.tasks = []
        self._local = threading.local()
        self.shutting_down = False
        # pacing
        self.speed = 1.0                    # 1.0 = real time, 0 = as fast as possible
        self.paused = False
        self._anchor_real = time.perf_counter()
        self._anchor_sim = 0.0
        # stopping
        self.stop_at_us = None
        self.finished = threading.Event()
        # bookkeeping for the watchdog and the GUI
        self.switches = 0
        self.last_progress_real = time.perf_counter()
        self.error_handler = None

    # ------------------------------------------------------------ tasks
    def current_task(self):
        return getattr(self._local, "task", None)

    def spawn(self, name, fn, args=(), kind="thread"):
        t = Task(self, name, fn, tuple(args), kind)
        t.wake_us = self.now_us
        self.tasks.append(t)
        self._push(t)
        t.thread.start()
        return t

    def _push(self, task):
        heapq.heappush(self._heap, (task.wake_us, next(self._seq), task))

    def start(self, first):
        """Hand the baton to the first task (called once by the runner)."""
        self._heap = [e for e in self._heap if e[2] is not first]
        heapq.heapify(self._heap)
        self._anchor_real = time.perf_counter()
        self._anchor_sim = self.now_us
        with self.cv:
            self.current = first
            first.slice_start = self.now_us
            self.cv.notify_all()

    def request_stop(self, task):
        if task is None or task.done:
            return
        task.stop_requested = True

    # ------------------------------------------------------------ yielding
    def _orphan_check(self):
        owner = getattr(threading.current_thread(), "brainsim_kernel", None)
        if owner is not None and owner is not self:
            raise SimShutdown()     # a thread left over from a simulation that was restarted

    def sleep_us(self, us):
        task = self.current_task()
        if task is None:            # called from outside the program (tests, GUI)
            self._orphan_check()
            return
        if task.stop_requested:
            raise ThreadStopped()
        task.waits += 1
        task.wake_us = self.now_us + max(0.0, us)
        self._push(task)
        self._switch(task, requeue=True)

    def api(self, cost_us=None):
        """Every device call goes through here: costs time, may switch threads."""
        task = self.current_task()
        if task is None:
            self._orphan_check()
            return
        if task.stop_requested:
            raise ThreadStopped()
        self._advance(self.api_cost_us if cost_us is None else cost_us)
        if self.now_us - task.slice_start >= self.slice_us:
            task.wake_us = self.now_us
            self._push(task)
            self._switch(task, requeue=True)

    def _switch(self, task, requeue):
        """Give the baton to the next ready task; return when `task` gets it back."""
        if self.shutting_down:
            raise SimShutdown()
        nxt = self._pick_next()
        self.switches += 1
        with self.cv:
            self.current = nxt
            nxt.slice_start = self.now_us
            self.cv.notify_all()
            if not requeue:
                return
            while self.current is not task and not self.shutting_down:
                self.cv.wait()
        if self.shutting_down:
            raise SimShutdown()
        if task.stop_requested:
            raise ThreadStopped()

    def _pick_next(self):
        while True:
            while self._heap and self._heap[0][2].done:
                heapq.heappop(self._heap)
            if not self._heap:
                # nothing left to run at all: keep time moving so the GUI stays alive
                self._advance(self.tick_us)
                continue
            wake = self._heap[0][0]
            if wake <= self.now_us:
                return heapq.heappop(self._heap)[2]
            self._advance(min(wake - self.now_us, self._next_tick - self.now_us))

    # ------------------------------------------------------------ time
    def _advance(self, us):
        target = self.now_us + us
        while self._next_tick <= target:
            self.now_us = self._next_tick
            self._next_tick += self.tick_us
            self.world.step(self.tick_us / 1e6)
            self._pace()
            self._check_end()
        self.now_us = target

    def _check_end(self):
        if self.stop_at_us is not None and self.now_us >= self.stop_at_us:
            self.finished.set()
            # freeze the program where it is; the runner reads the results and exits
            while not self.shutting_down:
                time.sleep(0.05)
            raise SimShutdown()

    def _pace(self):
        self.last_progress_real = time.perf_counter()
        while self.paused and not self.shutting_down:
            time.sleep(0.03)
            self._reanchor()
        if self.speed <= 0:
            return
        target = self._anchor_real + (self.now_us - self._anchor_sim) / 1e6 / self.speed
        ahead = target - time.perf_counter()
        if ahead > 0.002:
            time.sleep(ahead)
        elif ahead < -0.25:          # fell behind (slow PC or breakpoint): don't race to catch up
            self._reanchor()

    def _reanchor(self):
        self._anchor_real = time.perf_counter()
        self._anchor_sim = self.now_us

    def set_speed(self, speed):
        self.speed = speed
        self._reanchor()

    def set_paused(self, paused):
        self.paused = paused
        self._reanchor()

    # ------------------------------------------------------------ errors / shutdown
    def report_error(self, task, exc_info):
        if self.error_handler:
            self.error_handler(task, exc_info)

    def shutdown(self):
        self.shutting_down = True
        with self.cv:
            self.cv.notify_all()

    def now_ms(self):
        return self.now_us / 1000.0
