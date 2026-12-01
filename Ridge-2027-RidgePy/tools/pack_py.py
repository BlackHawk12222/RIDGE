"""Pack every .py file under src/ (subfolders included) into firmware/include/frozen_py.h.

Files keep their path relative to src/, with forward slashes:
    src/main.py               -> "main.py"   (also frozen_py::main_py)
    src/lib/util.py           -> "lib/util.py"       import lib.util
    src/drive/__init__.py     -> "drive/__init__.py" import drive  (a package)
firmware/src/main.cpp's import hook finds modules in this table, so no sys.path entry is needed.
"""
import os

PY_DIR = "src"
OUT_HEADER = os.path.join("firmware", "include", "frozen_py.h")
SKIP_DIRS = {"__pycache__", ".git", ".vscode"}
DELIM = "PY_EOF"


def find_py_files(root):
    files = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = sorted(d for d in dirnames if d not in SKIP_DIRS and not d.startswith("."))
        for name in sorted(filenames):
            if name.endswith(".py"):
                full = os.path.join(dirpath, name)
                files.append((os.path.relpath(full, root).replace(os.sep, "/"), full))
    return files


def main():
    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)
    files = find_py_files(PY_DIR)
    if not any(rel == "main.py" for rel, _ in files):
        raise SystemExit("[pack_py] py/main.py is missing")

    out = ["#pragma once", "#include <cstddef>", "", "namespace frozen_py {", ""]
    entries = []
    for i, (rel, full) in enumerate(files):
        with open(full, "r", encoding="utf-8") as f:
            code = f.read()
        if ")" + DELIM + '"' in code:
            raise SystemExit(f"[pack_py] {rel} contains ){DELIM}\" and can't be packed")
        var = f"file_{i}"
        # No newline after R"PY_EOF( : line 1 of the string must be line 1 of
        # the file, or every traceback line number is off by one.
        out.append(f"// {rel}")
        out.append(f'constexpr char {var}[] = R"{DELIM}({code}\n){DELIM}";')
        out.append("")
        entries.append((rel, var))
        if rel == "main.py":
            out.append(f"constexpr const char* main_py = {var};")
            out.append("")

    out.append("struct PyModule {")
    out.append("    const char* name;    // path relative to src/, e.g. \"drive/__init__.py\"")
    out.append("    const char* source;")
    out.append("    size_t size;         // bytes, without the terminating 0")
    out.append("};")
    out.append("")
    out.append(f"constexpr size_t MODULE_COUNT = {len(entries)};")
    out.append("constexpr PyModule MODULES[] = {")
    for rel, var in entries:
        out.append(f'    {{"{rel}", {var}, sizeof({var}) - 1}},')
    out.append("};")
    out.append("")
    out.append("} // namespace frozen_py")
    out.append("")

    with open(OUT_HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print(f"[pack_py] Packed {len(entries)} file(s) into {OUT_HEADER}")


if __name__ == "__main__":
    main()
