"""Make CPython behave like the brain's MicroPython for the program under test.

* Imports: only modules the firmware has (vex, math, time, sys, gc, struct, io,
  json, re, random, ...) plus .py files on the SD card ("/usd", like sys.path on
  the brain) and any library folders the robot config adds. Anything else
  raises ImportError, the same as on the robot.
* dir(), eval() and exec() with no namespace use MicroPython's scoping: inside
  a function they see the *main script's* names, not the function's locals.
  ACPv1.start() and MC.MotorConfig() depend on this to find motors.
* Parameter annotations are never evaluated (MicroPython ignores them), so
  `def f(m: List[Motor])` works without importing List.
* open() only reaches the SD card through "/usd/..." paths.
* MicroPython-only names: time.ticks_us/ticks_ms/ticks_diff/sleep_ms, gc.mem_alloc,
  sys.print_exception, micropython.const, ustruct, uio.StringIO(size).
"""

import __future__
import ast
import builtins
import inspect
import io as _io
import os
import struct as _struct
import sys as _real_sys
import time as _real_time
import traceback
import types

_ANNOTATIONS_FLAG = __future__.annotations.compiler_flag

# Modules the RidgePy firmware build has (genhdr/moduledefs.h), served by CPython's version.
PASSTHROUGH = {"math", "cmath", "random", "json", "re", "array", "binascii", "collections",
               "errno", "hashlib", "heapq", "select", "string", "weakref", "builtins"}


_F32 = _struct.Struct("<f")


def mp_float_repr(v):
    """How the brain's MicroPython (32-bit floats) prints a float: the shortest
    decimal that reads back as the same 32-bit value, e.g. -81.19078 rather than
    CPython's -81.19078063964844."""
    if v != v:
        return "nan"
    if v in (float("inf"), float("-inf")):
        return "inf" if v > 0 else "-inf"
    try:
        f = _F32.unpack(_F32.pack(v))[0]
    except OverflowError:
        return "inf" if v > 0 else "-inf"
    if f == 0.0:
        return "-0.0" if str(f).startswith("-") else "0.0"
    for prec in range(1, 10):
        text = "%.*g" % (prec, f)
        if _F32.unpack(_F32.pack(float(text)))[0] == f:
            break
    if "e" in text:
        mant, exp = text.split("e")
        e = int(exp)
        if -5 <= e < 16:
            text = repr(float(text))       # expand like CPython does in this range
        else:
            text = "%se%s%02d" % (mant, "-" if e < 0 else "+", abs(e))
    if "." not in text and "e" not in text and "n" not in text:
        text += ".0"
    return text


def mp_repr(obj):
    if type(obj) is float or type(obj) is _MpFloat:
        return mp_float_repr(obj)
    if type(obj) is list:
        return "[" + ", ".join(mp_repr(x) for x in obj) + "]"
    if type(obj) is tuple:
        return "(" + ", ".join(mp_repr(x) for x in obj) + ("," if len(obj) == 1 else "") + ")"
    if type(obj) is dict:
        return "{" + ", ".join("%s: %s" % (mp_repr(k), mp_repr(v)) for k, v in obj.items()) + "}"
    return repr(obj)


def mp_str(obj=""):
    if type(obj) in (float, list, tuple, dict, _MpFloat):
        return mp_repr(obj)
    return str(obj)


class _MpFloat(float):
    """A float that %s / {} prints the MicroPython way; %f, %d and maths are unchanged."""

    def __str__(self):
        return mp_float_repr(self)

    __repr__ = __str__


def _mp_arg(a):
    if type(a) is float:
        return _MpFloat(a)
    if type(a) in (list, tuple, dict):
        return _MpText(mp_repr(a))
    return a


class _MpText(str):
    """Stands in for a list/tuple/dict inside %s or {} so floats in it print right."""

    def __repr__(self):
        return str.__str__(self)


def _mp_mod(left, right):
    """`a % b` with MicroPython's rules: bytes formatting accepts any object for %s,
    and floats print with 32-bit precision."""
    if isinstance(left, (bytes, bytearray)):
        args = right if isinstance(right, tuple) else (right,)
        conv = args
        fmt = left.decode("latin-1").replace("%b", "%s")
        if isinstance(right, dict):
            text = fmt % right
        else:
            text = fmt % (conv if isinstance(right, tuple) else conv[0])
        out = text.encode("utf-8", "replace")
        return bytearray(out) if isinstance(left, bytearray) else out
    if isinstance(left, str):
        if type(right) is tuple:
            right = tuple(_MpFloat(a) if type(a) is float else a for a in right)
        elif type(right) is float:
            right = _MpFloat(right)
    return left % right


