#!/usr/bin/env python3
"""List the game data/bss/rodata still in splat's assembly, and guard its link layout.

    python3 tools/data_queue.py                     remaining objects with owner and users
    python3 tools/data_queue.py --check             exit 1 on a bad owner range or stale linker assignment
    python3 tools/data_queue.py --propose <object>  16-aligned split offsets that no symbol spans
"""
import importlib.util
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_ROOT = os.path.dirname(HERE)

EXCLUDED = (
    "libultra",
    "gspF3DEXMainData",
    "aspMainData",
    "rspbootText",
    "aspMainText",
    "gspF3DEXMainText",
    "main/8F970.bss.o",
    "main/381C0.data.o",
    "main/A2360.data.o",
    "main/A2380.data.o",
    "main/A2390.data.o",
)
ADDRESS_NAMED = re.compile(r"^[0-9A-Fa-f]+\.(data|bss|rodata)\.o$")
MAP_ENTRY = re.compile(
    r"^ (\.(?:data|bss|rodata)\S*)\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(build/(asm/data/\S+\.o))\s*$",
    re.M,
)
LD_OBJECT = re.compile(r"build/(asm/data/\S+\.o)\(")
LABEL = re.compile(r"^\s*(?:dlabel|glabel)\s+(\S+)")
SIZED = re.compile(r"^\s*nonmatching\s+(\S+),\s*(0x[0-9a-fA-F]+)")
ADDR_COMMENT = re.compile(r"/\*([^*]*)\*/")
IDENT = re.compile(r"[A-Za-z_]\w*")
ASSIGN = re.compile(r"^\s*(\w+)\s*=", re.M)


