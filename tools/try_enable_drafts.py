#!/usr/bin/env python3
"""Enable every `#if 0 // NON_MATCHING` draft that matches as written.

    python3 tools/try_enable_drafts.py src/main/font_and_player_anim.c [more files ...]
    python3 tools/try_enable_drafts.py --all

For each draft (an INCLUDE_ASM line followed by `#if 0`, comment lines, the function and `#endif`) the draft is
switched on and the whole file is checked with tools/check_func.py. If the file gives OBJECT MATCH the change is
kept, otherwise the file is restored. Useful after something a draft was blocked on has changed (rodata moved
into the file, a symbol renamed, a header fixed). Do not run it on a file a worker is editing.
"""
import glob
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAT = r'INCLUDE_ASM\("[^"]+", (\w+)\);(\r?\n)\s*#if 0\r?\n(?://[^\n]*\n)*'


def write(path, s):
    # Writes to /mnt/c from WSL sometimes fail with a transient PermissionError (a Windows file lock); retry so a
    # draft is never left switched on.
    for attempt in range(20):
        try:
            with open(path, "w", newline="") as f:
                f.write(s)
            return
        except PermissionError:
            if attempt == 19:
                raise
            time.sleep(0.5)


def check(path):
    r = subprocess.run([sys.executable, "tools/check_func.py", path], text=True, capture_output=True)
    out = (r.stdout + r.stderr).strip().splitlines()
    return bool(out) and "OBJECT MATCH" in out[-1], out[-2:]


def main():
    os.chdir(ROOT)
    files = sys.argv[1:]
    if files == ["--all"]:
        files = [p for p in sorted(glob.glob("src/**/*.c", recursive=True)) if "NON_MATCHING" in open(p, errors="replace").read()]
    if not files:
        sys.exit(__doc__)
    total = 0
    for path in files:
        names = [m.group(1) for m in re.finditer(PAT, open(path, newline="").read())]
        kept = []
        for name in names:
            s = open(path, newline="").read()
            m = next((m for m in re.finditer(PAT, s) if m.group(1) == name), None)
            if not m:
                continue
            end = s.index("#endif", m.end())
            body = s[m.end():end]
            if "#if" in body:
                continue  # nested conditional: not a plain draft
            nl = m.group(2)
            tail = s[end + len("#endif"):]
            tail = tail[len(nl):] if tail.startswith(nl) else tail
            write(path, s[:m.start()] + body.rstrip("\r\n") + nl + tail)
            if check(path)[0]:
                kept.append(name)
            else:
                write(path, s)
        ok, last = check(path)
        total += len(kept)
        print(f"{path}: enabled {len(kept)}/{len(names)}{': ' + ', '.join(kept) if kept else ''} :: {' / '.join(last)}")
    print(f"{total} drafts enabled")


if __name__ == "__main__":
    main()
