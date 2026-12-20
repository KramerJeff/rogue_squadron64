import argparse
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
COMPARE = HERE / "compare_png.py"
NO_EGL = 77
NO_REFERENCE = 77
SCRIPTS = ROOT / "port" / "tests" / "scripts"
TARGETS = {
    "demo": ["--demo", "0", "--exit-at", "mission_frame#5"],
    "mission": ["--input", str(SCRIPTS / "to_mission.txt"), "--fixed-step", "--exit-at", "mission_frame#5"],
    "results": ["--input", str(SCRIPTS / "to_results.txt"), "--fixed-step", "--complete-mission", "300",
                "--exit-at", "results_screen+3"],
    "bottom": ["--mission", "0", "--fixed-step", "--exit-at", "mission_frame#5", "--headless"],
}
SHOT_FLAGS = {"bottom": "--screenshot-bottom"}


def golden_dir():
    return pathlib.Path(os.environ.get("RS64_GOLDEN_DIR", ROOT / "build" / "golden"))


def check(rs64, rom, name, timeout):
    directory = golden_dir()
    directory.mkdir(parents=True, exist_ok=True)
    new = directory / f"{name}.new.png"
    reference = directory / f"{name}.png"
    if new.exists():
        new.unlink()
    save = tempfile.mkdtemp(prefix="rs64_golden_")
    try:
        target = TARGETS.get(name, ["--exit-at", name])
        run = subprocess.run([rs64, "--rom", rom, "--save-dir", save, *target, SHOT_FLAGS.get(name, "--screenshot"), str(new),
                              "--timeout", str(timeout)], capture_output=True, text=True)
    finally:
        shutil.rmtree(save, ignore_errors=True)
    if run.returncode == NO_EGL:
        print("SKIP: no EGL display")
        return 0
    if run.returncode != 0 or not new.exists():
        sys.stdout.write(run.stdout[-2000:])
        sys.stderr.write(run.stderr[-2000:])
        print(f"rs64 exited with {run.returncode} and wrote {'a' if new.exists() else 'no'} screenshot")
        return 1
    print(f"wrote {new}")
    if not reference.exists():
        print(f"SKIP: no reference at {reference}; look at the new image, then run: golden.py accept {name}")
        return NO_REFERENCE
    result = subprocess.run([sys.executable, "-I", str(COMPARE), str(reference), str(new)], capture_output=True,
                            text=True)
    sys.stdout.write(result.stdout)
    if result.returncode != 0:
        print(f"{name} differs from its reference")
        return 1
    print(f"{name} matches its reference")
    return 0


def accept(name):
    directory = golden_dir()
    new = directory / f"{name}.new.png"
    if not new.exists():
        print(f"no new image at {new}; run golden.py check first")
        return 1
    new.replace(directory / f"{name}.png")
    print(f"accepted {directory / (name + '.png')}")
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description="Compare a boot screenshot with a local reference image.")
    sub = parser.add_subparsers(dest="command", required=True)
    c = sub.add_parser("check")
    c.add_argument("rs64")
    c.add_argument("rom")
    c.add_argument("name")
    c.add_argument("--timeout", type=int, default=120)
    a = sub.add_parser("accept")
    a.add_argument("name")
    args = parser.parse_args(argv)
    if args.command == "check":
        return check(args.rs64, args.rom, args.name, args.timeout)
    return accept(args.name)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
