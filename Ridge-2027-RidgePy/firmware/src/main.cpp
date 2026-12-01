#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <atomic>
#include <arm_neon.h>
#include "main.h"
#include "pros/apix.h"
#include "vex/font_init.h"
#include "vex/brain.hpp"
#include "frozen_py.h"
#include "mpthreadport.h"

// MicroPython specific headers (must be inside extern "C")
extern "C" {
    #include "py/obj.h"
    #include "py/runtime.h"
    #include "py/mpthread.h"
    bool capture_traceback_mode = false;
    char traceback_buffer[1024];
    extern const mp_print_t *PrintExeption; 
    extern size_t ValueExeptionList;

    // Core shared runtime execution wrappers
    void init_micropython(void* heap, size_t heap_size);
    int mp_do_str(const char* src, int input_kind);
    void vex_competition_callback(int event);

    // Keep ONLY this declaration line here. REMOVE the full function body definition.
    void mp_port_print_last_exception(void);
    void mp_port_wake_main(void);
    void mp_port_set_main_task(void* task);
}

// How often the idle MicroPython task takes the GIL to run scheduled callbacks
// when nothing wakes it sooner. It used to grab the GIL every 2 ms, which kept
// pulling it away from running Python threads.
static constexpr std::uint32_t GIL_POLL_MS = 15;
// mp_port_wake_main() lives in mp_port.c: libmpy.a goes in the cold package,
// and cold code can't call into main.cpp (hot package).

enum {
    VEX_COMPETITION_DRIVER_CONTROL = 0,
    VEX_COMPETITION_AUTONOMOUS = 1,
    VEX_COMPETITION_PRE_AUTON = 2,
    VEX_COMPETITION_DISABLED = 3,
};

#define MP_HEAP_SIZE (1024 * 1024) // 1 MiB Heap
static char mp_heap[MP_HEAP_SIZE];
static std::atomic_flag competition_event_lock = ATOMIC_FLAG_INIT;
static bool python_task_started = false;
static int pending_competition_event = -1;
static constexpr int STATUS_SCREEN_LINES = 8;
static int status_screen_line = 1;

static Screen status_screen;   // same LVGL backend as brain.screen

static void report_status(const char* message) {
    printf("%s\n", message);
    fflush(stdout);
    if (status_screen_line > STATUS_SCREEN_LINES) {
        status_screen.clear_screen(Color(0));
        status_screen_line = 1;
    }
    status_screen.set_cursor(status_screen_line++, 1);
    status_screen.print(message);
}

static void lock_competition_events() {
    while (competition_event_lock.test_and_set(std::memory_order_acquire)) {
    }
}

static void unlock_competition_events() {
    competition_event_lock.clear(std::memory_order_release);
}

static void queue_competition_event(int event) {
    lock_competition_events();
    if (!python_task_started) {
        pending_competition_event = event;
        unlock_competition_events();
        return;
    }
    unlock_competition_events();
    vex_competition_callback(event);
    mp_port_wake_main();
}

// ---- Imports from the packed src/ tree (frozen_py.h) ----
// pack_py.py packs every .py under src/ with its path ("drive/__init__.py").
// An __import__ hook installed before main.py looks modules up there first,
// so "import drive", "from lib.util import x" and relative imports work,
// and anything not packed (vex, math, SD-card files) falls back to the
// normal import. Sources are compiled straight from flash, never copied.
extern "C" {
    #include <string.h>
    #include "py/lexer.h"
    #include "py/compile.h"
    #include "py/objmodule.h"
}

static const frozen_py::PyModule* frozen_find(const char* path) {
    for (size_t i = 0; i < frozen_py::MODULE_COUNT; ++i) {
        if (strcmp(frozen_py::MODULES[i].name, path) == 0) return &frozen_py::MODULES[i];
    }
    return nullptr;
}

// _frozen_has("drive/__init__.py") -> True/False
static mp_obj_t frozen_has(mp_obj_t path_in) {
    return mp_obj_new_bool(frozen_find(mp_obj_str_get_str(path_in)) != nullptr);
}
static MP_DEFINE_CONST_FUN_OBJ_1(frozen_has_obj, frozen_has);

// _frozen_new("drive.motion") -> new module, already in sys.modules
static mp_obj_t frozen_new(mp_obj_t name_in) {
    return mp_obj_new_module(mp_obj_str_get_qstr(name_in));
}
static MP_DEFINE_CONST_FUN_OBJ_1(frozen_new_obj, frozen_new);

