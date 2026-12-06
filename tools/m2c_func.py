#!/usr/bin/env python3
"""First-draft C for one unmatched function, via m2c.

    python3 tools/m2c_func.py src/main/string_utils.c rs_strcasecmp
    python3 tools/m2c_func.py src/main/string_utils.c rs_strcasecmp -- --stack-structs

The context is the C file itself, preprocessed with M2CTX defined (which turns
INCLUDE_ASM into nothing), so every type and prototype the file already sees is
available to m2c. Arguments after "--" are passed through to m2c.
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
M2C = os.path.expanduser("~/venvs/rogue_squadron64/bin/m2c")


def main():
    argv = sys.argv[1:]
    extra = []
    if "--" in argv:
        i = argv.index("--")
        argv, extra = argv[:i], argv[i + 1:]
    if len(argv) != 2:
        sys.exit(__doc__)
    os.chdir(ROOT)
    src = os.path.relpath(os.path.abspath(argv[0]), ROOT).replace(os.sep, "/")
    func = argv[1]
    text = open(src, errors="replace").read()
    m = re.search(r'INCLUDE_ASM\("([^"]+)",\s*' + re.escape(func) + r"\)", text)
    folder = m.group(1) if m else "asm/nonmatchings/" + src[4:-2]
    asm = f"{folder}/{func}.s"
    if not os.path.exists(asm):
        sys.exit(f"no assembly at {asm}")
    with tempfile.TemporaryDirectory(prefix="m2c_") as tmp:
        ctx = os.path.join(tmp, "ctx.c")
        r = subprocess.run(["mips-linux-gnu-cpp", "-I", "./include/", "-I", "./ultralib/include/",
                            "-D_LANGUAGE_C", "-DM2CTX", "-E", "-P", "-lang-c", src, "-o", ctx],
                           text=True, capture_output=True)
        if r.returncode:
            sys.exit("cpp failed:\n" + r.stderr)
        # m2c's C parser does not know GCC extensions.
        c = open(ctx, errors="replace").read()
        c = re.sub(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)", "", c)
        c = re.sub(r"\b__extension__\b|\b__inline__\b|\b__inline\b", "", c)
        open(ctx, "w").write(c)
        cmd = [M2C, "-t", "mips-gcc-c", "--context", ctx, "-f", func] + extra + [asm]
        r = subprocess.run(cmd, text=True, capture_output=True)
        if r.returncode and "--context" in cmd:
            sys.stderr.write("m2c failed with the file as context; retrying without context.\n")
            sys.stderr.write(r.stderr[-1500:] + "\n")
            r = subprocess.run([M2C, "-t", "mips-gcc-c", "-f", func] + extra + [asm],
                               text=True, capture_output=True)
        sys.stdout.write(r.stdout)
        sys.stderr.write(r.stderr)
        return r.returncode


if __name__ == "__main__":
    sys.exit(main())
