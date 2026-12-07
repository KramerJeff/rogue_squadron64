#!/usr/bin/env python3
"""Naming progress counts (docs/ROADMAP.md, "Naming and documentation plan").

    python3 tools/naming_progress.py            # the table
    python3 tools/naming_progress.py --top 40   # also the most-referenced D_* globals (uses in src/ and include/)
    python3 tools/naming_progress.py --files src/main/a.c ...   # the D_*/func_* names those files own

Needs a built build/tyler.elf.map.
"""

import argparse
import collections
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def walk(d, exts):
    for dirpath, _, filenames in os.walk(os.path.join(ROOT, d)):
        for fn in filenames:
            if os.path.splitext(fn)[1] in exts:
                yield os.path.join(dirpath, fn)


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--top", type=int, default=0)
    ap.add_argument("--files", nargs="*")
    args = ap.parse_args()

    # every symbol the linker map lists (data, bss, rodata and functions alike)
    map_syms = set(re.findall(r"^\s+0x[0-9a-f]+\s+([A-Za-z_][A-Za-z0-9_]*)\s*$",
                              read(os.path.join(ROOT, "build", "tyler.elf.map")), re.M))
    d_syms = {s for s in map_syms if s.startswith("D_")}

    c_files = list(walk("src", {".c"}))
    h_files = list(walk("include", {".h"}))
    word = re.compile(r"\b(?:D|func)_[A-Za-z0-9_]+\b")
    uses = collections.Counter()
    for p in c_files + h_files:
        uses.update(word.findall(read(p)))
    d_from_c = {s for s in d_syms if uses[s]}
    func_from_c = {s for s in uses if s.startswith("func_")}

    unk = re.compile(r"\bunk_?[0-9A-Fa-f]+[A-Za-z0-9_]*\b")
    arg = re.compile(r"\barg[0-9]+\b")
    unk_h = sum(len(unk.findall(read(p))) for p in h_files)
    unk_c = sum(len(unk.findall(read(p))) for p in c_files)
    arg_c = sum(len(arg.findall(read(p))) for p in c_files)

    if args.files is not None:
        # Owner of each D_*/func_* name: the .c file that defines a func_*, else the .c file using it most.
        per_file = {}
        for p in c_files:
            per_file[os.path.relpath(p, ROOT)] = collections.Counter(word.findall(read(p)))
        defs = {}
        def_re = re.compile(r"^(?!extern)[A-Za-z_][^;=()]*(func_[A-Za-z0-9_]+)\s*\([^;]*$", re.M)
        asm_re = re.compile(r"INCLUDE_ASM\([^,]+,\s*(func_[A-Za-z0-9_]+)\)")
        for f, _ in per_file.items():
            t = read(os.path.join(ROOT, f))
            for n in def_re.findall(t) + asm_re.findall(t):
                defs.setdefault(n, f)
        wanted = {os.path.normpath(f) for f in args.files}
        for name in sorted(uses):
            if name.startswith("D_") and name not in d_syms:
                continue
            users = {f: c[name] for f, c in per_file.items() if c[name]}
            if not users:
                continue
            owner = defs.get(name) or max(sorted(users), key=lambda f: users[f])
            if os.path.normpath(owner) not in wanted:
                continue
            others = ", ".join(os.path.basename(f) for f in sorted(users) if f != owner)
            print(f"{name:36} {owner:52} {users.get(owner, 0):4}/{sum(users.values()):4}  {others}")
        return

    rows = [
        ("Data symbols still named D_* (linker map)", len(d_syms)),
        ("... of those referenced from src/ or include/", len(d_from_c)),
        ("Functions still named func_* (referenced from C)", len(func_from_c)),
        ("unkXX struct fields (headers)", unk_h),
        ("unkXX struct fields (.c files)", unk_c),
        ("argN parameters in .c files", arg_c),
    ]
    for name, n in rows:
        print(f"| {name} | {n:,} |")
    if args.top:
        print()
        for s, c in sorted(((s, uses[s]) for s in d_from_c), key=lambda x: -x[1])[: args.top]:
            print(f"{c:5}  {s}")


if __name__ == "__main__":
    main()
