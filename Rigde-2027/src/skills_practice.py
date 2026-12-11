"""Offline Skills rehearsal. All actuator calls are serial on one thread.

No Field Control/Competition Switch run, no ACP/ASAP, no automatic restarts.
The 60-second timer starts immediately before the autonomous route.
"""

OPENING_MS = 15000
RUN_MS = 60000
POLL_MS = 10
ARM_MS = 250
NEUTRAL_MS = 100


class PracticeStop(Exception):
    pass


def run(io):
    """Run one rehearsal, then stop. Dependencies are supplied by the V5 adapter."""
    start = None
    armed_at = None
    released_at_boot = False
    try:
        while start is None:
            if io.field_connected() or io.abort_pressed():
                return "not armed"
            held = io.deadman()
            if not held:
                released_at_boot = True
            now = io.now()
            if held and released_at_boot and io.neutral():
                if armed_at is None:
                    armed_at = now
                elif now - armed_at >= ARM_MS:
                    start = now
            else:
                armed_at = None
            if start is None:
                io.sleep(POLL_MS)

        def elapsed():
            return io.now() - start

        def safety():
            if io.field_connected():
                raise PracticeStop("field or switch connected")
            if io.abort_pressed():
                raise PracticeStop("Y pressed")

        def opening_guard():
            safety()
            # A released mid-command aborts the run, never silently grants control.
            if not io.deadman():
                raise PracticeStop("A released during opener")
            return elapsed() < OPENING_MS

        io.phase("opener")
        try:
            io.opening(opening_guard)
        finally:
            io.stop()

        # An early finish still reserves the full 15-second opener window.
        while elapsed() < OPENING_MS:
            safety()
            io.sleep(POLL_MS)

        # Don't let input held across the phase boundary move the robot.
        io.phase("neutral handoff")
        neutral_since = None
        while elapsed() < RUN_MS:
            safety()
            if not io.deadman() and io.neutral():
                now = io.now()
                if neutral_since is None:
                    neutral_since = now
                elif now - neutral_since >= NEUTRAL_MS:
                    break
            else:
                neutral_since = None
            io.sleep(POLL_MS)

        manual_live = False
        while elapsed() < RUN_MS:
            safety()
            if not io.deadman():
                if manual_live:
                    io.stop()
                    manual_live = False
                # Resuming after a pause again requires clean controls.
                if io.neutral():
                    neutral_since = neutral_since if neutral_since is not None else io.now()
                else:
                    neutral_since = None
            elif manual_live or (neutral_since is not None and io.now() - neutral_since >= NEUTRAL_MS and io.neutral()):
                if not manual_live:
                    io.phase("manual enabled")
                    manual_live = True
                    neutral_since = None
                # A bounded and non-blocking tick, with guards on adapter writes.
                io.manual_tick(lambda: elapsed() < RUN_MS and io.deadman() and not io.abort_pressed() and not io.field_connected())
            else:
                neutral_since = None
            io.sleep(POLL_MS)
        return "60 seconds elapsed"
    except PracticeStop as err:
        return str(err)
    finally:
        io.stop()
        io.phase("stopped")
