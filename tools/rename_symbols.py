#!/usr/bin/env python3
"""Rename global symbols (data, bss, functions) across the project.

    python3 tools/rename_symbols.py old=new [old=new ...]
    python3 tools/rename_symbols.py --file renames.txt      # one "old new" or "old=new" per line, # comments

For each pair it:
  1. checks the new name: a valid C identifier, not a C keyword or libc name, not the stem of a header in
     include/, and not already used as a whole word in src/, include/, symbol_files/ or build/tyler.elf.map;
  2. finds the old name's address in build/tyler.elf.map (so build first);
  3. renames the old name's entry in symbol_files/*.txt, or adds one (`new = 0xADDR; // was old`) to the
     segment's symbol file, with `segment:<overlay>` for overlay symbols;
  4. replaces the old name, whole words only, in src/, include/, provisional.ld, reloc_addrs.txt
     and docs/ (except docs/HISTORY.md, which keeps the names of its time).

Nothing is written unless every pair passes its checks. Afterwards re-split, restore roguesquadron.ld and
undefined_syms_auto.txt from git, delete build/src and build/asm, and run the gate (docs/ROADMAP.md).
--dry-run prints what would change. --allow-used NAME accepts a new name that already appears (in a comment).
"""

import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SYMBOL_FILES = {
    "main": "symbol_files/main_overlay.txt",
    "main_bss": "symbol_files/main_overlay.txt",
    "menu_overlay": "symbol_files/menu_overlay.txt",
    "mission_overlay": "symbol_files/mission_overlay.txt",
    "cinematic_overlay": "symbol_files/cinematic_overlay.txt",
    "zlib": "symbol_files/zlib.txt",
}
OVERLAYS = {"menu_overlay", "mission_overlay", "cinematic_overlay"}

C_KEYWORDS = set(
    """auto break case char const continue default do double else enum extern float for goto if inline int long
    register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while
    asm typeof""".split()
)
LIBC_NAMES = set(
    """abs atan atan2 bcopy bzero calloc ceil cos exit exp fabs floor fmod free labs log malloc memchr memcmp
    memcpy memmove memset pow printf rand realloc sin sprintf sqrt sqrtf srand strcat strchr strcmp strcpy
    strlen strncmp strncpy strrchr strstr tan time vsprintf main""".split()
)

TEXT_DIRS = ["src", "include", "docs"]
TEXT_FILES = ["provisional.ld", "reloc_addrs.txt"]  # undefined_syms_auto.txt is restored from git after a split
TEXT_EXTS = {".c", ".h", ".md", ".txt", ".inc", ".ld", ".s", ".py"}
SKIP_PATHS = {os.path.join("docs", "HISTORY.md")}
SKIP_DIR_PARTS = {"model_eval"}

IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
AUTO_NAME = re.compile(r"^(?:D|func)_(.+)_([0-9A-F]{8})$")


def rel(p):
    return os.path.relpath(p, ROOT)


def read(p):
    with open(p, "r", encoding="utf-8", errors="surrogateescape", newline="") as f:
        return f.read()


def write(p, s):
    with open(p, "w", encoding="utf-8", errors="surrogateescape", newline="") as f:
        f.write(s)


def text_files():
    for d in TEXT_DIRS:
        for dirpath, dirnames, filenames in os.walk(os.path.join(ROOT, d)):
            dirnames[:] = [x for x in dirnames if x not in SKIP_DIR_PARTS]
            for fn in filenames:
                p = os.path.join(dirpath, fn)
                if rel(p) in SKIP_PATHS or os.path.splitext(fn)[1] not in TEXT_EXTS:
                    continue
                yield p
    for f in TEXT_FILES:
        p = os.path.join(ROOT, f)
        if os.path.exists(p):
            yield p


def load_map():
    addrs = {}
    line_re = re.compile(r"^\s+0x([0-9a-f]{8,16})\s+([A-Za-z_][A-Za-z0-9_.]*)\s*$")
    with open(os.path.join(ROOT, "build", "tyler.elf.map")) as f:
        for line in f:
            m = line_re.match(line)
            if m and not m.group(2).endswith(".NON_MATCHING"):
                addrs.setdefault(m.group(2), int(m.group(1), 16) & 0xFFFFFFFF)
    return addrs


def header_stems():
    stems = set()
    for dirpath, _, filenames in os.walk(os.path.join(ROOT, "include")):
        for fn in filenames:
            if fn.endswith(".h"):
                stems.add(fn[:-2])
    return stems


def used_words():
    """Every identifier used in src/, include/, symbol_files/ and the map."""
    words = set()
    word_re = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
    dirs = ["src", "include", "symbol_files"]
    for d in dirs:
        for dirpath, _, filenames in os.walk(os.path.join(ROOT, d)):
            for fn in filenames:
                words.update(word_re.findall(read(os.path.join(dirpath, fn))))
    words.update(word_re.findall(read(os.path.join(ROOT, "build", "tyler.elf.map"))))
    return words