def _mp_format(fmt, *args, **kwargs):
    if not isinstance(fmt, str):
        return fmt.format(*args, **kwargs)
    return fmt.format(*[_mp_arg(a) for a in args], **{k: _mp_arg(v) for k, v in kwargs.items()})


class _ModRewriter(ast.NodeTransformer):
    """Make CPython print and format like the brain's MicroPython:
    x % y -> __mp_mod__(x, y); str(x) -> __mp_str__(x); f"{x}" -> f"{__mp_str__(x)}";
    "...".format(...) -> __mp_format__("...", ...)."""

    def _call(self, name, args, node):
        return ast.copy_location(ast.Call(func=ast.Name(id=name, ctx=ast.Load()), args=args, keywords=[]), node)

    def visit_BinOp(self, node):
        self.generic_visit(node)
        if isinstance(node.op, ast.Mod) and not (isinstance(node.left, ast.Constant) and isinstance(node.left.value, (int, float))):
            return self._call("__mp_mod__", [node.left, node.right], node)
        return node

    def visit_Call(self, node):
        self.generic_visit(node)
        f = node.func
        if isinstance(f, ast.Name) and f.id == "str" and len(node.args) == 1 and not node.keywords:
            return self._call("__mp_str__", node.args, node)
        if (isinstance(f, ast.Attribute) and f.attr == "format" and isinstance(f.value, ast.Constant)
                and isinstance(f.value.value, str)):
            call = ast.Call(func=ast.Name(id="__mp_format__", ctx=ast.Load()), args=[f.value] + node.args,
                            keywords=node.keywords)
            return ast.copy_location(call, node)
        return node

    def visit_FormattedValue(self, node):
        self.generic_visit(node)
        if node.format_spec is None and node.conversion in (-1, 115):
            node.value = self._call("__mp_str__", [node.value], node.value)
            node.conversion = -1
        elif node.format_spec is None and node.conversion == 114:
            node.value = self._call("__mp_repr__", [node.value], node.value)
            node.conversion = -1
        return node


def mp_compile_source(src, filename, mode):
    tree = ast.parse(src, filename, mode)
    tree = ast.fix_missing_locations(_ModRewriter().visit(tree))
    return compile(tree, filename, mode, _ANNOTATIONS_FLAG, True)


class _StringIO(_io.StringIO):
    """uio.StringIO also accepts a preallocation size."""

    def __init__(self, initial=""):
        super().__init__("" if isinstance(initial, int) else initial)


class _BytesIO(_io.BytesIO):
    def __init__(self, initial=b""):
        super().__init__(b"" if isinstance(initial, int) else initial)


