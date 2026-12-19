"""BrainSim desktop window (tkinter, ships with Python on Windows).

Brain screen (click = touch), field view, V5 controller (keyboard, mouse or an
Xbox pad), competition switch, device panel and console.
"""

import math
import os
import sys
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk

from . import vexapi
from .gamepad import Gamepad
from .runner import SIM_ROOT, Simulation, load_json, resolve
from .world import HALF_FIELD

KEYMAP_HELP = ("Keyboard: W/S A/D = left stick   I/K J/L = right stick   Q L1  E L2  U R1  O R2   "
               "arrows = D-pad   1 A  2 B  3 X  4 Y   (click the controller first if keys do nothing)")
STICK_KEYS = {"w": ("axis3", 100), "s": ("axis3", -100), "a": ("axis4", -100), "d": ("axis4", 100),
              "i": ("axis2", 100), "k": ("axis2", -100), "j": ("axis1", -100), "l": ("axis1", 100)}
BUTTON_KEYS = {"q": "buttonL1", "e": "buttonL2", "u": "buttonR1", "o": "buttonR2",
               "up": "buttonUp", "down": "buttonDown", "left": "buttonLeft", "right": "buttonRight",
               "1": "buttonA", "2": "buttonB", "3": "buttonX", "4": "buttonY"}
SPEEDS = [("0.25x", 0.25), ("0.5x", 0.5), ("1x (real time)", 1.0), ("2x", 2.0), ("4x", 4.0), ("max", 0.0)]
MONO = "Consolas" if sys.platform == "win32" else "Courier"
PROP = "Segoe UI" if sys.platform == "win32" else "Helvetica"
FONT_PX = {40: 10, 41: 12, 42: 17, 43: 25, 44: 33, 45: 48, 46: 19, 47: 28, 48: 38, 49: 46}   # mono sized to the 6/7/10/15/20/30 px cells
OPTICAL_COLORS = ["none", "red", "blue", "green", "yellow", "orange", "purple", "white"]


def tk_color(c):
    if c is None:
        return ""
    c = int(c)
    if c >= 0x1000000 or c < 0:
        return ""
    return "#%06x" % c