def parse_pairs(args):
    pairs = []
    lines = list(args.pairs)
    if args.file:
        for line in read(args.file).splitlines():
            line = line.split("#", 1)[0].strip()
            if line:
                lines.append(line)
    for item in lines:
        parts = item.replace("=", " ").split()
        if len(parts) != 2:
            sys.exit(f"bad pair: {item!r}")
        pairs.append((parts[0], parts[1]))
    return pairs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("pairs", nargs="*")
    ap.add_argument("--file")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--allow-used", nargs="*", default=[],
                    help="new names that may already appear (only in comments: check by hand)")
    args = ap.parse_args()
    pairs = parse_pairs(args)
    if not pairs:
        ap.error("no renames given")

    addrs = load_map()
    stems = header_stems()
    words = used_words()
    sym_texts = {}
    for p in sorted(set(SYMBOL_FILES.values())):
        sym_texts[p] = read(os.path.join(ROOT, p))

    errors = []
    olds, news = set(), set()
    plan = []  # (old, new, symfile, existing_line_regex or None, addr, segment)
    for old, new in pairs:
        if old in olds:
            errors.append(f"{old}: renamed twice")
        if new in news:
            errors.append(f"{new}: given to two symbols")
        olds.add(old)
        news.add(new)
        if not IDENT.match(new):
            errors.append(f"{new}: not a C identifier")
        if new in C_KEYWORDS or new in LIBC_NAMES:
            errors.append(f"{new}: a C keyword or libc name")
        if new in stems:
            errors.append(f"{new}: equal to a header file name")
        if new in words and new not in args.allow_used:
            errors.append(f"{new}: already used")
        if re.match(r"^(D|func)_", new):
            errors.append(f"{new}: looks like an auto name")
        if old not in addrs:
            errors.append(f"{old}: not in build/tyler.elf.map (build first, or a static / unknown name)")
            continue
        addr = addrs[old]
        # an existing entry in a symbol file?
        found = None
        for p, t in sym_texts.items():
            if re.search(rf"^[ \t]*{re.escape(old)}[ \t]*=", t, re.M):
                found = p
                break
        seg = None
        m = AUTO_NAME.match(old)
        if m:
            seg = m.group(1)
        if found is None:
            if seg not in SYMBOL_FILES:
                errors.append(f"{old}: no symbol file entry and no known segment in the name")
                continue
            found = SYMBOL_FILES[seg]
            if int(m.group(2), 16) != addr:
                errors.append(f"{old}: name says 0x{m.group(2)} but the map says 0x{addr:08X}")
        plan.append((old, new, found, addr, seg))

    if errors:
        for e in errors:
            print("ERROR:", e)
        sys.exit(1)

    # symbol files
    for old, new, p, addr, seg in plan:
        t = sym_texts[p]
        line_re = re.compile(rf"^([ \t]*){re.escape(old)}([ \t]*=[^\n]*?)(\r?)$", re.M)
        m = line_re.search(t)
        if m:
            line = m.group(0)
            body = f"{m.group(1)}{new}{m.group(2)}"
            if seg in OVERLAYS and "segment:" not in body:
                # without it splat ignores the entry in the shared overlay vram and keeps the auto name
                body += f" segment:{seg}" if "//" in body else f" // segment:{seg}"
            body += " was " + old if "//" in body else " // was " + old
            t = t[: m.start()] + body + m.group(3) + t[m.end():]
        else:
            entry = f"{new} = 0x{addr:08X}; //"
            if seg in OVERLAYS:
                entry += f" segment:{seg}"
            entry += f" was {old}"
            header = "// Renamed symbols (tools/rename_symbols.py)\n"
            if header not in t:
                if not t.endswith("\n"):
                    t += "\n"
                t += "\n" + header
            t += entry + "\n"
        sym_texts[p] = t
    # text replacement
    mapping = {old: new for old, new, *_ in plan}
    word_re = re.compile(r"\b(" + "|".join(re.escape(o) for o in sorted(mapping, key=len, reverse=True)) + r")\b")
    changed = {}
    for p in text_files():
        t = read(p)
        n = word_re.subn(lambda m: mapping[m.group(1)], t)
        if n[1]:
            changed[p] = n
    print(f"{len(plan)} renames; {len(changed)} files changed:")
    for p, (_, count) in sorted(changed.items()):
        print(f"  {rel(p)}: {count}")
    if args.dry_run:
        return
    for p, t in sym_texts.items():
        write(os.path.join(ROOT, p), t)
    for p, (t, _) in changed.items():
        write(p, t)


if __name__ == "__main__":
    main()
