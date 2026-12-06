#!/usr/bin/env python3
"""Check that every `NON_MATCHING` draft still compiles and that the score in its comment is still right.

    python3 tools/audit/check_drafts.py                 every draft in src/
    python3 tools/audit/check_drafts.py src/main/x.c    the drafts of some files

For each draft (an INCLUDE_ASM line followed by `#if 0`, a `// NON_MATCHING: score N - ...` comment, the function
and `#endif`), a copy of the file with that draft switched on is written to a temporary directory outside the
repository and compiled with the file's Makefile settings, then compared with build/ref like check_func.py does.
The repository is never written, so this is safe while other work is going on (build/ref must be current).

One line per draft: OK (score as written), CHANGED (compiles, score differs), MATCH (the draft now matches: enable
it with tools/try_enable_drafts.py), NOSCORE (the comment has no score) or FAILED (does not compile). Exit status
1 if any draft FAILED.
"""
import glob
import io
import os
import re
import shutil
import sys
import tempfile
from contextlib import redirect_stdout

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import check_func  # noqa: E402

PAT = re.compile(r'INCLUDE_ASM\("[^"]+", (\w+)\);(\r?\n)\s*#if 0\r?\n((?://[^\n]*\n)*)')
SCORE = re.compile(r"NON_MATCHING:\s*score\s*(\d+)")


def drafts_in(path):
    s = open(path, newline="").read()
    for m in PAT.finditer(s):
        end = s.index("#endif", m.end())
        body = s[m.end():end]
        if "#if" in body:
            continue
        nl = m.group(2)
        tail = s[end + len("#endif"):]
        tail = tail[len(nl):] if tail.startswith(nl) else tail
        enabled = s[:m.start()] + body.rstrip("\r\n") + nl + tail
        sm = SCORE.search(m.group(3))
        yield m.group(1), int(sm.group(1)) if sm else None, m.group(3).strip(), enabled


def main():
    os.chdir(ROOT)
    files = sys.argv[1:] or [p for p in sorted(glob.glob("src/**/*.c", recursive=True))
                             if "NON_MATCHING" in open(p, errors="replace").read()]
    failed = 0
    count = 0
    for path in files:
        src = os.path.relpath(os.path.abspath(path), ROOT).replace(os.sep, "/")
        cc, opt, extra = check_func.makefile_flags(src)
        for name, written, comment, enabled in drafts_in(src):
            count += 1
            tmp = tempfile.mkdtemp(prefix="checkdraft_")
            try:
                copy = os.path.join(tmp, os.path.basename(src))
                with open(copy, "w", newline="") as fh:
                    fh.write(enabled)
                buf = io.StringIO()
                try:
                    with redirect_stdout(buf):
                        obj = check_func.compile_file(copy, tmp, cc, opt, extra)
                        _ok, scores = check_func.check(src, obj, [name], False, quiet=True)
                except SystemExit as e:
                    failed += 1
                    first = str(e).strip().splitlines()
                    print(f"FAILED  {src} {name}: {first[0] if first else 'compile failed'}")
                    for line in first[1:6]:
                        print("        " + line)
                    continue
                got = scores.get(name)
                gm = re.search(r"score=(\d+)", str(got))
                got_n = 0 if got == "MATCH" else (int(gm.group(1)) if gm else -1)
                if got == "MATCH":
                    status = "MATCH  "
                elif written is None:
                    status = "NOSCORE"
                elif got_n == written:
                    status = "OK     "
                else:
                    status = "CHANGED"
                print(f"{status} {src} {name}: comment score {written}, now {got}")
            finally:
                shutil.rmtree(tmp, ignore_errors=True)
    print(f"{count} drafts checked, {failed} failed to compile")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
