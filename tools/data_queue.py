#!/usr/bin/env python3
"""Guard the data link layout against two mistakes that the linker accepts silently.

    python3 tools/data_queue.py --check    exit 1 on a problem (--check is the default)

  stale assignment   a symbol defined in C that undefined_syms_auto.txt or undefined_funcs_auto.txt still assigns
  stale asm source   an asm/data file whose object provisional.ld no longer links
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

LD_OBJECT = re.compile(r"build/(asm/data/\S+\.o)\(")
ASSIGN = re.compile(r"^\s*(\w+)\s*=", re.M)


def read(path):
    with open(path, errors="replace") as f:
        return f.read()


def files_under(root, top, pattern):
    """Sorted paths, relative to root, of the files below top whose name matches pattern."""
    out = []
    for base, _dirs, files in os.walk(os.path.join(root, top)):
        out += [os.path.relpath(os.path.join(base, f), root).replace(os.sep, "/")
                for f in files if re.search(pattern, f)]
    return sorted(out)


def c_defined_data_symbols(root, objs):
    """{global data symbol: object that defines it}."""
    res = subprocess.run(["mips-linux-gnu-nm", "-g", "--defined-only", "-A", *objs],
                         cwd=root, capture_output=True, text=True, check=True)
    found = {}
    for line in res.stdout.splitlines():
        m = re.match(r"^(.*?):[0-9a-fA-F]+ ([DBCGS]) (\S+)$", line)
        if m:
            found.setdefault(m.group(3), m.group(1))
    return found


def stale_assignments(root, objs):
    assigned = {}
    for name in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt"):
        path = os.path.join(root, name)
        if os.path.exists(path):
            for sym in ASSIGN.findall(read(path)):
                assigned.setdefault(sym, name)
    return [f"stale assignment: {sym} is defined in {obj} but still assigned in {assigned[sym]}"
            for sym, obj in sorted(c_defined_data_symbols(root, objs).items()) if sym in assigned]


def stale_asm_sources(root):
    linked = set(LD_OBJECT.findall(read(os.path.join(root, "provisional.ld"))))
    return [f"stale asm source: {rel}" for rel in files_under(root, "asm/data", r"\.(data|bss|rodata)\.s$")
            if not rel.startswith("asm/data/libultra/") and rel != "asm/data/main_bss.bss.s"
            and rel[:-2] + ".o" not in linked]


def check(root):
    """(exit status, text to print)."""
    if shutil.which("mips-linux-gnu-nm") is None:
        return 1, "mips-linux-gnu-nm not found: cannot check for stale assignments\n"
    objs = files_under(root, "build/src", r"\.o$")
    if not objs:
        return 1, "no built objects under build/src: run make first\n"
    problems = stale_assignments(root, objs) + stale_asm_sources(root)
    if problems:
        return 1, "\n".join(problems) + f"\n{len(problems)} problems\n"
    return 0, "OK\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="run the check (the default)")
    ap.parse_args()
    code, text = check(ROOT)
    sys.stdout.write(text)
    return code


if __name__ == "__main__":
    sys.exit(main())
