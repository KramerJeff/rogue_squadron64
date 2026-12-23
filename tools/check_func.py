#!/usr/bin/env python3
"""Check whether functions in one C file still match, without touching build/.

Compiles the file into a temp dir with the same pipeline the Makefile uses, then
compares the resulting object against a reference object snapshotted from a build
whose ROM matched (build/ref/). Comparison is per function and symbolic: words are
compared with relocation fields masked, and each relocation's target is compared
by name (or by section + offset for local data, function + offset for code).

    python3 tools/check_func.py src/main/string_utils.c              # status table
    python3 tools/check_func.py src/main/string_utils.c rs_strcpy    # table + diff of one function
    python3 tools/check_func.py src/main/string_utils.c -d           # diff every mismatching function
    python3 tools/check_func.py src/main/string_utils.c f --try-compilers   # compiler/flag matrix for f
    python3 tools/check_func.py src/main/string_utils.c --cc 272 --opt O3   # override the Makefile's settings
    python3 tools/check_func.py --snapshot                  # (re)create build/ref from build/

Exit status is 0 only when the whole object matches the reference ("OBJECT MATCH"),
which is what the final ROM comparison needs from this file.
"""
import argparse
import bisect
import difflib
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REF_DIR = os.path.join(ROOT, "build", "ref")
ROM_SHA1 = "ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d"

CPP = ["mips-linux-gnu-cpp", "-I", "./include/", "-I", "./ultralib/include/",
       "-DINCLUDE_ASM_USE_MACRO_INC", "-D_LANGUAGE_C", "-E", "-lang-c"]
ASFLAGS = ["-EB", "-mabi=32", "-mfp32", "-mgp32", "-mtune=vr4300", "-march=vr4300",
           "-mips3", "-G0", "-I./include"]
COMPILERS = {
    "281": "tools/compilers/gcc281sn/cc1n64.exe",
    "272": "tools/compilers/gcc272sn0001/cc1n64.exe",
}

R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16 = 2, 4, 5, 6
RELOC_NAMES = {2: "R_MIPS_32", 4: "R_MIPS_26", 5: "R_MIPS_HI16", 6: "R_MIPS_LO16"}
RELOC_MASK = {R_MIPS_32: 0, R_MIPS_26: 0xFC000000, R_MIPS_HI16: 0xFFFF0000, R_MIPS_LO16: 0xFFFF0000}


def sext16(v):
    return v - 0x10000 if v & 0x8000 else v


