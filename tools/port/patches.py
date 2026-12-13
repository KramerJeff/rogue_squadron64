import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

TREES = ("src", "include")
REPO = pathlib.Path(os.environ.get("PATCH_REPO") or pathlib.Path(__file__).resolve().parents[2])
PATCH_DIR = pathlib.Path(os.environ.get("PATCH_DIR") or REPO / "port" / "patches")


def patch_files(patch_dir):
    return sorted(p for p in patch_dir.rglob("*.patch") if p.is_file())


def stage(repo, patch_dir, staging):
    for tree in TREES:
        src = repo / tree
        if src.exists():
            shutil.copytree(src, staging / tree)
    failed = []
    for path in patch_files(patch_dir):
        r = subprocess.run(
            ["patch", "--batch", "--forward", "--silent", "--no-backup-if-mismatch", "--fuzz=0", "-p1",
             "-r", "-", "-d", str(staging), "-i", str(path)],
            capture_output=True,
            text=True,
        )
        if r.returncode != 0:
            failed.append(path.relative_to(patch_dir).as_posix())
    return failed


def sync(staging, out):
    wanted = set()
    for tree in TREES:
        root = staging / tree
        if not root.exists():
            continue
        for path in root.rglob("*"):
            if not path.is_file():
                continue
            rel = path.relative_to(staging)
            wanted.add(rel)
            dest = out / rel
            data = path.read_bytes()
            if dest.exists() and dest.read_bytes() == data:
                continue
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
    for tree in TREES:
        root = out / tree
        if not root.exists():
            continue
        for path in sorted(root.rglob("*"), reverse=True):
            rel = path.relative_to(out)
            if path.is_file() and rel not in wanted:
                path.unlink()
            elif path.is_dir() and not any(path.iterdir()):
                path.rmdir()


def apply_patches(repo, patch_dir, out):
    repo, patch_dir, out = pathlib.Path(repo), pathlib.Path(patch_dir), pathlib.Path(out)
    with tempfile.TemporaryDirectory() as tmp:
        staging = pathlib.Path(tmp)
        failed = stage(repo, patch_dir, staging)
        if failed:
            return failed
        sync(staging, out)
    return []


def save_patch(repo, patch_dir, edited_root, rel):
    original = pathlib.Path(repo) / rel
    edited = pathlib.Path(edited_root) / rel
    target = pathlib.Path(patch_dir) / (rel + ".patch")
    r = subprocess.run(
        ["diff", "-u", "--label", f"a/{rel}", "--label", f"b/{rel}", str(original), str(edited)],
        capture_output=True,
        text=True,
    )
    if r.returncode == 0:
        if target.exists():
            target.unlink()
        return None
    if r.returncode != 1:
        raise SystemExit(r.stderr.strip() or f"diff failed for {rel}")
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(r.stdout, encoding="utf-8", newline="\n")
    return target


HEADER = re.compile(r"^diff --git a/(\S+) b/(\S+)$", re.M)


def split_diff(text):
    parts = {}
    starts = [m.start() for m in HEADER.finditer(text)] + [len(text)]
    for begin, end in zip(starts, starts[1:]):
        block = text[begin:end]
        path = HEADER.match(block).group(2)
        if re.search(r"^new file mode", block, re.M):
            parts[f"!new:{path}"] = block
            continue
        if re.search(r"^deleted file mode", block, re.M):
            parts[f"!deleted:{path}"] = block
            continue
        at = block.find("\n--- ")
        if at == -1:
            parts[f"!binary:{path}"] = block
            continue
        parts[path] = block[at + 1:]
    return parts


def cmd_apply(args):
    failed = apply_patches(REPO, PATCH_DIR, pathlib.Path(args[0]))
    for f in failed:
        print(f"patch does not apply: {f}", file=sys.stderr)
    return 1 if failed else 0


def cmd_check(args):
    with tempfile.TemporaryDirectory() as tmp:
        failed = stage(REPO, PATCH_DIR, pathlib.Path(tmp))
    for f in failed:
        print(f"patch does not apply: {f}")
    if not failed:
        print(f"{len(patch_files(PATCH_DIR))} patches apply")
    return 1 if failed else 0


def cmd_save(args):
    edited_root, rels = pathlib.Path(args[0]), args[1:]
    for rel in rels:
        path = save_patch(REPO, PATCH_DIR, edited_root, rel)
        print(f"saved {path.relative_to(REPO)}" if path else f"no change: {rel}")
    return 0


def cmd_import(args):
    parts = split_diff(pathlib.Path(args[0]).read_text(encoding="utf-8"))
    skipped = 0
    for key, text in sorted(parts.items()):
        if key.startswith("!"):
            print(f"skipped {key[1:]}")
            skipped += 1
            continue
        target = PATCH_DIR / (key + ".patch")
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {len(parts) - skipped} patches")
    return 1 if skipped else 0


COMMANDS = {"apply": (cmd_apply, 1), "check": (cmd_check, 0), "save": (cmd_save, 2), "import": (cmd_import, 1)}


def main(argv):
    if not argv or argv[0] not in COMMANDS or len(argv) - 1 < COMMANDS[argv[0]][1]:
        print("usage: patches.py apply <out_dir> | check | save <edited_root> <rel>... | import <diff>",
              file=sys.stderr)
        return 2
    return COMMANDS[argv[0]][0](argv[1:])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
