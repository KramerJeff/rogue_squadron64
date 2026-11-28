#!/usr/bin/env python3
"""Show what the permuter found for a function.

    python3 tools/permuter_best.py someFunction            # the function as written in the best candidate
    python3 tools/permuter_best.py someFunction --diff     # the candidate's diff.txt against the run's base.c
    python3 tools/permuter_best.py --list                  # every run directory with its best score

Candidates are in ~/permuter_runs/<func>/output-<score>-<n>/ (written by tools/permute_func.py and
tools/permute_drafts.py). The diff is relative to the base of that run: after `permute_drafts.py --seed` the base
was an earlier candidate, not the draft in the repository, so compare the printed function with the draft itself.
"""
import os
import re
import sys

RUNS = os.path.expanduser("~/permuter_runs")


def best(func):
    run = os.path.join(RUNS, func)
    found = []
    for d in os.listdir(run) if os.path.isdir(run) else []:
        m = re.fullmatch(r"output-(\d+)-(\d+)", d)
        if m and os.path.exists(os.path.join(run, d, "source.c")):
            found.append((int(m.group(1)), int(m.group(2)), os.path.join(run, d)))
    return min(found) if found else None


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if "--list" in sys.argv:
        for func in sorted(os.listdir(RUNS)) if os.path.isdir(RUNS) else []:
            b = best(func)
            print(f"{b[0] if b else '-':>6}  {func}")
        return
    if not args:
        sys.exit(__doc__)
    for func in args:
        b = best(func)
        if not b:
            print(f"{func}: no candidates in {RUNS}/{func}")
            continue
        print(f"=== {func}: score {b[0]} in {b[2]}")
        if "--diff" in sys.argv:
            print(open(os.path.join(b[2], "diff.txt"), errors="replace").read())
            continue
        s = open(os.path.join(b[2], "source.c"), errors="replace").read()
        m = None
        for m in re.finditer(r"^[A-Za-z_][^\n;{}]*\b" + re.escape(func) + r"\s*\([^;{]*\)\s*\{", s, re.M):
            pass
        if not m:
            print("function not found in source.c")
            continue
        depth = 0
        for j in range(m.end() - 1, len(s)):
            if s[j] == "{":
                depth += 1
            elif s[j] == "}":
                depth -= 1
                if depth == 0:
                    break
        print(s[m.start():j + 1])


if __name__ == "__main__":
    main()