class App:
    def __init__(self, root, program=None, robot_path=None, scenario_path=None, speed=1.0, fresh_sd=False):
        self.root = root
        self.program = program
        self.robot_path = robot_path
        self.scenario_path = scenario_path
        self.sim = None
        self.gamepad = Gamepad()
        self.keys = set()
        self.mouse_axes = {}
        self.screen_version = -1
        self.console_seen = 0
        self.ctrl_version = -1
        root.title("BrainSim - VEX V5 brain simulator")
        root.geometry("1400x900")
        self.speed_var = tk.StringVar(value=next(n for n, v in SPEEDS if v == speed) if speed in [v for _, v in SPEEDS] else "1x (real time)")
        self.fresh_var = tk.BooleanVar(value=fresh_sd)
        self.comp_var = tk.StringVar(value="none")
        self.field_var = tk.BooleanVar(value=False)
        self.drive_var = tk.StringVar(value="primary")
        self.status_var = tk.StringVar(value="Choose a program and press Start.")
        self._build()
        root.bind_all("<KeyPress>", self._key_down)
        root.bind_all("<KeyRelease>", self._key_up)
        root.protocol("WM_DELETE_WINDOW", self._close)
        self._update_labels()
        self.root.after(33, self._tick)

    # ------------------------------------------------------------------ layout
    def _build(self):
        bar = ttk.Frame(self.root, padding=4)
        bar.pack(side="top", fill="x")
        ttk.Button(bar, text="Program...", command=self._pick_program).pack(side="left")
        ttk.Button(bar, text="Robot...", command=self._pick_robot).pack(side="left", padx=2)
        ttk.Button(bar, text="Scenario...", command=self._pick_scenario).pack(side="left")
        ttk.Button(bar, text="No scenario", command=self._clear_scenario).pack(side="left", padx=2)
        ttk.Separator(bar, orient="vertical").pack(side="left", fill="y", padx=6)
        self.start_btn = ttk.Button(bar, text="Start", command=self.start)
        self.start_btn.pack(side="left")
        self.pause_btn = ttk.Button(bar, text="Pause", command=self._toggle_pause)
        self.pause_btn.pack(side="left", padx=2)
        ttk.Button(bar, text="Stop", command=self.stop).pack(side="left")
        ttk.Label(bar, text="  Speed").pack(side="left")
        sp = ttk.Combobox(bar, textvariable=self.speed_var, values=[n for n, _ in SPEEDS], width=14, state="readonly")
        sp.pack(side="left", padx=2)
        sp.bind("<<ComboboxSelected>>", lambda e: self._apply_speed())
        ttk.Checkbutton(bar, text="Blank SD card on start", variable=self.fresh_var).pack(side="left", padx=6)
        ttk.Button(bar, text="Open SD folder", command=self._open_sd).pack(side="left")
        self.files_lbl = ttk.Label(self.root, padding=(6, 0), foreground="#444")
        self.files_lbl.pack(side="top", fill="x")

        main = ttk.Panedwindow(self.root, orient="horizontal")
        main.pack(side="top", fill="both", expand=True)

        # left column: brain + controller + competition
        left = ttk.Frame(main, padding=4)
        main.add(left, weight=0)
        ttk.Label(left, text="Brain screen (click to touch)").pack(anchor="w")
        self.screen = tk.Canvas(left, width=480, height=272, bg="black", highlightthickness=1, highlightbackground="#555")
        self.screen.pack()
        self.screen.bind("<ButtonPress-1>", self._touch_down)
        self.screen.bind("<B1-Motion>", self._touch_move)
        self.screen.bind("<ButtonRelease-1>", self._touch_up)

        cf = ttk.LabelFrame(left, text="Controller", padding=4)
        cf.pack(fill="x", pady=6)
        top = ttk.Frame(cf)
        top.pack(fill="x")
        ttk.Label(top, text="Keyboard/mouse/gamepad drive the").pack(side="left")
        ttk.Combobox(top, textvariable=self.drive_var, values=["primary", "partner"], width=8, state="readonly").pack(side="left", padx=3)
        ttk.Label(top, text="controller").pack(side="left")
        self.pad_lbl = ttk.Label(cf, foreground="#666")
        self.pad_lbl.pack(anchor="w")
        self.ctrl = tk.Canvas(cf, width=470, height=170, bg="#1d1f24", highlightthickness=0, takefocus=1)
        self.ctrl.pack(pady=3)
        self.ctrl.bind("<ButtonPress-1>", self._stick_press)
        self.ctrl.bind("<B1-Motion>", self._stick_drag)
        self.ctrl.bind("<ButtonRelease-1>", self._stick_release)
        self.ctrl_screen = tk.Label(cf, font=(MONO, 11), bg="#c9d4c4", fg="#111", justify="left", anchor="w", width=40)
        self.ctrl_screen.pack(fill="x")
        ttk.Label(cf, text=KEYMAP_HELP, wraplength=470, foreground="#555").pack(fill="x", pady=(3, 0))

        comp = ttk.LabelFrame(left, text="Competition switch", padding=4)
        comp.pack(fill="x")
        for label, val in (("Not connected", "none"), ("Disabled", "disabled"), ("Autonomous", "auton"), ("Driver", "driver")):
            ttk.Radiobutton(comp, text=label, value=val, variable=self.comp_var, command=self._comp_changed).pack(side="left")
        ttk.Checkbutton(comp, text="Field control", variable=self.field_var, command=self._comp_changed).pack(side="left", padx=4)
        comp2 = ttk.Frame(left)
        comp2.pack(fill="x", pady=3)
        ttk.Button(comp2, text="Run match (15 s auto, 1:45 driver)", command=self._run_match).pack(side="left")
        ttk.Button(comp2, text="Skills auto (60 s)", command=self._run_skills).pack(side="left", padx=3)
        self.comp_lbl = ttk.Label(left, foreground="#246")
        self.comp_lbl.pack(anchor="w")

        # middle: field
        mid = ttk.Frame(main, padding=4)
        main.add(mid, weight=1)
        ttk.Label(mid, text="Field (right-click to move the robot there, T clears the trail)").pack(anchor="w")
        self.field = tk.Canvas(mid, width=440, height=440, bg="#5d6066", highlightthickness=0)
        self.field.pack(fill="both", expand=True)
        self.field.bind("<Configure>", lambda e: self._draw_field(force=True))
        self.field.bind("<ButtonPress-3>", self._place_robot)

        # right: devices
        right = ttk.Frame(main, padding=4)
        main.add(right, weight=1)
        ttk.Label(right, text="Devices (double-click a sensor or motor to change it)").pack(anchor="w")
        cols = ("kind", "value")
        self.dev = ttk.Treeview(right, columns=cols, show="tree headings", height=18)
        self.dev.heading("#0", text="Port")
        self.dev.heading("kind", text="Device")
        self.dev.heading("value", text="Reading")
        self.dev.column("#0", width=70, stretch=False)
        self.dev.column("kind", width=80, stretch=False)
        self.dev.column("value", width=330)
        self.dev.pack(fill="both", expand=True)
        self.dev.bind("<Double-1>", self._edit_device)
        adi = ttk.LabelFrame(right, text="3-wire ports A-H (tick = input pressed / output on)", padding=4)
        adi.pack(fill="x", pady=4)
        self.adi_in_vars = {}
        self.adi_out_lbls = {}
        for i, p in enumerate("abcdefgh"):
            f = ttk.Frame(adi)
            f.grid(row=0, column=i, padx=3)
            v = tk.BooleanVar(value=False)
            self.adi_in_vars[p] = v
            ttk.Checkbutton(f, text=p.upper(), variable=v,
                            command=lambda p=p, v=v: self._post(self._set_adi, p, v.get())).pack()
            lbl = tk.Label(f, text="out", width=4, bg="#ddd")
            lbl.pack()
            self.adi_out_lbls[p] = lbl

        # bottom: console
        bottom = ttk.Frame(self.root, padding=(4, 0, 4, 4))
        bottom.pack(side="bottom", fill="both")
        ttk.Label(bottom, textvariable=self.status_var).pack(anchor="w")
        cframe = ttk.Frame(bottom)
        cframe.pack(fill="both", expand=True)
        self.console = tk.Text(cframe, height=11, bg="#111", fg="#ddd", insertbackground="#ddd", font=(MONO, 10), wrap="none")
        sb = ttk.Scrollbar(cframe, command=self.console.yview)
        self.console.configure(yscrollcommand=sb.set, state="disabled")
        self.console.tag_configure("err", foreground="#ff7070")
        self.console.tag_configure("sim", foreground="#7fb8ff")
        sb.pack(side="right", fill="y")
        self.console.pack(side="left", fill="both", expand=True)
        main.pack_forget()          # pack the console first so it keeps its height
        main.pack(side="top", fill="both", expand=True)

    def _update_labels(self):
        def short(p):
            return os.path.relpath(p) if p else "(none)"
        self.files_lbl.configure(text="Program: %s     Robot: %s     Scenario: %s" % (
            short(self.program), short(self.robot_path), short(self.scenario_path)))

    # ------------------------------------------------------------------ files
    def _pick_program(self):
        p = filedialog.askopenfilename(title="Program to run (the file you would put on the brain)",
                                       filetypes=[("Python", "*.py"), ("All files", "*.*")])
        if p:
            self.program = p
            self._update_labels()

    def _pick_robot(self):
        p = filedialog.askopenfilename(title="Robot description", initialdir=os.path.join(SIM_ROOT, "robots"),
                                       filetypes=[("Robot JSON", "*.json")])
        if p:
            self.robot_path = p
            try:
                prog = load_json(p).get("program")
                if prog and not self.program:
                    self.program = resolve(p, prog)
            except Exception as e:
                messagebox.showerror("BrainSim", "Could not read %s:\n%s" % (p, e))
            self._update_labels()

    def _pick_scenario(self):
        p = filedialog.askopenfilename(title="Scripted inputs (optional)", initialdir=os.path.join(SIM_ROOT, "scenarios"),
                                       filetypes=[("Scenario JSON", "*.json")])
        if p:
            self.scenario_path = p
            self._update_labels()

    def _clear_scenario(self):
        self.scenario_path = None
        self._update_labels()

    def _open_sd(self):
        d = self.sim.sd_dir if self.sim else os.path.join(SIM_ROOT, "sdcard")
        os.makedirs(d, exist_ok=True)
        if sys.platform == "win32":
            os.startfile(d)
        else:
            messagebox.showinfo("BrainSim", "The simulated SD card is the folder:\n%s" % d)

    # ------------------------------------------------------------------ run control
    def _speed(self):
        return dict(SPEEDS).get(self.speed_var.get(), 1.0)

    def _apply_speed(self):
        if self.sim:
            self.sim.kernel.set_speed(self._speed())

    def start(self):
        if not self.program:
            messagebox.showinfo("BrainSim", "Choose the program to run first (Program... or Robot...).")
            return
        self.stop()
        try:
            robot = load_json(self.robot_path) if self.robot_path else {}
            scenario = load_json(self.scenario_path) if self.scenario_path else None
            comp = self.comp_var.get()
            competition = {"mode": comp, "field": self.field_var.get()} if comp != "none" else None
            self.sim = Simulation(self.program, robot=robot, robot_path=self.robot_path, scenario=scenario,
                                  speed=self._speed(), echo=False, fresh_sd=self.fresh_var.get(),
                                  competition=competition)
        except Exception as e:
            messagebox.showerror("BrainSim", "Could not set up the simulation:\n%s" % e)
            self.sim = None
            return
        self.screen_version = -1
        self.console_seen = 0
        self.ctrl_version = -1
        self.console.configure(state="normal")
        self.console.delete("1.0", "end")
        self.console.configure(state="disabled")
        for p, v in self.adi_in_vars.items():
            if v.get():
                self.sim.world.adi_in[p] = True
        self.dev.delete(*self.dev.get_children())
        self.sim.start()
        if comp != "none":
            self._post(vexapi._competition_set, comp, self.field_var.get())
        self.start_btn.configure(text="Restart")
        self.pause_btn.configure(text="Pause")
        self._draw_field(force=True)

    def stop(self):
        if self.sim:
            self.sim.stop()

    def _toggle_pause(self):
        if not self.sim:
            return
        p = not self.sim.kernel.paused
        self.sim.kernel.set_paused(p)
        self.pause_btn.configure(text="Resume" if p else "Pause")

    def _close(self):
        self.stop()
        self.root.destroy()

    def _post(self, fn, *args):
        if self.sim:
            self.sim.world.post(fn, *args)

    def _set_adi(self, port, value):
        self.sim.world.adi_in[port] = bool(value)

    # ------------------------------------------------------------------ competition
    def _comp_changed(self):
        mode = self.comp_var.get()
        self._post(vexapi._competition_set, mode, self.field_var.get() if mode != "none" else False)

    def _run_match(self):
        if not self.sim:
            return
        self.comp_var.set("disabled")
        self.field_var.set(True)
        events = [(0.0, "disabled", True), (1.0, "auton", True), (16.0, "disabled", True),
                  (18.0, "driver", True), (123.0, "disabled", True)]
        self._post(self.sim.world.add_competition_events, events)

    def _run_skills(self):
        if not self.sim:
            return
        self.comp_var.set("disabled")
        self.field_var.set(True)
        self._post(self.sim.world.add_competition_events,
                   [(0.0, "disabled", True), (1.0, "auton", True), (61.0, "disabled", True)])

    # ------------------------------------------------------------------ touch
    def _touch(self, e, down):
        x, y = max(0, min(479, e.x)), max(0, min(271, e.y))
        if self.sim and self.sim.world.screen.error_text and down:
            self.sim.world.screen.error_text = None     # tap dismisses the error popup
            self.screen_version = -1
            return

        def apply(screen=self.sim.world.screen if self.sim else None):
            if screen is not None:
                screen.touch, screen.touch_x, screen.touch_y = down, x, y
        self._post(apply)

    def _touch_down(self, e):
        self._touch(e, True)

    def _touch_move(self, e):
        self._touch(e, True)

    def _touch_up(self, e):
        self._touch(e, False)

    # ------------------------------------------------------------------ keyboard / sticks
    def _typing(self, e):
        return isinstance(e.widget, (tk.Entry, ttk.Entry, ttk.Combobox, tk.Text)) and e.widget is not self.console

    def _key_down(self, e):
        if self._typing(e):
            return
        k = e.keysym.lower()
        if k == "t":
            if self.sim:
                self._post(self.sim.world.trail.clear)
            return
        if k == "space":
            self._toggle_pause()
            return
        self.keys.add(k)

    def _key_up(self, e):
        self.keys.discard(e.keysym.lower())

    STICKS = {"left": (115, 90, ("axis4", "axis3")), "right": (355, 90, ("axis1", "axis2"))}
    STICK_R = 55

    def _stick_at(self, x, y):
        for name, (cx, cy, axes) in self.STICKS.items():
            if math.hypot(x - cx, y - cy) <= self.STICK_R + 15:
                return name
        return None

    def _stick_press(self, e):
        self.ctrl.focus_set()
        self.drag = self._stick_at(e.x, e.y)
        self._stick_drag(e)

    def _stick_drag(self, e):
        if not getattr(self, "drag", None):
            return
        cx, cy, (ax, ay) = self.STICKS[self.drag]
        dx = max(-1.0, min(1.0, (e.x - cx) / self.STICK_R))
        dy = max(-1.0, min(1.0, (cy - e.y) / self.STICK_R))
        self.mouse_axes[ax] = int(dx * 100)
        self.mouse_axes[ay] = int(dy * 100)

    def _stick_release(self, e):
        self.drag = None
        self.mouse_axes = {}

    def _keyboard_values(self):
        vals = {}
        for k in self.keys:
            if k in STICK_KEYS:
                axis, v = STICK_KEYS[k]
                vals[axis] = vals.get(axis, 0) + v
            elif k in BUTTON_KEYS:
                vals[BUTTON_KEYS[k]] = True
        vals.update(self.mouse_axes)
        return vals

    # ------------------------------------------------------------------ periodic refresh
    def _tick(self):
        try:
            if self.sim:
                self._feed_inputs()
                self._draw_screen()
                self._draw_controller()
                self._draw_field()
                self._refresh_console()
                self._refresh_devices()
                self._refresh_status()
        except Exception as e:      # never let a drawing bug kill the window
            print("BrainSim GUI:", e, file=sys.stderr)
        self.root.after(33, self._tick)

    def _feed_inputs(self):
        w = self.sim.world
        who = self.drive_var.get()
        other = "partner" if who == "primary" else "primary"
        w.controllers[who].set_source("keyboard", self._keyboard_values())
        w.controllers[other].set_source("keyboard", {})
        pad = self.gamepad.poll()
        w.controllers[who].set_source("gamepad", pad or {})
        w.controllers[other].set_source("gamepad", {})
        if not self.gamepad.available:
            self.pad_lbl.configure(text="gamepad: Windows only")
        else:
            self.pad_lbl.configure(text="gamepad: connected" if pad is not None else "gamepad: none")

    def _draw_screen(self):
        scr = self.sim.world.screen
        if scr.version == self.screen_version and not (scr.error_text and self.screen_version != -2):
            return
        self.screen_version = scr.version
        c = self.screen
        c.delete("all")
        c.create_rectangle(0, 0, 480, 272, fill="black", outline="")
        for cmd in list(scr.visible):
            op = cmd[0]
            if op == "clear":
                c.delete("all")
                c.create_rectangle(0, 0, 480, 272, fill=tk_color(cmd[1]) or "black", outline="")
            elif op == "text":
                _, x, y, text, font, pen, bg = cmd
                fam = MONO if font < 46 else PROP
                f = (fam, -FONT_PX.get(font, 19))
                item = c.create_text(x, y, text=text, anchor="nw", fill=tk_color(pen) or "white", font=f)
                if tk_color(bg):
                    box = c.bbox(item)
                    if box:
                        r = c.create_rectangle(*box, fill=tk_color(bg), outline="")
                        c.tag_lower(r, item)
            elif op == "rect":
                _, x, y, w, h, pen, fill, width = cmd
                c.create_rectangle(x, y, x + w, y + h, outline=tk_color(pen) if width else "",
                                   fill=tk_color(fill), width=max(1, width))
            elif op == "circle":
                _, x, y, r, pen, fill, width = cmd
                c.create_oval(x - r, y - r, x + r, y + r, outline=tk_color(pen) if width else "",
                              fill=tk_color(fill), width=max(1, width))
            elif op == "line":
                _, x1, y1, x2, y2, pen, width = cmd
                c.create_line(x1, y1, x2, y2, fill=tk_color(pen) or "white", width=width)
            elif op == "pixel":
                _, x, y, pen = cmd
                c.create_rectangle(x, y, x + 1, y + 1, outline="", fill=tk_color(pen) or "white")
            elif op == "image":
                _, path, x, y = cmd
                c.create_rectangle(x, y, x + 60, y + 40, outline="#888", dash=(2, 2))
                c.create_text(x + 3, y + 3, anchor="nw", text=os.path.basename(str(path)), fill="#888", font=(PROP, 8))
        if scr.error_text:
            c.create_rectangle(30, 70, 450, 200, fill="#7a0d0d", outline="white", width=2)
            c.create_text(240, 135, text=scr.error_text + "\n\n(tap to dismiss)", fill="white",
                          font=(PROP, 11), width=400, justify="center")
            self.screen_version = -2

    def _draw_controller(self):
        w = self.sim.world
        ctl = w.controllers[self.drive_var.get()]
        c = self.ctrl
        c.delete("all")
        for name, (cx, cy, (ax, ay)) in self.STICKS.items():
            c.create_oval(cx - self.STICK_R, cy - self.STICK_R, cx + self.STICK_R, cy + self.STICK_R, outline="#666", width=2)
            px = cx + ctl.axes[ax] / 100.0 * self.STICK_R
            py = cy - ctl.axes[ay] / 100.0 * self.STICK_R
            c.create_oval(px - 14, py - 14, px + 14, py + 14, fill="#4aa3ff" if (ctl.axes[ax] or ctl.axes[ay]) else "#888", outline="")
            c.create_text(cx, cy + self.STICK_R + 12, text="%s %+4d  %s %+4d" % (ax, ctl.axes[ax], ay, ctl.axes[ay]),
                          fill="#bbb", font=(MONO, 8))

        def btn(x, y, label, name):
            on = ctl.buttons[name]
            c.create_rectangle(x, y, x + 30, y + 18, fill="#ffb000" if on else "#3a3d44", outline="#777")
            c.create_text(x + 15, y + 9, text=label, fill="black" if on else "#ccc", font=(PROP, 8, "bold"))
        btn(30, 5, "L2", "buttonL2"); btn(65, 5, "L1", "buttonL1")
        btn(375, 5, "R1", "buttonR1"); btn(410, 5, "R2", "buttonR2")
        btn(220, 40, "Up", "buttonUp"); btn(220, 100, "Dn", "buttonDown")
        btn(185, 70, "Lt", "buttonLeft"); btn(255, 70, "Rt", "buttonRight")
        btn(200, 130, "X", "buttonX"); btn(240, 130, "Y", "buttonY")
        btn(200, 150, "A", "buttonA"); btn(240, 150, "B", "buttonB")
        if not ctl.connected:
            c.create_text(235, 20, text="(not connected - set partner_controller in the robot file)", fill="#f88", font=(PROP, 9))
        rows = ["".join(r) for r in ctl.screen]
        extra = ("   rumble: " + ctl.rumble) if ctl.rumble else ""
        self.ctrl_screen.configure(text="\n".join(rows) + extra)

    def _field_xy(self, x, y):
        size = min(self.field.winfo_width(), self.field.winfo_height()) - 20
        s = size / (2 * HALF_FIELD)
        return 10 + (x + HALF_FIELD) * s, 10 + (HALF_FIELD - y) * s, s

    def _draw_field(self, force=False):
        c = self.field
        if not self.sim:
            c.delete("all")
            return
        w = self.sim.world
        c.delete("all")
        x0, y0, s = self._field_xy(-HALF_FIELD, HALF_FIELD)
        x1, y1, _ = self._field_xy(HALF_FIELD, -HALF_FIELD)
        c.create_rectangle(x0, y0, x1, y1, fill="#8a8d92", outline="#ddd", width=3)
        tile = 2 * HALF_FIELD / 6
        for i in range(1, 6):
            a, _, _ = self._field_xy(-HALF_FIELD + i * tile, 0)
            _, b, _ = self._field_xy(0, HALF_FIELD - i * tile)
            c.create_line(a, y0, a, y1, fill="#a3a6ab")
            c.create_line(x0, b, x1, b, fill="#a3a6ab")
        for obj in w.objects:
            ox, oy, _ = self._field_xy(float(obj["x"]), float(obj["y"]))
            r = float(obj.get("r", 50)) * s
            c.create_oval(ox - r, oy - r, ox + r, oy + r, fill=obj.get("color", "#d9b100"), outline="")
        if len(w.trail) > 1:
            pts = []
            for (tx, ty) in w.trail[-1500:]:
                px, py, _ = self._field_xy(tx, ty)
                pts += [px, py]
            px, py, _ = self._field_xy(w.x, w.y)
            c.create_line(*(pts + [px, py]), fill="#ffef7a", width=2)
        L, W = float(w.robot_size[1]) if len(w.robot_size) > 1 else 400.0, float(w.robot_size[0])
        h = math.radians(w.heading)
        fx, fy = math.sin(h), math.cos(h)          # forward
        rx, ry = math.cos(h), -math.sin(h)         # right
        corners = []
        for a, b in ((L / 2, -W / 2), (L / 2, W / 2), (-L / 2, W / 2), (-L / 2, -W / 2)):
            px, py, _ = self._field_xy(w.x + fx * a + rx * b, w.y + fy * a + ry * b)
            corners += [px, py]
        c.create_polygon(*corners, fill="#c0392b", outline="white", width=2)
        cx, cy, _ = self._field_xy(w.x, w.y)
        nx, ny, _ = self._field_xy(w.x + fx * L * 0.5, w.y + fy * L * 0.5)
        c.create_line(cx, cy, nx, ny, fill="white", width=3, arrow="last")
        c.create_text(x0 + 6, y0 + 6, anchor="nw", fill="white", font=(MONO, 9),
                      text="x %.0f mm  y %.0f mm  heading %.1f deg" % (w.x, w.y, w.heading))

    def _place_robot(self, e):
        if not self.sim:
            return
        size = min(self.field.winfo_width(), self.field.winfo_height()) - 20
        s = size / (2 * HALF_FIELD)
        x = (e.x - 10) / s - HALF_FIELD
        y = HALF_FIELD - (e.y - 10) / s
        w = self.sim.world

        def move():
            w.x, w.y = x, y
            w.trail.clear()
        self._post(move)

    def _refresh_console(self):
        w = self.sim.world
        new = w.console_version - self.console_seen
        if new <= 0:
            return
        entries = w.console[-new:] if new <= len(w.console) else list(w.console)
        self.console_seen = w.console_version
        self.console.configure(state="normal")
        for t, text in entries:
            tag = "err" if ("ERROR" in text or "Traceback" in text or "Error" in text) else ("sim" if text.startswith("[sim]") else "")
            self.console.insert("end", "[%8.3f] %s\n" % (t, text), tag)
        lines = int(self.console.index("end-1c").split(".")[0])
        if lines > 4000:
            self.console.delete("1.0", "%d.0" % (lines - 3000))
        self.console.see("end")
        self.console.configure(state="disabled")

    def _refresh_devices(self):
        if getattr(self, "_dev_tick", 0) % 6:
            self._dev_tick += 1
            return
        self._dev_tick = 1
        w = self.sim.world
        rows = []
        for p, m in sorted(w.motors.items()):
            rows.append(("m%d" % p, "PORT%d" % p, "motor %d" % m.free_rpm,
                         "%7.1f rpm  pos %8.1f deg  %4.2f A  %4.1f C  [%s]" % (
                             m.logical_vel(), m.logical_pos(), abs(m.current),
                             m.temp_override if m.temp_override is not None else m.temp_c, m.last_cmd_name)))
        for p, r in sorted(w.rotations.items()):
            rows.append(("r%d" % p, "PORT%d" % p, "rotation", "%.1f deg%s" % (r.position(), "" if r.tracking else "  (not linked to the drive)")))
        for p, d in sorted(w.inertials.items()):
            cal = " calibrating" if d.calibrating_until > w.t else ""
            rows.append(("i%d" % p, "PORT%d" % p, "inertial", "robot heading %.1f deg%s" % (w.heading, cal)))
        for p, d in sorted(w.distances.items()):
            rows.append(("d%d" % p, "PORT%d" % p, "distance", "%.0f mm%s" % (d.last, "  (fixed by you)" if d.override is not None else "")))
        for p, d in sorted(w.opticals.items()):
            rows.append(("o%d" % p, "PORT%d" % p, "optical", "color %s  proximity %d" % (d.color, d.proximity)))
        for p in sorted(w.gps):
            rows.append(("g%d" % p, "PORT%d" % p, "gps", "x %.0f  y %.0f" % (w.x, w.y)))
        have = set(self.dev.get_children())
        for iid, port, kind, val in rows:
            if iid in have:
                self.dev.item(iid, values=(kind, val))
                have.discard(iid)
            else:
                self.dev.insert("", "end", iid=iid, text=port, values=(kind, val))
        for iid in have:
            self.dev.delete(iid)
        for p, lbl in self.adi_out_lbls.items():
            if p in w.adi_out:
                lbl.configure(text="ON" if w.adi_out[p] else "off", bg="#7ddc7d" if w.adi_out[p] else "#ddd")
            else:
                lbl.configure(text="", bg="#eee")

    def _refresh_status(self):
        w = self.sim.world
        k = self.sim.kernel
        state = "paused" if k.paused else ("stopped" if k.shutting_down else "running")
        err = len(self.sim.errors)
        self.status_var.set("Brain time %.1f s   %s   threads %d   errors %d   SD card: %s" % (
            w.t, state, sum(1 for t in k.tasks if not t.done), err, self.sim.sd_dir))
        mode = vexapi._COMP.mode
        self.comp_lbl.configure(text="robot mode: %s%s" % (mode, " (switch)" if vexapi._COMP.connected else " (no switch)"))

    # ------------------------------------------------------------------ device edits
    def _edit_device(self, e):
        iid = self.dev.focus()
        if not iid or not self.sim:
            return
        kind, port = iid[0], int(iid[1:])
        w = self.sim.world
        if kind == "o":
            d = w.optical(port)
            val = simpledialog.askstring("Optical PORT%d" % port, "Color it sees (%s), optionally a proximity 0-255 after a space:" % ", ".join(OPTICAL_COLORS),
                                         initialvalue="%s %d" % (d.color, d.proximity), parent=self.root)
            if val:
                parts = val.split()

                def apply():
                    d.color = parts[0].lower()
                    if len(parts) > 1:
                        d.proximity = int(parts[1])
                self._post(apply)
        elif kind == "d":
            d = w.distance(port)
            val = simpledialog.askstring("Distance PORT%d" % port, "Distance in mm (leave empty to measure the field walls):",
                                         initialvalue="" if d.override is None else str(d.override), parent=self.root)
            if val is not None:
                self._post(setattr, d, "override", float(val) if val.strip() else None)
        elif kind == "m":
            m = w.motor(port)
            val = simpledialog.askstring("Motor PORT%d" % port, "Force the temperature in C (empty = simulate heating):",
                                         initialvalue="" if m.temp_override is None else str(m.temp_override), parent=self.root)
            if val is not None:
                self._post(setattr, m, "temp_override", float(val) if val.strip() else None)
        else:
            messagebox.showinfo("BrainSim", "This sensor follows the simulated robot; nothing to set by hand.")


def main(program=None, robot_path=None, scenario_path=None, speed=1.0, fresh_sd=False, autostart=True):
    root = tk.Tk()
    try:
        ttk.Style().theme_use("vista" if sys.platform == "win32" else "clam")
    except tk.TclError:
        pass
    app = App(root, program, robot_path, scenario_path, speed, fresh_sd)
    if autostart and program:
        root.after(200, app.start)
    root.mainloop()
