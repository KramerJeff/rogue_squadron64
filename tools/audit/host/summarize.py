#!/usr/bin/env python3
"""Summarise a host sanitizer run: result counts per suite and every distinct sanitizer report.

usage: summarize.py <logs dir>

A report is keyed by its kind and the first stack frame inside the repository's src/ tree (or the harness, if no
game frame is on the stack). Each distinct report is printed once, with the number of runs that hit it, one
example log and the frames of that example.
"""
import collections
import os
import re
import sys

FRAME = re.compile(r"^\s*#(\d+) 0x[0-9a-f]+ in (\S+) (\S+?):(\d+)(?::\d+)?")
UB = re.compile(r"^(\S+?):(\d+):(\d+): runtime error: (.*)$")
ASAN = re.compile(r"ERROR: (AddressSanitizer|LeakSanitizer): ([\w-]+)")
ALLOCATORS = ("malloc", "calloc", "rs_malloc", "rs_zcalloc", "zcalloc", "host_malloc_exact")


def short(path):
    for key in ("/src/", "/tools/audit/host/", "/build/gen/"):
        i = path.find(key)
        if i >= 0:
            return path[i + 1:]
    return os.path.basename(path)


def first_game_frame(frames):
    for fn, loc in frames:
        if "src/" in loc:
            return fn, loc
    for fn, loc in frames:
        if "tools/audit/host" in loc or "build/gen" in loc:
            return fn, loc
    return frames[0] if frames else ("?", "?")


def parse_err(text):
    reports = []
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        m = ASAN.search(line)
        u = UB.match(line)
        if m or u:
            frames = []
            j = i + 1
            while j < len(lines) and len(frames) < 12:
                f = FRAME.match(lines[j])
                if f:
                    frames.append((f.group(2), short(f.group(3)) + ":" + f.group(4)))
                elif frames and not lines[j].strip():
                    break
                elif m and lines[j].startswith("SUMMARY"):
                    break
                j += 1
            if m:
                kind = f"{m.group(1)}: {m.group(2)}"
                if m.group(1) == "LeakSanitizer":
                    # one key per allocation site: the first game frame of each leak block
                    for k in range(i, len(lines)):
                        if lines[k].startswith(("Direct leak", "Indirect leak")):
                            fr = []
                            for k2 in range(k + 1, min(k + 14, len(lines))):
                                f = FRAME.match(lines[k2])
                                if f:
                                    fr.append((f.group(2), short(f.group(3)) + ":" + f.group(4)))
                                elif fr:
                                    break
                            # key by the first frame past the allocator wrappers, without the byte count, so
                            # the same leak with different sizes is one report
                            caller = [x for x in fr if x[0] not in ALLOCATORS]
                            fn, loc = first_game_frame(caller or fr)
                            leak = lines[k].split(" of ")[0].strip()  # "Direct leak" / "Indirect leak"
                            reports.append((f"{kind} ({leak})", fn, loc, fr))
                    i = len(lines)
                    continue
                detail = ""
                for k in range(i, min(i + 40, len(lines))):
                    if " is located " in lines[k]:
                        detail = re.sub(r"0x[0-9a-f]+", "ADDR", lines[k].strip())
                        break
                fn, loc = first_game_frame(frames)
                reports.append((kind, fn, loc, frames + ([("detail", detail)] if detail else [])))
            else:
                msg = re.sub(r"-?\b\d+(\.\d+)?(e[+-]?\d+)?\b", "N", u.group(4))
                msg = re.sub(r"0x[0-9a-f]+", "ADDR", msg)
                loc = short(u.group(1)) + ":" + u.group(2)
                fn, _ = first_game_frame(frames) if frames else ("?", loc)
                reports.append(("UBSan: " + msg, fn, loc, frames))
            i = j
            continue
        if line.startswith(("HARNESS-FATAL", "HARNESS-STUB")):
            reports.append((line.strip(), "-", "-", []))
        i += 1
    return reports


def main():
    root = sys.argv[1]
    results = collections.Counter()
    nonok = collections.defaultdict(list)
    found = collections.OrderedDict()
    runs = 0
    for dp, _, files in sorted(os.walk(root)):
        suite = os.path.relpath(dp, root)
        for name in sorted(files):
            p = os.path.join(dp, name)
            if name.endswith(".out"):
                runs += 1
                for line in open(p, errors="replace"):
                    if line.startswith("RESULT "):
                        parts = line.split()
                        status = parts[3] if len(parts) > 3 else "?"
                        if parts[1].startswith(("fuzz#", "fuzzpieces#")):
                            status = "fuzzrun"
                        results[(suite, status)] += 1
                        if status not in ("ok", "decoded", "fuzzrun", "skipped") and len(nonok[(suite, status)]) < 400:
                            nonok[(suite, status)].append(line.strip())
                    elif line.startswith("exit="):
                        results[(suite, "process " + line.strip())] += 1
            elif name.endswith(".err"):
                text = open(p, errors="replace").read()
                for kind, fn, loc, frames in parse_err(text):
                    key = (kind, loc)
                    if key not in found:
                        found[key] = {"count": 0, "fn": fn, "example": p, "frames": frames, "suites": set()}
                    found[key]["count"] += 1
                    found[key]["suites"].add(suite)

    print(f"processes: {runs}")
    print("results:")
    for (suite, status), n in sorted(results.items()):
        print(f"  {suite:12s} {status:24s} {n}")
    for key, lines in sorted(nonok.items()):
        print(f"\nnon-ok results {key[0]} {key[1]} (first {min(len(lines), 15)} of {results[key]}):")
        for line in lines[:15]:
            print("  " + line)
    print(f"\ndistinct sanitizer reports: {len(found)}")
    for (kind, loc), info in found.items():
        print(f"\n* {kind}\n  at {info['fn']} {loc}  ({info['count']} hits; suites {', '.join(sorted(info['suites']))})")
        print(f"  example: {info['example']}")
        for fn, l in info["frames"][:8]:
            print(f"    {fn} {l}")


if __name__ == "__main__":
    main()