class Elf:
    """Minimal big-endian ELF32 relocatable reader."""

    def __init__(self, path):
        self.path = path
        self._functions = None
        self._globals = {}
        with open(path, "rb") as fh:
            d = fh.read()
        self.d = d
        if d[:4] != b"\x7fELF" or d[4] != 1 or d[5] != 2:
            raise SystemExit(f"{path}: not a big-endian ELF32 object")
        shoff, = struct.unpack_from(">I", d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
        raw = [struct.unpack_from(">10I", d, shoff + i * shentsize) for i in range(shnum)]
        strtab = raw[shstrndx]

        def cstr(base, off):
            end = d.index(b"\0", base + off)
            return d[base + off:end].decode("latin-1")

        self.sections = []
        for s in raw:
            self.sections.append({"name": cstr(strtab[4], s[0]), "type": s[1], "offset": s[4],
                                  "size": s[5], "link": s[6], "info": s[7]})
        self.by_name = {s["name"]: i for i, s in enumerate(self.sections)}
        self.symbols = []
        for s in self.sections:
            if s["type"] == 2:  # SHT_SYMTAB
                strs = self.sections[s["link"]]["offset"]
                for off in range(s["offset"], s["offset"] + s["size"], 16):
                    name, value, size, info, _other, shndx = struct.unpack_from(">IIIBBH", d, off)
                    self.symbols.append({"name": cstr(strs, name), "value": value, "size": size,
                                         "bind": info >> 4, "type": info & 0xF, "shndx": shndx})
        self.relocs = {}  # section name -> {offset: (type, symbol index)}
        self.reloc_order = {}  # section name -> [(offset, type, symbol index)] in table order
        for s in self.sections:
            if s["type"] == 9:  # SHT_REL
                target = self.sections[s["info"]]["name"]
                table = self.relocs.setdefault(target, {})
                order = self.reloc_order.setdefault(target, [])
                for off in range(s["offset"], s["offset"] + s["size"], 8):
                    r_off, r_info = struct.unpack_from(">II", d, off)
                    table[r_off] = (r_info & 0xFF, r_info >> 8)
                    order.append((r_off, r_info & 0xFF, r_info >> 8))
            elif s["type"] == 4:
                raise SystemExit(f"{path}: RELA sections are not supported")

    def size(self, name):
        i = self.by_name.get(name)
        return self.sections[i]["size"] if i is not None else 0

    def data(self, name):
        i = self.by_name.get(name)
        if i is None or self.sections[i]["type"] == 8:  # NOBITS
            return b""
        s = self.sections[i]
        return self.d[s["offset"]:s["offset"] + s["size"]]

    def secname(self, shndx):
        return self.sections[shndx]["name"] if 0 < shndx < len(self.sections) else None

    def functions(self):
        """Ordered [(name, start, end)] of the top-level symbols in .text."""
        if self._functions is None:
            ti = self.by_name.get(".text")
            marks = {}
            for s in self.symbols:
                if s["shndx"] == ti and s["type"] in (1, 2) and not s["name"].endswith(".NON_MATCHING"):
                    # Prefer a global name when a local alias sits at the same address.
                    if s["value"] not in marks or s["bind"] == 1:
                        marks[s["value"]] = s["name"]
            starts = sorted(marks)
            end = self.size(".text")
            self._functions = [(marks[a], a, starts[i + 1] if i + 1 < len(starts) else end)
                               for i, a in enumerate(starts)]
        return self._functions

    def function_at(self, where):
        """(name, start) of the function that contains a .text offset, or None."""
        funcs = self.functions()
        i = bisect.bisect_right(funcs, where, key=lambda f: f[1]) - 1
        if i >= 0 and where < funcs[i][2]:
            return funcs[i][0], funcs[i][1]
        return None

    def asm_stubs(self):
        return {s["name"][:-len(".NON_MATCHING")] for s in self.symbols
                if s["name"].endswith(".NON_MATCHING")}

    def normalized(self, section):
        """Return (masked units, targets) for a section.

        Code is walked in 4-byte words. targets[i] is None or a tuple describing where
        the relocation at word i points, independent of local label names.
        """
        data = self.data(section)
        relocs = self.relocs.get(section, {})
        words = list(struct.unpack_from(f">{len(data) // 4}I", data))
        # A HI16 takes the low half of its addend from the next LO16 against the same
        # symbol in relocation-table order (the linker's rule), not the next by offset:
        # the compiler may schedule a %hi away from its %lo, with other pairs in between.
        order = self.reloc_order.get(section, [])
        lo_after = [0] * len(order)
        latest_lo = {}
        for i in range(len(order) - 1, -1, -1):
            off, rtype, symidx = order[i]
            lo_after[i] = latest_lo.get(symidx, 0)
            if rtype == R_MIPS_LO16:
                latest_lo[symidx] = sext16(words[off // 4] & 0xFFFF)
        addend = {}
        for i, (off, rtype, symidx) in enumerate(order):
            w = words[off // 4]
            if rtype == R_MIPS_26:
                addend[off] = (w & 0x03FFFFFF) << 2
            elif rtype == R_MIPS_32:
                addend[off] = w
            elif rtype == R_MIPS_LO16:
                addend[off] = sext16(w & 0xFFFF)
            elif rtype == R_MIPS_HI16:
                addend[off] = ((w & 0xFFFF) << 16) + lo_after[i]
            else:
                addend[off] = 0
        masked, targets = [], []
        for i, w in enumerate(words):
            off = i * 4
            if off not in relocs:
                masked.append(w)
                targets.append(None)
                continue
            rtype, symidx = relocs[off]
            sym = self.symbols[symidx]
            masked.append(w & RELOC_MASK.get(rtype, 0xFFFFFFFF))
            rname = RELOC_NAMES.get(rtype, f"R_{rtype}")
            if sym["shndx"] == 0:
                targets.append((rname, "ext", sym["name"], addend[off]))
            elif sym["shndx"] >= 0xFF00:
                targets.append((rname, "abs", "", (sym["value"] + addend[off]) & 0xFFFFFFFF))
            else:
                sec = self.secname(sym["shndx"])
                where = (sym["value"] + addend[off]) & 0xFFFFFFFF
                if sec == ".text":
                    func = self.function_at(where)
                    if func:
                        sec, where = "func:" + func[0], where - func[1]
                elif sec in (".data", ".bss"):
                    owner = self.global_at(sym["shndx"], where)
                    if owner:
                        targets.append((rname, "ext", owner[0], where - owner[1]))
                        continue
                targets.append((rname, sec, "", where))
        return masked, targets

    def globals_in(self, shndx):
        """([(name, start, end)] of a section's global symbols by address, the furthest end reached so far)."""
        if shndx not in self._globals:
            syms = sorted((s["value"], s["name"], s["size"]) for s in self.symbols
                          if s["bind"] == 1 and s["shndx"] == shndx and s["name"])
            end = self.sections[shndx]["size"]
            spans, reach = [], []
            for i, (value, name, size) in enumerate(syms):
                limit = syms[i + 1][0] if i + 1 < len(syms) else end
                spans.append((name, value, value + size if size else limit))
                reach.append(max(spans[-1][2], reach[-1] if reach else 0))
            self._globals[shndx] = (spans, reach)
        return self._globals[shndx]

    def global_at(self, shndx, where):
        """(name, start) of the first global whose span contains a section offset, or None."""
        spans, reach = self.globals_in(shndx)
        i = bisect.bisect_right(reach, where)
        if i < len(spans) and spans[i][1] <= where:
            return spans[i][0], spans[i][1]
        return None


def fmt_target(t):
    if t is None:
        return ""
    rname, kind, name, val = t
    short = rname.replace("R_MIPS_", "")
    if kind == "ext":
        return f"  {{{short} {name}{'+0x%X' % val if val else ''}}}"
    if kind.startswith("func:"):
        return f"  {{{short} {kind[5:]}{'+0x%X' % val if val else ''}}}"
    return f"  {{{short} {kind}+0x{val:X}}}"


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=ROOT, text=True, capture_output=True, **kw)


def makefile_flags(src):
    """Per-file compiler settings, read from the Makefile's target-specific variables."""
    target = "build/" + src[:-2] + ".s"
    cc, opt, extra = "281", "-O2", []
    for line in open(os.path.join(ROOT, "Makefile")):
        m = re.match(r"^(build/src/\S+\.s):\s*(\w+)\s*(\+?=)\s*(.*)$", line.strip())
        if not m:
            continue
        pat = re.escape(m.group(1)).replace("%", ".*")
        if not re.fullmatch(pat, target):
            continue
        var, val = m.group(2), m.group(4).strip()
        if var == "N64CC":
            cc = "272" if "272" in val else "281"
        elif var == "OPTFLAGS":
            opt = val
        elif var == "CFLAGS":
            extra += val.split()
    return cc, opt, extra


def compile_file(src, outdir, cc, opt, extra, warnings=False):
    base = os.path.join(outdir, "a")
    r = run(CPP + [src, "-o", base + ".i"])
    if r.returncode:
        raise SystemExit("cpp failed:\n" + r.stderr)
    cflags = ["-quiet", opt, "-G0", "-mips3", "-mhard-float"] + extra
    r = run(["./tools/wibo-x86_64", COMPILERS[cc]] + cflags + [base + ".i", "-o", base + ".s"])
    if r.returncode or not os.path.exists(base + ".s"):
        raise SystemExit("cc1 failed:\n" + r.stderr + r.stdout)
    if warnings and r.stderr.strip():
        print(r.stderr, file=sys.stderr)
    r = run(["python3", "tools/modern-asn64.py", "mips-linux-gnu-as"] + ASFLAGS + [base + ".s", "-o", base + ".o"])
    if r.returncode:
        raise SystemExit("assembler failed:\n" + r.stderr)
    return base + ".o"


def disasm(path):
    """offset -> instruction text for .text, branch targets made relative to the offset."""
    r = run(["mips-linux-gnu-objdump", "-d", "-z", "-j", ".text", path])
    out = {}
    for line in r.stdout.splitlines():
        m = re.match(r"^\s*([0-9a-f]+):\t[0-9a-f]{8} \t(.*)$", line)
        if not m:
            continue
        off = int(m.group(1), 16)
        text = m.group(2).replace("\t", " ")
        b = re.search(r"\b([0-9a-f]+) <[^>]+>$", text)
        if b:
            rel = int(b.group(1), 16) - off
            text = text[:b.start()] + f"<{'+' if rel >= 0 else '-'}0x{abs(rel):x}>"
        out[off] = text
    return out


def compare_function(ref, cand, rspan, cspan):
    rm, rt = ref["text"]
    cm, ct = cand["text"]
    rkeys = [(rm[i], rt[i]) for i in range(rspan[0] // 4, rspan[1] // 4)]
    ckeys = [(cm[i], ct[i]) for i in range(cspan[0] // 4, cspan[1] // 4)]
    if rkeys == ckeys:
        return 0, []
    ops = difflib.SequenceMatcher(None, rkeys, ckeys, autojunk=False).get_opcodes()
    score = sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in ops if tag != "equal")
    return score, ops


def print_diff(ref, cand, name, rspan, cspan, ops, context=2):
    rdis, cdis = disassembly(ref), disassembly(cand)
    rt, ct = ref["text"][1], cand["text"][1]

    def line(side_dis, side_t, span, i):
        off = span[0] + i * 4
        return f"{i * 4:4x}: {side_dis.get(off, '?')}{fmt_target(side_t[off // 4])}"

    width = 62
    print(f"--- {name}: target ({(rspan[1] - rspan[0]) // 4} insns) | yours ({(cspan[1] - cspan[0]) // 4} insns)")
    for tag, i1, i2, j1, j2 in ops:
        if tag == "equal":
            n = i2 - i1
            shown = range(n) if n <= context * 2 + 1 else list(range(context)) + [None] + list(range(n - context, n))
            for k in shown:
                if k is None:
                    print(f"      ... {n - context * 2} matching ...")
                else:
                    print(f"  {line(rdis, rt, rspan, i1 + k):<{width}}| {line(cdis, ct, cspan, j1 + k)}")
            continue
        for k in range(max(i2 - i1, j2 - j1)):
            left = line(rdis, rt, rspan, i1 + k) if i1 + k < i2 else ""
            right = line(cdis, ct, cspan, j1 + k) if j1 + k < j2 else ""
            mark = "!" if left and right else ("<" if left else ">")
            print(f"{mark} {left:<{width}}| {right}")


def load(path):
    e = Elf(path)
    return {"elf": e, "funcs": e.functions(), "text": e.normalized(".text"), "labels": {}, "aliases": set()}


def disassembly(side):
    if "dis" not in side:
        side["dis"] = disasm(side["elf"].path)
    return side["dis"]


def section_globals(e, sec):
    """{global name: offset} for one section."""
    idx = e.by_name.get(sec)
    return {s["name"]: s["value"] for s in e.symbols
            if idx is not None and s["bind"] == 1 and s["shndx"] == idx and s["name"]}


def section_view(e, sec):
    """(bytes with relocated words masked, {offset: target}) for one section."""
    size = e.size(sec)
    raw = e.data(sec)
    if not raw:
        return bytes(size), {}
    masked, targets = e.normalized(sec)
    data = struct.pack(f">{len(masked)}I", *masked) + raw[len(masked) * 4:]
    return data, {i * 4: t for i, t in enumerate(targets) if t is not None}


def to_candidate_global(t, labels, e):
    """A target that names a reference data label, renamed to the candidate's global at that address."""
    if t and t[1] == "ext" and t[2] in labels:
        idx, off = labels[t[2]]
        owner = e.global_at(idx, off + t[3])
        if owner:
            return (t[0], "ext", owner[0], off + t[3] - owner[1])
    return t


def resolve_data_labels(ref, cand):
    """Let the candidate cover a reference .data/.bss global with a larger global of another name.

    A candidate that turns two adjacent reference globals into one struct reaches the second as
    struct+offset, or by its old name left undefined. Both are the same address as in the reference,
    so every such target is rewritten to the candidate's global before the comparison.
    """
    e = cand["elf"]
    labels = {}
    for sec in (".data", ".bss"):
        idx = e.by_name.get(sec)
        if idx is None or not e.size(sec):
            continue
        own = {name for name, _start, _end in e.globals_in(idx)[0]}
        for name, off in section_globals(ref["elf"], sec).items():
            labels[name] = (idx, off)
            if name not in own and e.global_at(idx, off):
                ref["aliases"].add(name)
    ref["labels"] = labels
    if labels:
        masked, targets = ref["text"]
        ref["text"] = (masked, [to_candidate_global(t, labels, e) for t in targets])
        defined = {s["name"] for s in e.symbols if s["shndx"] != 0 and s["name"]}
        undefined = {n: p for n, p in labels.items() if n not in defined}
        masked, targets = cand["text"]
        cand["text"] = (masked, [to_candidate_global(t, undefined, e) for t in targets])


def compare_data_section(ref, cand, sec):
    rb, rr = section_view(ref["elf"], sec)
    cb, cr = section_view(cand["elf"], sec)
    rr = {k: to_candidate_global(v, ref["labels"], cand["elf"]) for k, v in rr.items()}
    if len(rb) != len(cb):
        return f"{sec}: size 0x{len(cb):X}, target 0x{len(rb):X}"
    if sec == ".bss" or not rb:
        return None
    words = len(rb) // 4
    rm = struct.unpack_from(f">{words}I", rb)
    cm = struct.unpack_from(f">{words}I", cb)
    for i in range(words):
        rt, ct = rr.get(i * 4), cr.get(i * 4)
        if rm[i] != cm[i] or rt != ct:
            return (f"{sec}: first difference at +0x{i * 4:X}: target {rm[i]:08X}{fmt_target(rt)}"
                    f" vs yours {cm[i]:08X}{fmt_target(ct)}")
    return None if rb[words * 4:] == cb[words * 4:] else f"{sec}: trailing bytes differ"


def read_undefined():
    """{name: set of objects that reference it, or None when the snapshot did not record them}."""
    path = os.path.join(REF_DIR, "undefined_names.txt")
    out = {}
    if os.path.exists(path):
        with open(path) as fh:
            for line in fh:
                f = line.split()
                if f:
                    out[f[0]] = set(f[1:]) or None
    return out


def compare_symbols(ref, cand, src):
    """Global symbols other objects may link against must stay where they were."""
    problems = []
    own = {src[:-2] + ".o"}
    needed = {n for n, users in read_undefined().items() if users is None or users - own}

    def table(side):
        e = side["elf"]
        out = {}
        for s in e.symbols:
            if s["bind"] != 1 or s["shndx"] == 0 or s["shndx"] >= 0xFF00:
                continue
            if s["name"].endswith(".NON_MATCHING"):
                continue
            sec, val = e.secname(s["shndx"]), s["value"]
            if sec == ".text":
                func = e.function_at(val)
                if func:
                    sec, val = "func:" + func[0], val - func[1]
            out[s["name"]] = (sec, val)
        return out

    rs, cs = table(ref), table(cand)
    for name, where in rs.items():
        if name in ref["aliases"]:
            continue
        if name in cs:
            if cs[name] != where:
                problems.append(f"symbol {name}: at {cs[name][0]}+0x{cs[name][1]:X}, target {where[0]}+0x{where[1]:X}")
        elif name in needed:
            problems.append(f"symbol {name}: other objects reference it but this file no longer defines it")
    return problems


def check(src, obj, names, show_all_diffs, quiet=False):
    ref_path = os.path.join(REF_DIR, src[:-2] + ".o")
    if not os.path.exists(ref_path):
        raise SystemExit(f"no reference object {ref_path}; run with --snapshot on a matching build")
    ref, cand = load(ref_path), load(obj)
    resolve_data_labels(ref, cand)
    rf = {n: (a, b) for n, a, b in ref["funcs"]}
    cf = {n: (a, b) for n, a, b in cand["funcs"]}
    stubs = cand["elf"].asm_stubs()
    ok = True
    rows, diffs = [], []
    for name, a, b in ref["funcs"]:
        size = (b - a) // 4
        if name not in cf:
            rows.append((name, size, "MISSING"))
            ok = False
            continue
        score, ops = compare_function(ref, cand, (a, b), cf[name])
        if score == 0:
            rows.append((name, size, "asm" if name in stubs else "MATCH"))
        else:
            ok = False
            rows.append((name, size, f"DIFF score={score} size={(cf[name][1] - cf[name][0]) // 4}"))
            if show_all_diffs or name in names:
                diffs.append((name, (a, b), cf[name], ops))
    extra = [n for n, _, _ in cand["funcs"] if n not in rf]
    order_r = [n for n, _, _ in ref["funcs"]]
    order_c = [n for n, _, _ in cand["funcs"] if n in rf]
    problems = []
    if extra:
        problems.append("functions not in the target object (should be inline, or misnamed): " + ", ".join(extra))
    if order_r != order_c and not any(r[2] == "MISSING" for r in rows):
        problems.append("function order differs from the target")
    if ref["elf"].size(".text") != cand["elf"].size(".text"):
        problems.append(f".text: size 0x{cand['elf'].size('.text'):X}, target 0x{ref['elf'].size('.text'):X}")
    for sec in (".rodata", ".data", ".bss"):
        p = compare_data_section(ref, cand, sec)
        if p:
            problems.append(p)
    problems += compare_symbols(ref, cand, src)
    if problems:
        ok = False
    if not quiet:
        for name in names:
            if name not in rf:
                print(f"note: {name} is not a function in the target object", file=sys.stderr)
        n_match = sum(1 for r in rows if r[2] == "MATCH")
        n_asm = sum(1 for r in rows if r[2] == "asm")
        for name, size, status in rows:
            if names and name not in names and not status.startswith(("DIFF", "MISSING")):
                continue
            print(f"  {name:<48} {size:5d}  {status}")
        for d in diffs:
            print()
            print_diff(ref, cand, *d)
        print()
        for p in problems:
            print("PROBLEM: " + p)
        print(f"{src}: {n_match} matched in C, {n_asm} still asm, "
              f"{len(rows) - n_match - n_asm} not matching")
        print("OBJECT MATCH" if ok else "OBJECT DIFFERS")
    scores = {r[0]: r[2] for r in rows}
    return ok, scores


def snapshot():
    build = os.path.join(ROOT, "build")
    built = os.path.join(build, "tyler.z64")
    with open(built, "rb") as f:
        sha = hashlib.sha1(f.read()).hexdigest()
    if sha != ROM_SHA1:
        raise SystemExit(f"build/tyler.z64 does not match the ROM (sha1 {sha}); not snapshotting")
    stale = []
    newest_obj = 0
    count = 0
    undefined = {}
    for top in ("src", "asm"):
        for dirpath, _dirs, files in os.walk(os.path.join(build, top)):
            for f in files:
                if not f.endswith(".o"):
                    continue
                p = os.path.join(dirpath, f)
                rel = os.path.relpath(p, build).replace(os.sep, "/")
                newest_obj = max(newest_obj, os.path.getmtime(p))
                for s in Elf(p).symbols:
                    if s["shndx"] == 0 and s["name"]:
                        undefined.setdefault(s["name"], set()).add(rel)
                c = os.path.join(ROOT, rel[:-2] + ".c")
                if top == "src" and os.path.exists(c):
                    if os.path.getmtime(c) > os.path.getmtime(p):
                        stale.append(rel)
                    dest = os.path.join(REF_DIR, rel)
                    os.makedirs(os.path.dirname(dest), exist_ok=True)
                    shutil.copyfile(p, dest)
                    count += 1
    if newest_obj > os.path.getmtime(built):
        print("warning: some objects are newer than build/tyler.z64; rebuild before trusting this snapshot")
    if stale:
        print("warning: sources newer than their objects: " + ", ".join(sorted(stale)[:10]))
    for dirpath, _dirs, files in os.walk(os.path.join(REF_DIR, "src")):
        for f in files:
            rel = os.path.relpath(os.path.join(dirpath, f), REF_DIR)
            if f.endswith(".o") and not os.path.exists(os.path.join(ROOT, rel[:-2] + ".c")):
                os.remove(os.path.join(dirpath, f))
                print(f"removed {rel}: its source file is gone")
    with open(os.path.join(REF_DIR, "undefined_names.txt"), "w") as f:
        f.write("\n".join(" ".join([n] + sorted(undefined[n])) for n in sorted(undefined)))
    print(f"snapshotted {count} reference objects into build/ref")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", nargs="?", help="C file, e.g. src/main/string_utils.c")
    ap.add_argument("funcs", nargs="*", help="functions to show a diff for")
    ap.add_argument("-d", "--diff-all", action="store_true", help="show a diff for every mismatching function")
    ap.add_argument("--cc", choices=sorted(COMPILERS), help="override compiler (default: from Makefile)")
    ap.add_argument("--opt", help="override optimisation level, written without the dash: O2, O3")
    ap.add_argument("-W", "--warnings", action="store_true", help="print the compiler's warnings")
    ap.add_argument("--cflags", default=None,
                    help="extra cc1 flags replacing the Makefile's per-file extras; write --cflags=-ffast-math")
    ap.add_argument("--try-compilers", action="store_true",
                    help="score the named functions under each compiler/flag combination")
    ap.add_argument("--keep", action="store_true", help="keep the temp dir and print its path")
    ap.add_argument("--snapshot", action="store_true", help="copy build/src objects to build/ref (needs a matching ROM)")
    args = ap.parse_args()
    os.chdir(ROOT)
    if args.snapshot:
        snapshot()
        return 0
    if not args.src:
        ap.error("src is required")
    src = os.path.relpath(os.path.abspath(args.src), ROOT).replace(os.sep, "/")
    cc, opt, extra = makefile_flags(src)
    cc = args.cc or cc
    opt = ("-" + args.opt.lstrip("-")) if args.opt else opt
    if args.cflags is not None:
        extra = args.cflags.split()
    tmp = tempfile.mkdtemp(prefix="checkfunc_")
    try:
        if args.try_compilers:
            if not args.funcs:
                ap.error("--try-compilers needs at least one function name")
            combos = [(c, o, x) for c in ("281", "272") for o in ("-O2", "-O3")
                      for x in ([], ["-ffast-math"], ["-fno-delayed-branch"])]
            for c, o, x in combos:
                sub = tempfile.mkdtemp(dir=tmp)
                try:
                    obj = compile_file(src, sub, c, o, x)
                    _ok, scores = check(src, obj, args.funcs, False, quiet=True)
                    result = "  ".join(f"{n}: {scores.get(n, 'not found')}" for n in args.funcs)
                except SystemExit as e:
                    result = "compile failed: " + str(e).splitlines()[0]
                print(f"  gcc{c} {o} {' '.join(x):<22} {result}")
            return 0
        print(f"compiler gcc{cc}sn {opt} {' '.join(extra)}".rstrip())
        obj = compile_file(src, tmp, cc, opt, extra, warnings=args.warnings)
        ok, _ = check(src, obj, args.funcs, args.diff_all)
        return 0 if ok else 1
    finally:
        if args.keep:
            print("kept " + tmp)
        else:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