class ProgramEnv:
    def __init__(self, kernel, world, sd_dir, lib_dirs=(), console=None):
        self.kernel = kernel
        self.world = world
        self.sd_dir = sd_dir
        self.paths = [sd_dir] + [d for d in lib_dirs if d]
        self.modules = {}            # user modules (what sys.modules shows the program)
        self.main_dict = None
        self.console = console or (lambda text: None)
        self.sim_modules = {}
        self.builtins = self._make_builtins()
        self._build_sim_modules()

    # ------------------------------------------------------------------ builtins
    def _make_builtins(self):
        b = dict(builtins.__dict__)
        env = self

        def _frame_locals(frame):
            if frame.f_code.co_flags & inspect.CO_OPTIMIZED:      # a function frame
                return env.main_dict if env.main_dict is not None else frame.f_globals
            return frame.f_locals                                  # module / class body

        def mp_dir(*args):
            if args:
                return builtins.dir(*args)
            return sorted(_frame_locals(_real_sys._getframe(1)).keys())

        def mp_eval(source, globals=None, locals=None):
            if globals is None:
                f = _real_sys._getframe(1)
                globals, locals = f.f_globals, _frame_locals(f)
            if isinstance(source, str):
                source = mp_compile_source(source, "<string>", "eval")
            return builtins.eval(source, globals, locals)

        def mp_exec(source, globals=None, locals=None):
            if globals is None:
                f = _real_sys._getframe(1)
                globals, locals = f.f_globals, _frame_locals(f)
            if isinstance(source, str):
                source = mp_compile_source(source, "<string>", "exec")
            return builtins.exec(source, globals, locals)

        def mp_compile(source, filename, mode, flags=0, dont_inherit=False, optimize=-1):
            if isinstance(source, (bytes, bytearray)):
                source = source.decode("utf-8")
            return mp_compile_source(source, filename, mode)

        def mp_open(file, mode="r", *args, **kw):
            path = str(file)
            if not path.startswith("/usd/"):
                env.world.warn_once(("open", path), "open(%r): on the brain only '/usd/...' paths reach the SD card; this raises OSError there too" % path)
                raise OSError(2, "ENOENT")
            if not getattr(env, "sd_inserted", True):
                raise OSError(19, "No SD card")
            real = os.path.join(env.sd_dir, *path[5:].split("/"))
            if any(c in mode for c in "wa") and not os.path.isdir(os.path.dirname(real) or "."):
                raise OSError(2, "ENOENT")
            if "b" in mode:
                return builtins.open(real, mode)
            # like the brain: UTF-8 and no "\r\n" translation, also on Windows
            return builtins.open(real, mode, encoding="utf-8", newline="")

        def mp_print(*args, sep=" ", end="\n", file=None, flush=False):
            text = sep.join(mp_str(a) for a in args) + end
            if file is not None and file not in (_real_sys.stdout, _real_sys.stderr):
                file.write(text)
                return
            env.kernel.api(20.0)
            env.console(text)

        def mp_input(prompt=""):
            raise OSError("input() has nothing to read from in the simulator")

        def mp_import(name, globals=None, locals=None, fromlist=(), level=0):
            return env.import_module(name, globals, fromlist, level)

        b.update(dir=mp_dir, eval=mp_eval, exec=mp_exec, compile=mp_compile, open=mp_open,
                 print=mp_print, input=mp_input, __import__=mp_import, __mp_mod__=_mp_mod,
                 __mp_str__=mp_str, __mp_repr__=mp_repr, __mp_format__=_mp_format)
        for name in ("exit", "quit", "copyright", "credits", "license", "help"):
            b.pop(name, None)
        return b

    # ------------------------------------------------------------------ MicroPython modules
    def _build_sim_modules(self):
        k = self.kernel
        env = self
        epoch = _real_time.time()

        t = types.ModuleType("time")
        t.ticks_ms = lambda: int(k.now_us // 1000)
        t.ticks_us = lambda: int(k.now_us)
        t.ticks_cpu = lambda: int(k.now_us)
        t.ticks_diff = lambda a, b: a - b
        t.ticks_add = lambda a, b: a + b
        t.sleep = lambda s: k.sleep_us(s * 1e6)
        t.sleep_ms = lambda ms: k.sleep_us(ms * 1000.0)
        t.sleep_us = lambda us: k.sleep_us(us)
        t.time = lambda: epoch + k.now_us / 1e6
        t.time_ns = lambda: int((epoch + k.now_us / 1e6) * 1e9)
        t.localtime = _real_time.localtime
        t.gmtime = _real_time.gmtime
        t.mktime = _real_time.mktime
        self.sim_modules["time"] = self.sim_modules["utime"] = t

        g = types.ModuleType("gc")
        g.collect = lambda *a: 0
        g.mem_alloc = lambda: 180000 + 4000 * len(env.modules)
        g.mem_free = lambda: 1024 * 1024 - g.mem_alloc()
        g.enable = g.disable = lambda: None
        g.isenabled = lambda: True
        g.threshold = lambda *a: -1
        self.sim_modules["gc"] = g

        s = types.ModuleType("sys")

        def print_exception(exc, file=None):
            text = "".join(format_exception(exc))
            if file is None:
                env.console(text)
            else:
                file.write(text)
        s.print_exception = print_exception
        s.modules = self.modules
        s.path = ["", ".frozen", "/usd"]
        s.argv = []
        s.version = "3.4.0; MicroPython (BrainSim)"
        s.version_info = (3, 4, 0)
        s.implementation = types.SimpleNamespace(name="micropython", version=(1, 24, 0), _machine="VEX V5 (BrainSim)")
        s.platform = "pros"
        s.byteorder = "little"
        s.maxsize = 2 ** 31 - 1

        class _Out:
            def write(self, text):
                env.console(str(text))
                return len(text)

            def flush(self):
                pass
        s.stdout = s.stderr = _Out()
        s.stdin = None

        def _exit(code=0):
            raise SystemExit(code)
        s.exit = _exit
        self.sim_modules["sys"] = s

        st = types.ModuleType("struct")
        for name in ("pack", "pack_into", "unpack", "unpack_from", "calcsize"):
            setattr(st, name, getattr(_struct, name))
        self.sim_modules["struct"] = self.sim_modules["ustruct"] = st

        uio = types.ModuleType("io")
        uio.StringIO = _StringIO
        uio.BytesIO = _BytesIO
        uio.open = self.builtins["open"]
        self.sim_modules["io"] = self.sim_modules["uio"] = uio

        mp = types.ModuleType("micropython")
        mp.const = lambda x: x
        mp.opt_level = lambda *a: 0
        mp.mem_info = lambda *a: env.console("mem: total=%d, current=%d\n" % (1024 * 1024, g.mem_alloc()))
        mp.qstr_info = lambda *a: None
        mp.alloc_emergency_exception_buf = lambda n: None
        mp.schedule = lambda fn, arg: k.spawn("schedule", fn, (arg,))
        mp.heap_lock = mp.heap_unlock = lambda: 0
        mp.stack_use = lambda: 0
        self.sim_modules["micropython"] = mp

    # ------------------------------------------------------------------ import system
    def import_module(self, name, globals=None, fromlist=(), level=0):
        if level > 0:
            pkg = (globals or {}).get("__package__") or ""
            if not pkg:
                modname = (globals or {}).get("__name__", "")
                is_pkg = "__path__" in (globals or {})
                pkg = modname if is_pkg else modname.rpartition(".")[0]
            parts = pkg.split(".") if pkg else []
            if level > 1:
                parts = parts[:len(parts) - (level - 1)]
            base = ".".join(parts)
            full = base + ("." + name if name else "") if base else name
            mod = self._load_dotted(full)
            if not name:
                mod = self._load_dotted(base)
            target = mod
        else:
            target = self._load_dotted(name)
        if fromlist:
            for item in fromlist:
                if item == "*" or hasattr(target, item):
                    continue
                sub = target.__name__ + "." + item
                if hasattr(target, "__path__"):
                    try:
                        setattr(target, item, self._load_dotted(sub))
                    except ImportError:
                        pass
            return target
        if level > 0:
            return target
        top = name.split(".")[0]
        return self._load_dotted(top)

    def _load_dotted(self, name):
        parts = name.split(".")
        mod = None
        for i in range(len(parts)):
            mod = self._load_one(".".join(parts[: i + 1]), mod)
        return mod

    def _load_one(self, full, parent):
        if full in self.modules:
            return self.modules[full]
        if parent is None:
            if full == "vex":
                return self.vex_module
            if full in self.sim_modules:
                return self.sim_modules[full]
            if full in PASSTHROUGH:
                return __import__(full)
            if full in ("_thread",):
                raise ImportError("_thread is available on the brain but not simulated; use vex.Thread")
            if full == "asyncio" or full == "uasyncio":
                raise ImportError("no module named '%s' (asyncio is not simulated)" % full)
            search = self.paths
        else:
            search = list(getattr(parent, "__path__", []))
            if not search:
                raise ImportError("no module named '%s'" % full)
        leaf = full.rpartition(".")[2]
        for d in search:
            pkg_dir = os.path.join(d, leaf)
            init = os.path.join(pkg_dir, "__init__.py")
            if os.path.isfile(init):
                return self._exec_module(full, init, package_dir=pkg_dir, parent=parent)
            f = os.path.join(d, leaf + ".py")
            if os.path.isfile(f):
                return self._exec_module(full, f, parent=parent)
        if parent is None:
            raise ImportError("no module named '%s' (not built into the brain and not found on the SD card)" % full)
        raise ImportError("no module named '%s'" % full)

    def _exec_module(self, full, path, package_dir=None, parent=None):
        mod = types.ModuleType(full)
        mod.__file__ = path
        mod.__builtins__ = self.builtins
        if package_dir:
            mod.__path__ = [package_dir]
            mod.__package__ = full
        else:
            mod.__package__ = full.rpartition(".")[0]
        self.modules[full] = mod
        try:
            code = self.compile_file(path)
            exec(code, mod.__dict__)
        except BaseException:
            self.modules.pop(full, None)
            raise
        if parent is not None:
            setattr(parent, full.rpartition(".")[2], mod)
        return mod

    @staticmethod
    def compile_file(path):
        with open(path, "r", encoding="utf-8") as f:
            src = f.read()
        return mp_compile_source(src, path, "exec")

    def run_main(self, path):
        """Run the program the way the firmware runs frozen main.py: as __main__."""
        code = self.compile_file(path)
        g = {"__name__": "__main__", "__file__": path, "__builtins__": self.builtins}
        self.main_dict = g
        self.modules["__main__"] = types.SimpleNamespace(**{"__name__": "__main__"})
        exec(code, g)


_SIM_DIR = os.path.dirname(os.path.abspath(__file__))


def format_exception(exc, tb=None):
    """Traceback text with the simulator's own frames left out."""
    if isinstance(exc, tuple):
        etype, value, tb = exc
    else:
        etype, value, tb = type(exc), exc, exc.__traceback__
    frames = [f for f in traceback.extract_tb(tb) if not os.path.abspath(f.filename).startswith(_SIM_DIR)]
    out = ["Traceback (most recent call last):\n"]
    for f in frames:
        out.append('  File "%s", line %d, in %s\n' % (f.filename, f.lineno, f.name))
        if f.line:
            out.append("    %s\n" % f.line.strip())
    tail = traceback.format_exception_only(etype, value)
    if isinstance(value, OSError) and etype is not OSError:
        # MicroPython only has OSError; CPython picks a subclass from errno
        tail = [line.replace(etype.__name__, "OSError", 1) for line in tail]
    out.extend(tail)
    return out
