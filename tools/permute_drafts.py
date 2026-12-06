#!/usr/bin/env python3
"""Run decomp-permuter over the NON_MATCHING drafts left in source files.

    python3 tools/permute_drafts.py src/main/musyx_synth.c src/main/texture_loader.c
    python3 tools/permute_drafts.py --time 600 --parallel 6 -j 2      # every file in src/
    python3 tools/permute_drafts.py --only funcA,funcB src/main/musyx_synth.c
    python3 tools/permute_drafts.py --seed --time 2400               # continue from the best candidates

A draft is the block the matching workers leave behind:

    INCLUDE_ASM("asm/nonmatchings/...", someFunction);
    #if 0
    // NON_MATCHING: score N - what differs
    void someFunction(...) { ... }
    #endif

For each draft this writes a scratch copy of the file with the draft enabled,
hands it to tools/permute_func.py, and at the end prints one line per function
with the permuter's base score and the best score it reached. Nothing in the
repository is modified; candidates are in ~/permuter_runs/<func>/output-*/.
With --seed, a function that already has candidates from an earlier run starts
from the best of them (kept as ~/permuter_runs/<func>/seed.c) instead of from
the draft, so "base" in the report is then that candidate's score.
A score-0 candidate still has to be carried back into the source by hand and
confirmed with tools/check_func.py (the permuter only scores .text).
"""
import argparse
import concurrent.futures
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNS = os.path.expanduser("~/permuter_runs")
DRAFT = re.compile(r'INCLUDE_ASM\("[^"]+", (\w+)\);\n\s*#if 0\n((?://[^\n]*\n)+)')


def find_drafts(src):
    text = open(src, errors="replace").read()
    out = []
    for m in DRAFT.finditer(text):
        if "NON_MATCHING" not in m.group(2):
            continue
        end = text.find("#endif\n", m.end())
        body = text[m.end():end]
        if end < 0 or "#if" in body:
            print(f"skipping {m.group(1)}: could not isolate the draft", file=sys.stderr)
            continue
        note = m.group(2).splitlines()[0][3:].strip()
        enabled = text[:m.start()] + body + text[end + len("#endif\n"):]
        out.append((m.group(1), note, enabled))
    return out


def best_candidate(func):
    """Path of the lowest-scoring source.c left by an earlier run, or None."""
    run = os.path.join(RUNS, func)
    found = []
    for d in os.listdir(run) if os.path.isdir(run) else []:
        m = re.fullmatch(r"output-(\d+)-(\d+)", d)
        if m and os.path.exists(os.path.join(run, d, "source.c")):
            found.append((int(m.group(1)), int(m.group(2)), os.path.join(run, d, "source.c")))
    return min(found)[2] if found else None


def run_one(src, func, enabled, seconds, threads, scratch, seed):
    path = os.path.join(scratch, func + ".c")
    open(path, "w").write(enabled)
    os.makedirs(os.path.join(RUNS, func), exist_ok=True)
    start = ["--source", path]
    if seed:
        kept = os.path.join(RUNS, func, "seed.c")
        best = best_candidate(func)
        if best:  # permute_func.py clears the output-* directories, so keep a copy
            shutil.copyfile(best, kept)
        if os.path.exists(kept):
            start = ["--base", kept]
    log = os.path.join(RUNS, func, "run.log")
    with open(log, "w") as f:
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "permute_func.py"), src, func,
                        *start, "--run", str(seconds), "-j", str(threads), "--stop-on-zero"],
                       stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, cwd=ROOT)
    text = open(log, errors="replace").read().replace("\r", "\n")
    base = re.search(r"base score = (\d+)", text)
    scores = [int(d.split("-")[1]) for d in os.listdir(os.path.join(RUNS, func)) if d.startswith("output-")]
    if base is None:
        tail = [l for l in text.splitlines() if l.strip()][-3:]
        return func, None, None, " | ".join(tail)[-200:]
    return func, int(base.group(1)), min(scores) if scores else None, ""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*", help="C files to scan (default: all of src/)")
    ap.add_argument("--time", type=int, default=600, help="seconds per function (default 600)")
    ap.add_argument("--parallel", type=int, default=6, help="functions permuted at once (default 6)")
    ap.add_argument("-j", type=int, default=2, help="permuter threads per function (default 2)")
    ap.add_argument("--only", help="comma-separated function names to restrict to")
    ap.add_argument("--skip", help="comma-separated function names to leave out")
    ap.add_argument("--seed", action="store_true", help="start from the best candidate of an earlier run")
    ap.add_argument("--list", action="store_true", help="only list the drafts found")
    args = ap.parse_args()
    os.chdir(ROOT)
    files = args.files or sorted(glob.glob("src/**/*.c", recursive=True))
    only = set(args.only.split(",")) if args.only else None
    skip = set(args.skip.split(",")) if args.skip else set()
    jobs = []
    for src in files:
        for func, note, enabled in find_drafts(src):
            if (only is None or func in only) and func not in skip:
                jobs.append((src, func, note, enabled))
    if args.list:
        for src, func, note, _ in jobs:
            print(f"{src}  {func}  [{note}]")
        print(f"{len(jobs)} drafts")
        return 0
    print(f"{len(jobs)} drafts, {args.time}s each, {args.parallel} at a time", flush=True)
    results = []
    with tempfile.TemporaryDirectory(prefix="drafts_") as scratch:
        with concurrent.futures.ThreadPoolExecutor(args.parallel) as pool:
            futs = {pool.submit(run_one, src, func, enabled, args.time, args.j, scratch, args.seed): (src, func)
                    for src, func, _note, enabled in jobs}
            for fut in concurrent.futures.as_completed(futs):
                src, func = futs[fut]
                func, base, best, err = fut.result()
                results.append((src, func, base, best, err))
                if base is None:
                    line = f"FAILED  {func}  ({src}): {err}"
                else:
                    shown = base if best is None else best
                    tag = "ZERO  " if best == 0 else ("better" if best is not None and best < base else "same  ")
                    line = f"{tag}  {func}  base={base} best={shown}  ({src})"
                print(line, flush=True)
    zero = [r for r in results if r[3] == 0]
    print(f"\n{len(zero)} of {len(results)} reached score 0: " + ", ".join(r[1] for r in zero))
    return 0


if __name__ == "__main__":
    sys.exit(main())