// _frozen_run(module, "drive/motion.py") runs the packed file as that module
static mp_obj_t frozen_run(mp_obj_t module_in, mp_obj_t path_in) {
    const frozen_py::PyModule* file = frozen_find(mp_obj_str_get_str(path_in));
    if (file == nullptr) {
        mp_raise_msg(&mp_type_ImportError, MP_ERROR_TEXT("packed file missing"));
    }
    mp_obj_dict_t* globals = mp_obj_module_get_globals(module_in);
    mp_lexer_t* lex = mp_lexer_new_from_str_len(qstr_from_str(file->name), file->source, file->size, 0);
    mp_parse_compile_execute(lex, MP_PARSE_FILE_INPUT, globals, globals);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(frozen_run_obj, frozen_run);

static const char FROZEN_IMPORT_PY[] = R"PY(
import builtins, sys
def _install(has, new, run, orig=builtins.__import__):
    mods = sys.modules
    own = set()  # modules loaded from the packed tree
    def load(full):
        if full in own:
            return mods[full]
        rel = full.replace('.', '/')
        if has(rel + '/__init__.py'):
            path, pkg = rel + '/__init__.py', True
        elif has(rel + '.py'):
            path, pkg = rel + '.py', False
        else:
            return None
        head, _, tail = full.rpartition('.')
        parent = load(head) if head else None
        m = new(full)
        m.__file__ = path
        if pkg:
            m.__path__ = rel
        own.add(full)
        try:
            run(m, path)
        except:
            own.discard(full)
            mods.pop(full, None)
            raise
        if parent is not None:
            setattr(parent, tail, m)
        return m
    def imp(name, g=None, l=None, fromlist=None, level=0):
        if level:
            base = g['__name__']
            if '__path__' not in g:
                base = base.rpartition('.')[0]
            for _ in range(level - 1):
                base = base.rpartition('.')[0]
            if not base:
                raise ImportError('relative import outside a package')
            full = base + '.' + name if name else base
        else:
            full = name
        parts = full.split('.')
        top = m = load(parts[0])
        if m is None:
            # not packed (vex, frozen asyncio, SD card): normal import
            return orig(name, g, l, fromlist, level)
        for i in range(2, len(parts) + 1):
            m = load('.'.join(parts[:i]))
            if m is None:
                return orig(name, g, l, fromlist, level)
        if fromlist:
            if hasattr(m, '__path__'):
                for f in fromlist:
                    if f != '*' and not hasattr(m, f):
                        load(full + '.' + f)
            return m
        return top
    builtins.__import__ = imp
_install(_frozen_has, _frozen_new, _frozen_run)
del _install, _frozen_has, _frozen_new, _frozen_run
)PY";

static void install_frozen_import() {
    mp_store_global(qstr_from_str("_frozen_has"), MP_OBJ_FROM_PTR(&frozen_has_obj));
    mp_store_global(qstr_from_str("_frozen_new"), MP_OBJ_FROM_PTR(&frozen_new_obj));
    mp_store_global(qstr_from_str("_frozen_run"), MP_OBJ_FROM_PTR(&frozen_run_obj));
    mp_do_str(FROZEN_IMPORT_PY, 1);
}

static void run_python_script(void* void_ptr) {
    init_micropython(mp_heap, sizeof(mp_heap));
    report_status("MP: ready");

    lock_competition_events();
    python_task_started = true;
    const int pending_event = pending_competition_event;
    pending_competition_event = -1;
    unlock_competition_events();
    if (pending_event >= 0) {
        vex_competition_callback(pending_event);
    }

    capture_traceback_mode = false;
    report_status("MicroPython: running script");
    install_frozen_import();
    int script_succeeded = mp_do_str(frozen_py::main_py, 1);

    while (true) {
        MP_THREAD_GIL_EXIT();
        pros::c::task_notify_take(true, GIL_POLL_MS);   // sleeps up to 15 ms, or until woken
        MP_THREAD_GIL_ENTER();
        mp_handle_pending(MP_HANDLE_PENDING_CALLBACKS_ONLY);
    }
}

void initialize() {

    Screen::init();                 // LVGL owns the screen; nothing uses pros::screen
    status_screen.set_font(MONO15);
    status_screen.clear_screen(Color(0));
    status_screen_line = 1;
    report_status("MP: initializing");

    pros::task_t task = pros::c::task_create(
        run_python_script, NULL, MP_PYTHON_TASK_PRIORITY, 0x4000,
        "MicroPython Script"
    );
    mp_port_set_main_task(task);
    if (task == nullptr) {
        report_status("ERROR: cannot start MicroPython task");
        return;
    }
    report_status("MP: script task started");
    status_screen.clear_screen(Color(0));
}

void autonomous() {
    queue_competition_event(VEX_COMPETITION_AUTONOMOUS);
    while (!pros::competition::is_disabled()) {
        pros::delay(10);
    }
}

void opcontrol() {
    queue_competition_event(VEX_COMPETITION_DRIVER_CONTROL);
    while (!pros::competition::is_disabled()) {
        pros::delay(10);
    }
}

void competition_initialize() {
    queue_competition_event(VEX_COMPETITION_PRE_AUTON);
}

void disabled() {
    queue_competition_event(VEX_COMPETITION_DISABLED);
}