#!/usr/bin/env python3
"""Set up (and optionally run) decomp-permuter for one function.

    python3 tools/permute_func.py src/main/string_utils.c rs_strcmp              # set up only
    python3 tools/permute_func.py src/main/string_utils.c rs_strcmp --run 600 -j 4
    python3 tools/permute_func.py src/main/string_utils.c rs_strcmp -D TRY_DRAFT # extra cpp define

The function must currently be compiled as C in the file (swap the draft in for
its INCLUDE_ASM line, or guard the draft with a macro and pass -D). The work
directory is created under ~/permuter_runs/<func>/ in WSL, outside the repo:
base.c (the file preprocessed and pruned to this function), target.o (the
function's original assembly), compile.sh (the Makefile's pipeline for this
file) and settings.toml. Better candidates land in output-<score>-<n>/.

Needs ~/decomp-permuter (git clone https://github.com/simonlindholm/decomp-permuter)
and the project venv with `toml` installed.
"""
import argparse
import os
import re
import shlex
import shutil
import signal
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from check_func import ASFLAGS, COMPILERS, CPP, makefile_flags  # noqa: E402

PERMUTER = os.path.expanduser("~/decomp-permuter")
VENV_PY = os.path.expanduser("~/venvs/rogue_squadron64/bin/python")
RUNS = os.path.expanduser("~/permuter_runs")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src")
    ap.add_argument("func")
    ap.add_argument("-D", dest="defines", action="append", default=[], help="extra preprocessor define")
    ap.add_argument("--cc", choices=sorted(COMPILERS))
    ap.add_argument("--opt", help="O2 or O3, without the dash")
    ap.add_argument("--cflags", default=None, help="extra cc1 flags; write --cflags=-ffast-math")
    ap.add_argument("--source", help="read the C from this file instead (e.g. a scratch copy with the draft "
                                     "enabled); src still decides the compiler flags and the target asm")
    ap.add_argument("--base", help="use this already preprocessed file as base.c (e.g. source.c from an "
                                   "earlier candidate), to continue from where a previous run got to")
    ap.add_argument("--no-prune", action="store_true", help="keep the whole file in base.c")
    ap.add_argument("--run", type=int, metavar="SECONDS", help="run the permuter for this long")
    ap.add_argument("-j", type=int, default=2, help="permuter threads (default 2)")
    ap.add_argument("--stop-on-zero", action="store_true", help="stop as soon as a score-0 candidate is found")
    args = ap.parse_args()

    os.chdir(ROOT)
    src = os.path.relpath(os.path.abspath(args.src), ROOT).replace(os.sep, "/")
    cc, opt, extra = makefile_flags(src)
    cc = args.cc or cc
    opt = ("-" + args.opt.lstrip("-")) if args.opt else opt
    if args.cflags is not None:
        extra = args.cflags.split()

    text = open(src, errors="replace").read()
    m = re.search(r'INCLUDE_ASM\("([^"]+)",\s*' + re.escape(args.func) + r"\)", text)
    folder = m.group(1) if m else "asm/nonmatchings/" + src[4:-2]
    asm = f"{folder}/{args.func}.s"
    if not os.path.exists(asm):
        sys.exit(f"no assembly at {asm}")

    out = os.path.join(RUNS, args.func)
    os.makedirs(out, exist_ok=True)
    for d in os.listdir(out):  # candidates from an earlier run would be mistaken for new ones
        if d.startswith("output-"):
            shutil.rmtree(os.path.join(out, d))

    if args.base:
        source = open(args.base, errors="replace").read()
    else:
        cpp = CPP + ["-P", "-DPERMUTER"] + ["-D" + d for d in args.defines] + [args.source or src]
        r = subprocess.run(cpp, text=True, capture_output=True)
        if r.returncode:
            sys.exit("cpp failed:\n" + r.stderr)
        source = "\n".join(l for l in r.stdout.splitlines() if l.strip() != ";")
    if not re.search(r"\b" + re.escape(args.func) + r"\s*\([^;{]*\)\s*\{", source):
        sys.exit(f"{args.func} is not compiled as C in {src}; swap the draft in first (or pass -D)")

    if not args.no_prune and not args.base:
        sys.path.insert(0, PERMUTER)
        from src import ast_util  # type: ignore
        ast = ast_util.parse_c(source, from_import=True)
        fn, _ = ast_util.extract_fn(ast, args.func)
        ast_util.prune_ast(fn, ast)
        source = ast_util.to_c_raw(ast)
    open(os.path.join(out, "base.c"), "w").write(source)

    wrapper = os.path.join(out, "target.s")
    open(wrapper, "w").write(
        '.include "macro.inc"\n.set noat\n.set noreorder\n.section .text\n'
        f'.include "{asm}"\n')
    r = subprocess.run(["mips-linux-gnu-as"] + ASFLAGS + [wrapper, "-o", os.path.join(out, "target.o")],
                       text=True, capture_output=True)
    if r.returncode:
        sys.exit("assembling the target failed:\n" + r.stderr)

    cflags = ["-quiet", opt, "-G0", "-mips3", "-mhard-float"] + extra
    script = os.path.join(out, "compile.sh")
    open(script, "w").write(f"""#!/bin/bash
INPUT="$(realpath "$1")"
OUTPUT="$(realpath "$3")"
cd {shlex.quote(ROOT)}
./tools/wibo-x86_64 {COMPILERS[cc]} {' '.join(cflags)} "$INPUT" -o "$OUTPUT.s" 2>/dev/null &&
python3 tools/modern-asn64.py mips-linux-gnu-as {' '.join(ASFLAGS)} "$OUTPUT.s" -o "$OUTPUT"
""")
    os.chmod(script, 0o755)
    open(os.path.join(out, "settings.toml"), "w").write(
        f'func_name = "{args.func}"\ncompiler_type = "gcc"\n')
    print(f"permuter directory: {out}  (gcc{cc}sn {opt} {' '.join(extra)})".rstrip())

    cmd = [VENV_PY, os.path.join(PERMUTER, "permuter.py"), "-j", str(args.j)]
    if args.stop_on_zero:
        cmd.append("--stop-on-zero")
    cmd.append(out)
    if not args.run:
        print("run it with: " + " ".join(shlex.quote(c) for c in cmd))
        return 0
    # The permuter's workers are separate processes; kill the whole group on timeout.
    proc = subprocess.Popen(cmd, start_new_session=True, stdin=subprocess.DEVNULL)
    try:
        proc.wait(timeout=args.run)
    except subprocess.TimeoutExpired:
        os.killpg(proc.pid, signal.SIGKILL)
        proc.wait()
        print(f"\nstopped after {args.run}s")
    except KeyboardInterrupt:
        os.killpg(proc.pid, signal.SIGKILL)
        raise
    found = sorted(d for d in os.listdir(out) if d.startswith("output-"))
    print("candidates: " + (", ".join(found) if found else "none better than base"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
