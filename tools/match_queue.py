#!/usr/bin/env python3
"""List the C files that still have INCLUDE_ASM functions, one batch per file.

    python3 tools/match_queue.py            # table, most small functions first
    python3 tools/match_queue.py src/main/musyx_synth.c   # the functions left in one file

Columns: real functions left (fake_func padding excluded), how many fall in each
size bucket (instructions), share of float instructions, functions already in C,
whether the compiler is pinned in the Makefile, and whether IN_PROGRESS.md
reserves the file.
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INC = re.compile(r'INCLUDE_ASM\("([^"]+)",\s*(\w+)\)')
INS = re.compile(r"/\*\s+[0-9A-F]+\s+[0-9A-F]{8}\s+[0-9A-F]{8}\s+\*/\s+(\S+)")
FUNC_DEF = re.compile(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{}]*\)\s*\{", re.M)


def measure(path):
    n = fp = jt = 0
    for line in open(path, errors="replace"):
        m = INS.search(line)
        if not m:
            continue
        n += 1
        op = m.group(1)
        if op.endswith((".s", ".d")) or op in ("mtc1", "mfc1", "swc1", "lwc1"):
            fp += 1
        if op == "jr" and "$ra" not in line:
            jt += 1
    return n, fp, jt


def remaining(src):
    out = []
    text = open(src, errors="replace").read()
    for folder, name in INC.findall(text):
        if name.startswith("fake_func"):
            continue
        p = f"{folder}/{name}.s"
        if os.path.exists(p):
            out.append((name,) + measure(p))
    return out, text


def main():
    os.chdir(ROOT)
    if len(sys.argv) > 1:
        src = sys.argv[1]
        funcs, _ = remaining(src)
        for name, n, fp, jt in sorted(funcs, key=lambda f: f[1]):
            notes = []
            if n and fp / n > 0.15:
                notes.append("float")
            if jt:
                notes.append("jump table")
            print(f"  {n:5d}  {name:<52} {' '.join(notes)}")
        print(f"{len(funcs)} functions, {sum(f[1] for f in funcs)} instructions")
        return
    makefile = open("Makefile").read()
    # only the table rows reserve a file; the prose above the table also mentions files that are free again
    reserved = "\n".join(l for l in open("IN_PROGRESS.md") if l.startswith("|")) if os.path.exists("IN_PROGRESS.md") else ""
    rows = []
    for src in sorted(glob.glob("src/**/*.c", recursive=True)):
        funcs, text = remaining(src)
        if not funcs:
            continue
        sizes = [f[1] for f in funcs]
        total = sum(sizes)
        in_c = len(set(FUNC_DEF.findall(re.sub(r"#if 0.*?#endif", "", text, flags=re.S))))
        pinned = f"build/{src[:-2]}.s:" in makefile or (src.startswith("src/zlib") and "build/src/zlib/%.s" in makefile)
        rows.append((src, len(funcs), sum(s <= 100 for s in sizes), sum(100 < s <= 200 for s in sizes),
                     sum(200 < s <= 400 for s in sizes), sum(s > 400 for s in sizes), total,
                     100 * sum(f[2] for f in funcs) // max(total, 1), in_c,
                     "pinned" if pinned else ("default" if in_c else "unknown"),
                     "RESERVED" if src in reserved else ""))
    rows.sort(key=lambda r: (-(r[2] + r[3]), r[0]))
    print(f"{'file':<58}{'left':>5}{'<=100':>6}{'<=200':>6}{'<=400':>6}{'>400':>5}{'insns':>7}{'fp%':>5}{'inC':>5}  compiler  ")
    for r in rows:
        print(f"{r[0]:<58}{r[1]:>5}{r[2]:>6}{r[3]:>6}{r[4]:>6}{r[5]:>5}{r[6]:>7}{r[7]:>5}{r[8]:>5}  {r[9]:<8} {r[10]}")
    print(f"{len(rows)} files, {sum(r[1] for r in rows)} functions, {sum(r[6] for r in rows)} instructions")


if __name__ == "__main__":
    main()
