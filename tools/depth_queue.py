#!/usr/bin/env python3
"""Work list for the depth pass: near-miss drafts and mid-sized functions nobody has drafted yet.

    python3 tools/depth_queue.py                 # summary, then both lists
    python3 tools/depth_queue.py --drafts        # only the drafts, lowest score first
    python3 tools/depth_queue.py --undrafted     # only functions of 201-800 instructions without a draft
    python3 tools/depth_queue.py --by-file       # one line per file: what a worker assigned to it would get
    python3 tools/depth_queue.py --min 201 --max 800   # change the size window for "undrafted"

A draft is an INCLUDE_ASM line followed by `#if 0`, a `// NON_MATCHING: score N - why` comment and the function.
Sizes are instruction counts from asm/nonmatchings. Files reserved by a table row in IN_PROGRESS.md are marked.
"""
import argparse
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from match_queue import INC, measure  # noqa: E402

DRAFT = re.compile(r'INCLUDE_ASM\("([^"]+)",\s*(\w+)\);\r?\n\s*#if 0\r?\n\s*//\s*NON_MATCHING:?\s*(?:score\s+(\d+))?\s*-?\s*([^\r\n]*)')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--drafts", action="store_true")
    ap.add_argument("--undrafted", action="store_true")
    ap.add_argument("--by-file", action="store_true")
    ap.add_argument("--min", type=int, default=201)
    ap.add_argument("--max", type=int, default=800)
    args = ap.parse_args()
    os.chdir(ROOT)
    reserved = "\n".join(l for l in open("IN_PROGRESS.md") if l.startswith("|")) if os.path.exists("IN_PROGRESS.md") else ""
    drafts, undrafted, giants, small = [], [], [], []
    for src in sorted(glob.glob("src/**/*.c", recursive=True)):
        text = open(src, errors="replace").read()
        drafted = {m.group(2): (int(m.group(3)) if m.group(3) else -1, m.group(4).strip()) for m in DRAFT.finditer(text)}
        mark = " RESERVED" if src in reserved else ""
        for folder, name in INC.findall(text):
            if name.startswith("fake_func"):
                continue
            p = f"{folder}/{name}.s"
            if not os.path.exists(p):
                continue
            n, fp, jt = measure(p)
            notes = ("float " if n and fp / n > 0.15 else "") + ("jump-table" if jt else "")
            if name in drafted:
                drafts.append((drafted[name][0], n, src + mark, name, drafted[name][1]))
            elif n > args.max:
                giants.append((n, src + mark, name, notes))
            elif n >= args.min:
                undrafted.append((n, src + mark, name, notes))
            else:
                small.append((n, src + mark, name, notes))
    show_all = not (args.drafts or args.undrafted or args.by_file)
    if show_all:
        buckets = [("score <= 10", lambda s: 0 <= s <= 10), ("score 11-30", lambda s: 10 < s <= 30),
                   ("score 31-80", lambda s: 30 < s <= 80), ("score > 80 or none", lambda s: s > 80 or s < 0)]
        print(f"{len(drafts)} drafts: " + ", ".join(f"{sum(1 for d in drafts if f(d[0]))} with {label}" for label, f in buckets))
        print(f"{len(undrafted)} functions of {args.min}-{args.max} instructions without a draft "
              f"({sum(u[0] for u in undrafted)} instructions)")
        print(f"{len(small)} smaller functions without a draft (breadth pass work), {len(giants)} larger than {args.max} (giants)")
        print()
    if args.by_file:
        files = {}
        for s, n, src, name, why in drafts:
            files.setdefault(src, [[], []])[0].append(f"{name} (score {s}, {n})")
        for n, src, name, notes in undrafted:
            files.setdefault(src, [[], []])[1].append(f"{name} ({n})")
        for src in sorted(files, key=lambda k: -(len(files[k][0]) + len(files[k][1]))):
            d, u = files[src]
            print(f"{src}: {len(d)} drafts, {len(u)} undrafted")
            if d:
                print("    drafts:    " + ", ".join(d))
            if u:
                print("    undrafted: " + ", ".join(u))
        return
    if show_all or args.drafts:
        print(f"{'score':>5} {'insns':>5}  {'function':<44} file / what differs")
        for s, n, src, name, why in sorted(drafts):
            print(f"{s if s >= 0 else '?':>5} {n:>5}  {name:<44} {src}\n{'':58}{why[:150]}")
        print()
    if show_all or args.undrafted:
        print(f"{'insns':>5}  {'function':<44} file")
        for n, src, name, notes in sorted(undrafted):
            print(f"{n:>5}  {name:<44} {src}  {notes}")


if __name__ == "__main__":
    try:
        main()
    except BrokenPipeError:  # output piped into head
        sys.stderr.close()