def load_check_func():
    spec = importlib.util.spec_from_file_location("check_func", os.path.join(HERE, "check_func.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def read(path):
    with open(path, errors="replace") as f:
        return f.read()


def owner_lines(root):
    cf = load_check_func()
    cf.ROOT = root
    cf.OWNERS_PATH = os.path.join(root, "tools", "data_owners.txt")
    return cf.read_owner_lines()


def default_owner(obj):
    parts = obj.split("/")
    seg, name = parts[2], parts[-1]
    if ADDRESS_NAMED.match(name):
        return None
    base = re.sub(r"\.(data|bss|rodata)\.o$", "", name)
    if base == name:
        return None
    return f"src/{seg}/{base}.c"


def linked_objects(root):
    path = os.path.join(root, "provisional.ld")
    if not os.path.exists(path):
        return None
    return set(LD_OBJECT.findall(read(path)))


def remaining_objects(root):
    linked = linked_objects(root)
    found = {}
    for sec, addr, size, _path, rel in MAP_ENTRY.findall(read(os.path.join(root, "build", "tyler.elf.map"))):
        size = int(size, 16)
        if not size or any(x in rel for x in EXCLUDED) or rel.endswith("main_bss.bss.o"):
            continue
        if linked is not None and rel not in linked:
            continue
        found[rel] = {
            "obj": rel,
            "section": sec,
            "segment": rel.split("/")[2],
            "addr": int(addr, 16),
            "size": size,
        }
    return found


def object_symbols(root, info):
    path = os.path.join(root, re.sub(r"\.o$", ".s", info["obj"]))
    if not os.path.exists(path):
        return []
    explicit = {}
    labels = []
    pending = None
    for line in read(path).splitlines():
        m = SIZED.match(line)
        if m:
            explicit[m.group(1)] = int(m.group(2), 16)
            continue
        m = LABEL.match(line)
        if m:
            pending = m.group(1)
            continue
        if pending:
            m = ADDR_COMMENT.search(line)
            if m:
                for tok in m.group(1).split():
                    if len(tok) == 8 and tok[0] == "8" and re.fullmatch(r"[0-9A-Fa-f]{8}", tok):
                        labels.append((int(tok, 16) - info["addr"], pending))
                        break
                pending = None
    labels.sort()
    out = []
    for i, (off, name) in enumerate(labels):
        end = labels[i + 1][0] if i + 1 < len(labels) else info["size"]
        size = explicit.get(name, end - off)
        out.append((off, size, name))
    return out


def c_files(root):
    out = []
    for base, _dirs, files in os.walk(os.path.join(root, "src")):
        for name in files:
            if name.endswith(".c"):
                out.append(os.path.relpath(os.path.join(base, name), root).replace(os.sep, "/"))
    return sorted(out)


def symbol_users(root, symbols):
    users = {}
    for rel in c_files(root):
        idents = set(IDENT.findall(read(os.path.join(root, rel))))
        for name in idents & symbols.keys():
            users.setdefault(name, set()).add(rel)
    return users


def owners_by_object(root):
    by_obj = {}
    for obj, start, end, c in owner_lines(root):
        by_obj.setdefault(obj, []).append((start, end, c))
    return by_obj


def owner_text(obj, by_obj):
    if obj in by_obj:
        return ",".join(f"{c}[0x{s:X}-0x{e:X}]" for s, e, c in sorted(by_obj[obj]))
    return None


def do_list(root):
    objs = remaining_objects(root)
    by_obj = owners_by_object(root)
    symbols = {}
    per_obj = {}
    for rel, info in objs.items():
        syms = object_symbols(root, info)
        per_obj[rel] = syms
        for _off, _size, name in syms:
            symbols[name] = rel
    users = symbol_users(root, symbols)
    lines = []
    for rel in sorted(objs, key=lambda r: (objs[r]["addr"], r)):
        info = objs[rel]
        owner = owner_text(rel, by_obj)
        if owner is None:
            d = default_owner(rel)
            owner = d if d and os.path.exists(os.path.join(root, d)) else "?"
        files = set()
        for _off, _size, name in per_obj[rel]:
            files |= users.get(name, set())
        lines.append(
            f"{info['section']:<8} {info['segment']:<17} 0x{info['addr']:08X} 0x{info['size']:<6X} "
            f"syms={len(per_obj[rel]):<4} {rel} owner={owner} users={','.join(sorted(files)) or '-'}"
        )
    lines.append(f"{len(objs)} objects remaining")
    return 0, "\n".join(lines) + "\n"


def built_c_objects(root):
    objs = []
    for base, _dirs, files in os.walk(os.path.join(root, "build", "src")):
        objs += [os.path.join(base, f) for f in files if f.endswith(".o")]
    return objs


def c_defined_data_symbols(root):
    objs = built_c_objects(root)
    found = {}
    for i in range(0, len(objs), 200):
        chunk = objs[i : i + 200]
        res = subprocess.run(
            ["mips-linux-gnu-nm", "-g", "--defined-only", "-A", *chunk],
            capture_output=True,
            text=True,
        )
        for line in res.stdout.splitlines():
            m = re.match(r"^(.*?):[0-9a-fA-F]+ ([DBCGS]) (\S+)$", line)
            if m:
                found.setdefault(m.group(3), os.path.relpath(m.group(1), root).replace(os.sep, "/"))
    return found


def stale_asm_sources(root):
    linked = linked_objects(root)
    if linked is None:
        return []
    out = []
    top = os.path.join(root, "asm", "data")
    for base, _dirs, files in os.walk(top):
        for name in files:
            if not re.search(r"\.(data|bss|rodata)\.s$", name):
                continue
            rel = os.path.relpath(os.path.join(base, name), root).replace(os.sep, "/")
            if rel.startswith("asm/data/libultra/") or rel == "asm/data/main_bss.bss.s":
                continue
            if rel[:-2] + ".o" not in linked:
                out.append(f"stale asm source: {rel}")
    return sorted(out)


def do_check(root):
    if shutil.which("mips-linux-gnu-nm") is None:
        return 1, "mips-linux-gnu-nm not found: cannot check for stale assignments\n"
    if not built_c_objects(root):
        return 1, "no built objects under build/src: run make first\n"
    problems = []
    objs = remaining_objects(root)
    by_obj = owners_by_object(root)
    for obj, ranges in sorted(by_obj.items()):
        default = default_owner(obj)
        for start, end, c in ranges:
            if not os.path.exists(os.path.join(root, c)):
                problems.append(f"{obj}: owner file {c} does not exist")
            if default and c != default:
                problems.append(f"{obj}: double-owned, by name {default} and by owners line {c}")
        if obj not in objs:
            continue
        size = objs[obj]["size"]
        pos = 0
        for start, end, c in sorted(ranges):
            if start % 16 or (end % 16 and end != size):
                problems.append(f"{obj}: range 0x{start:X}-0x{end:X} ({c}) not 16-aligned")
            if end <= start or end > size:
                problems.append(f"{obj}: range 0x{start:X}-0x{end:X} ({c}) outside object of size 0x{size:X}")
            if start > pos:
                problems.append(f"{obj}: gap at 0x{pos:X}")
            elif start < pos:
                problems.append(f"{obj}: overlap at 0x{start:X}")
            pos = max(pos, end)
        if pos < size:
            problems.append(f"{obj}: gap at 0x{pos:X}")
    assigned = {}
    for name in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt"):
        path = os.path.join(root, name)
        if os.path.exists(path):
            for sym in ASSIGN.findall(read(path)):
                assigned.setdefault(sym, name)
    for sym, obj in sorted(c_defined_data_symbols(root).items()):
        if sym in assigned:
            problems.append(f"stale assignment: {sym} is defined in {obj} but still assigned in {assigned[sym]}")
    problems += stale_asm_sources(root)
    if problems:
        return 1, "\n".join(problems) + f"\n{len(problems)} problems\n"
    return 0, "OK\n"


def do_propose(root, target):
    objs = remaining_objects(root)
    matches = [r for r in objs if target in r]
    if len(matches) != 1:
        return 1, f"{target}: {len(matches)} matching objects\n"
    info = objs[matches[0]]
    syms = object_symbols(root, info)
    users = symbol_users(root, {name: 1 for _o, _s, name in syms})
    out = [f"{info['obj']} size 0x{info['size']:X}, {len(syms)} symbols"]
    for off in range(16, info["size"], 16):
        if any(o < off < o + s for o, s, _n in syms):
            continue
        before, after = set(), set()
        for o, _s, name in syms:
            (before if o < off else after).update(users.get(name, set()))
        out.append(f"offset 0x{off:X} before: {','.join(sorted(before)) or '-'} after: {','.join(sorted(after)) or '-'}")
    return 0, "\n".join(out) + "\n"


def run(root, argv):
    if argv and argv[0] == "--check":
        return do_check(root)
    if argv and argv[0] == "--propose":
        if len(argv) < 2:
            return 2, "usage: --propose <object>\n"
        return do_propose(root, argv[1])
    return do_list(root)


if __name__ == "__main__":
    code, text = run(DEFAULT_ROOT, sys.argv[1:])
    sys.stdout.write(text)
    sys.exit(code)
