#!/usr/bin/env python3
"""Static audit passes over the game's C (code audit, roadmap phase 4).

Each pass preprocesses the files the way the Makefile does (mips-linux-gnu-cpp, the same include paths and
defines), then runs a host tool over the preprocessed text. Nothing is written inside the repository: every output
goes under --out (default ~/rs64_audit/static).

    python3 tools/audit/audit.py all                     every pass over every src/**/*.c
    python3 tools/audit/audit.py warnings src/main/a.c   one pass over some files
    python3 tools/audit/audit.py decls --markdown docs/code_audit/declaration_mismatches.md

Passes:
  warnings  clang 18, -fsyntax-only -Wall -Wextra -Wconditional-uninitialized -Warray-bounds-pointer-arithmetic
  analyze   clang static analyzer: core, unix, alpha.core.CastSize, alpha.security.ArrayBoundV2
  gcc       GCC's own MIPS cc1 at -O2 with -Wall -Wextra -Wmaybe-uninitialized (flow-sensitive uninit warnings)
  decls     every FunctionDecl and file-scope VarDecl with external linkage, compared by name across all files

Each pass writes one text file per source file under <out>/<pass>/ and a summary <out>/<pass>_summary.txt.
`decls` also writes <out>/declaration_mismatches.md (or the path given to --markdown) and <out>/decls.json.

Gate use after a wave (only the files the wave touched):
    python3 tools/audit/audit.py warnings <files>
    python3 tools/audit/audit.py decls --touching <files>    # all files are compared; reports only symbols
                                                              # with a declaration in one of these files
Exit status of `decls` with --fail-on-high is 1 when any high-class mismatch is reported.
"""

import argparse
import collections
import concurrent.futures
import json
import os
import re
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
CPP = ["mips-linux-gnu-cpp", "-I", "./include/", "-I", "./ultralib/include/",
       "-DINCLUDE_ASM_USE_MACRO_INC", "-D_LANGUAGE_C", "-DAVOID_UB", "-E", "-lang-c"]
CLANG = ["clang", "--target=mips-linux-gnu", "-x", "cpp-output", "-std=gnu89", "-fno-color-diagnostics"]
WARN_FLAGS = ["-fsyntax-only", "-Wall", "-Wextra", "-Wconditional-uninitialized",
              "-Warray-bounds-pointer-arithmetic", "-ferror-limit=0"]
# The int-conversion and function-pointer errors stop the analyzer on a file; turn them into nothing so that every
# file is analysed (the warnings pass still reports them).
ANALYZE_FLAGS = ["--analyze", "-Xclang", "-analyzer-checker=core,unix,alpha.core.CastSize,alpha.security.ArrayBoundV2",
                 "-Wno-int-conversion", "-Wno-incompatible-function-pointer-types", "-Wno-incompatible-pointer-types",
                 "-Wno-implicit-function-declaration", "-Wno-implicit-int", "-Wno-return-type",
                 "-Xclang", "-analyzer-output=text", "-o", "/dev/null"]
GCC_CC1_CANDIDATES = ["/usr/lib/gcc-cross/mips-linux-gnu/12/cc1", "/usr/lib/gcc-cross/mips-linux-gnu/13/cc1",
                      "/usr/lib/gcc-cross/mips-linux-gnu/14/cc1"]
GCC_FLAGS = ["-fpreprocessed", "-quiet", "-O2", "-std=gnu89", "-mabi=32", "-march=vr4300", "-G0",
             "-Wall", "-Wextra", "-Wmaybe-uninitialized", "-Wno-builtin-declaration-mismatch",
             "-fno-diagnostics-color", "-o", "/dev/null"]

WARN_RE = re.compile(r"^(?P<file>[^:\s][^:]*):(?P<line>\d+):(?P<col>\d+): (?P<sev>warning|error): (?P<msg>.*?)"
                     r"(?: \[(?P<flag>[^\]]+)\])?$")


def rel(path):
    return os.path.relpath(path, REPO)


def find_sources(args):
    if args:
        return sorted(os.path.normpath(a) for a in args)
    out = []
    for root, _dirs, files in os.walk(os.path.join(REPO, "src")):
        for f in files:
            if f.endswith(".c"):
                out.append(rel(os.path.join(root, f)))
    return sorted(out)


def out_path(out, sub, src, ext):
    p = os.path.join(out, sub, src[:-2] + ext)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    return p


def preprocess(src, out):
    dst = out_path(out, "pp", src, ".i")
    if os.path.exists(dst) and os.path.getmtime(dst) >= newest_input_mtime(src):
        return dst
    r = subprocess.run(CPP + [src, "-o", dst], cwd=REPO, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"cpp failed on {src}: {r.stderr.strip()}")
    return dst


_HEADER_MTIME = None


def newest_input_mtime(src):
    """The source's mtime, or the newest header's, whichever is later (a cheap stand-in for a dependency list)."""
    global _HEADER_MTIME
    if _HEADER_MTIME is None:
        m = 0.0
        for root in ("include", "ultralib/include"):
            for d, _s, files in os.walk(os.path.join(REPO, root)):
                for f in files:
                    if f.endswith(".h"):
                        m = max(m, os.path.getmtime(os.path.join(d, f)))
        _HEADER_MTIME = m
    return max(_HEADER_MTIME, os.path.getmtime(os.path.join(REPO, src)))


def parse_diags(text, src):
    """Diagnostics from one tool run, keeping only those located in this repo (not ultralib headers)."""
    diags = []
    for line in text.splitlines():
        m = WARN_RE.match(line)
        if not m:
            continue
        f = os.path.normpath(m.group("file"))
        if f.startswith("ultralib") or f.startswith("/"):
            continue
        diags.append((f, int(m.group("line")), m.group("sev"), m.group("flag") or "", m.group("msg")))
    return diags


def run_tool(pass_name, src, out, cmd_for):
    pp = preprocess(src, out)
    cmd = cmd_for(pp)
    r = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
    text = r.stderr + r.stdout
    with open(out_path(out, pass_name, src, ".txt"), "w") as fh:
        fh.write(text)
    return src, parse_diags(text, src), r.returncode


def gcc_cc1():
    for c in GCC_CC1_CANDIDATES:
        if os.path.exists(c):
            return c
    sys.exit("no MIPS cc1 found (install gcc-mips-linux-gnu); tried " + ", ".join(GCC_CC1_CANDIDATES))


def diag_pass(name, files, out, jobs):
    if name == "warnings":
        def cmd(pp): return CLANG + WARN_FLAGS + [pp]
    elif name == "analyze":
        def cmd(pp): return CLANG + ANALYZE_FLAGS + [pp]
    else:
        cc1 = gcc_cc1()
        def cmd(pp): return [cc1, pp] + GCC_FLAGS
    results = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(lambda s: run_tool(name, s, out, cmd), files):
            results.append(res)
    write_diag_summary(name, results, out)
    return results


def write_diag_summary(name, results, out):
    by_flag = collections.Counter()
    seen = set()
    lines = []
    failed = []
    for src, diags, rc in results:
        if name == "analyze" and rc != 0:
            failed.append(src)
        for d in diags:
            if d in seen:  # header diagnostics repeat in every file that includes the header
                continue
            seen.add(d)
            f, ln, sev, flag, msg = d
            by_flag[(sev, flag or "(no flag)")] += 1
            lines.append(f"{f}:{ln}: {sev}: {msg}" + (f" [{flag}]" if flag else ""))
    path = os.path.join(out, f"{name}_summary.txt")
    with open(path, "w") as fh:
        fh.write(f"# {name}: {len(results)} files, {len(lines)} distinct diagnostics\n")
        if failed:
            fh.write(f"# tool exited non-zero on {len(failed)} files: {' '.join(failed)}\n")
        fh.write("\n## Counts by flag\n")
        for (sev, flag), n in sorted(by_flag.items(), key=lambda kv: -kv[1]):
            fh.write(f"{n:6d}  {sev:7s} {flag}\n")
        fh.write("\n## Diagnostics\n")
        fh.write("\n".join(sorted(lines, key=sort_key)) + "\n")
    print(f"{name}: {len(results)} files, {len(lines)} distinct diagnostics -> {path}")
    if failed:
        print(f"{name}: tool exited non-zero on {len(failed)} files: {' '.join(failed)}")


def sort_key(line):
    m = re.match(r"([^:]+):(\d+):", line)
    return (m.group(1), int(m.group(2))) if m else (line, 0)


# ---------------------------------------------------------------------------------------------------------------
# Declaration comparison

class LocTracker:
    """Clang's JSON dump omits a location's file and line when they equal the previously printed ones, so the
    current values are tracked by walking every node in document order. The input is a preprocessed `.i`, so the
    file and line wanted are the presumed ones (from the line markers), printed as `presumedFile` and
    `presumedLine` when they differ from the `.i` position. A presumed line equal to the `.i` line is not printed;
    that case is taken as "unchanged", which can misplace a declaration by a few lines at worst."""

    def __init__(self):
        self.file = None
        self.line = None

    def feed(self, loc):
        if not isinstance(loc, dict):
            return
        if "spellingLoc" in loc or "expansionLoc" in loc:
            self.feed(loc.get("spellingLoc"))
            self.feed(loc.get("expansionLoc"))
            return
        if "presumedFile" in loc:
            self.file = loc["presumedFile"]
        if "presumedLine" in loc:
            self.line = loc["presumedLine"]

    def walk(self, node):
        """Advance over a whole subtree (keys in the order clang printed them)."""
        if isinstance(node, dict):
            for k, v in node.items():
                if k == "loc":
                    self.feed(v)
                elif k == "range":
                    self.feed(v.get("begin"))
                    self.feed(v.get("end"))
                elif isinstance(v, (dict, list)):
                    self.walk(v)
        elif isinstance(node, list):
            for v in node:
                self.walk(v)


def where_of(node, tracker):
    """Location of a top-level decl: its `loc` (the name), using its expansion location when it is in a macro."""
    tracker.feed(node.get("loc"))
    f, ln = tracker.file, tracker.line
    return f, ln


def extract_decls(src, out):
    pp = preprocess(src, out)
    r = subprocess.run(CLANG + ["-fsyntax-only", "-w", "-Wno-int-conversion",
                                "-Wno-incompatible-function-pointer-types", "-Xclang", "-ast-dump=json", pp],
                       cwd=REPO, capture_output=True, text=True)
    if not r.stdout:
        raise RuntimeError(f"clang ast-dump failed on {src}: {r.stderr[-2000:]}")
    tu = json.loads(r.stdout)
    tracker = LocTracker()
    typedefs = {}
    decls = []
    for node in tu.get("inner", []):
        kind = node.get("kind")
        if node.get("isImplicit"):
            tracker.walk(node)
            continue
        if kind == "TypedefDecl":
            t = node.get("type", {})
            v = t.get("desugaredQualType", t.get("qualType"))
            if "(unnamed " in v or "(anonymous " in v:
                # `struct (unnamed struct at <file>:<line>)` differs between translation units; use the typedef
                # name as the tag instead.
                v = re.sub(r"\((?:unnamed|anonymous) (\w+) at [^)]*\)", r"\1 " + node["name"], v)
                v = re.sub(r"^(struct|union|enum) \1 ", r"\1 ", v)
            typedefs[node["name"]] = v
            tracker.walk(node)
            continue
        if kind not in ("FunctionDecl", "VarDecl"):
            tracker.walk(node)
            continue
        f, ln = where_of(node, tracker)
        name = node.get("name")
        storage = node.get("storageClass", "")
        is_def = False
        if kind == "FunctionDecl":
            is_def = any(c.get("kind") == "CompoundStmt" for c in node.get("inner", []))
        else:
            is_def = storage != "extern" or "init" in node
        tracker.walk(node)
        if storage == "static" or not name:
            continue
        t = node.get("type", {}).get("qualType", "")
        decls.append({"kind": kind, "name": name, "type": t, "file": os.path.normpath(f) if f else src,
                      "line": ln, "def": is_def, "tu": src})
    return {"tu": src, "typedefs": typedefs, "decls": decls}


TOKEN_RE = re.compile(r"[A-Za-z_]\w*|\S")
TAG_WORDS = ("struct", "union", "enum")


def canon(t, typedefs, depth=0):
    """Replace typedef names by what they stand for, until nothing changes. A name after struct/union/enum is a
    tag, not a typedef. Replacements are inserted without parentheses: that is exact for scalar, struct and
    pointer typedefs, and for array or function-pointer typedefs it still gives a string that is equal across
    files and classed correctly (it contains `[` or `(`), which is all the comparison needs."""
    if depth > 20:
        return t
    out, prev = [], ""
    for tok in TOKEN_RE.findall(t):
        if prev not in TAG_WORDS and tok in typedefs:
            out.append(typedefs[tok])
        else:
            out.append(tok)
        prev = tok
    new = normalise_type(" ".join(out))
    return new if new == t else canon(new, typedefs, depth + 1)


def normalise_type(t):
    t = re.sub(r"\s+", " ", t).strip()
    t = t.replace("signed int", "int").replace("long int", "long").replace("short int", "short")
    t = re.sub(r"\s*([*()\[\],])\s*", r"\1", t)
    t = t.replace(",", ", ")
    return t


def split_function_type(t):
    """'ret (a, b)' -> ('ret', ['a', 'b'], prototyped). Works on the last top-level parenthesised group."""
    depth = 0
    end = len(t.rstrip())
    if not t.rstrip().endswith(")"):
        return t, None, False
    i = end - 1
    while i >= 0:
        c = t[i]
        if c == ")":
            depth += 1
        elif c == "(":
            depth -= 1
            if depth == 0:
                break
        i -= 1
    ret = t[:i].strip()
    inner = t[i + 1:end - 1].strip()
    if inner == "":
        return ret, [], False
    params, depth, cur = [], 0, ""
    for c in inner:
        if c == "," and depth == 0:
            params.append(cur.strip())
            cur = ""
            continue
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        cur += c
    params.append(cur.strip())
    if params == ["void"]:
        params = []
    return ret, params, True


INT_WIDTH = [("long long", 64), ("char", 8), ("short", 16), ("long", 32), ("int", 32), ("_Bool", 8)]


def value_class(t):
    """'void', 'float', 'double', 'ptr', 'agg', 'int64' or 'int' for a canonical type string."""
    s = re.sub(r"\b(const|volatile|register|restrict)\b", "", t).strip()
    if s == "void":
        return "void"
    if "*" in s or "[" in s or "(" in s:
        return "ptr"
    if re.search(r"\b(struct|union)\b", s):
        return "agg"
    if re.search(r"\bdouble\b", s):
        return "double"
    if re.search(r"\bfloat\b", s):
        return "float"
    if "long long" in s:
        return "int64"
    return "int"


def int_shape(t):
    s = re.sub(r"\b(const|volatile|register)\b", "", t).strip()
    width = 32
    for word, w in INT_WIDTH:
        if word in s:
            width = w
            break
    if re.search(r"\benum\b", s):
        width = 32
    signed = "unsigned" not in s
    if s.startswith("char") or s == "char":
        signed = True  # plain char is unsigned on MIPS but the code never relies on it; treat as signed
    return width, signed


def strip_quals(t):
    return re.sub(r"\s+", " ", re.sub(r"\b(const|volatile|register|restrict)\b", "", t)).strip()


def compare_values(a, b):
    """'' if equal, else ('high'|'medium'|'low', short text). a is the declaration, b the definition."""
    if a == b:
        return None
    ca, cb = value_class(a), value_class(b)
    if ca != cb:
        return "high", f"decl {a} def {b}"
    if ca == "int":
        wa, sa = int_shape(a)
        wb, sb = int_shape(b)
        if (wa, sa) != (wb, sb):
            return "medium", f"decl {a} def {b}"
        if strip_quals(a) == strip_quals(b):
            return "low", f"qualifiers: decl {a} def {b}"
        return None  # e.g. enum vs int of the same shape
    if ca == "ptr":
        if strip_quals(a) == strip_quals(b):
            return "low", f"qualifiers: decl {a} def {b}"
        if "void*" in (strip_quals(a).replace(" ", ""), strip_quals(b).replace(" ", "")):
            return "low", f"void* against {b if 'void' in a else a}"
        return "low", f"decl {a} def {b}"
    return "low", f"decl {a} def {b}"


RANK = {"high": 3, "medium": 2, "low": 1}


def compare_functions(decl, ref, typedefs_of):
    da = canon(decl["type"], typedefs_of[decl["tu"]])
    db = canon(ref["type"], typedefs_of[ref["tu"]])
    if da == db:
        return None
    ra, pa, proto_a = split_function_type(da)
    rb, pb, proto_b = split_function_type(db)
    found = []
    c = compare_values(ra, rb)
    if c:
        cls, text = c
        if "void" in (value_class(ra), value_class(rb)):
            cls = "high"
        found.append((cls, "ret " + text))
    if pa is None or pb is None:
        found.append(("high", f"not both functions: {da} / {db}"))
    elif not proto_a or not proto_b:
        if proto_a != proto_b and (pa or pb):
            found.append(("low", "() list against " + ("decl" if proto_b else "def") + " prototype"))
    elif len(pa) != len(pb) or ("..." in pa) != ("..." in pb):
        found.append(("high", f"count decl {pa} def {pb}"))
    else:
        for i, (x, y) in enumerate(zip(pa, pb)):
            c = compare_values(x, y)
            if c:
                found.append((c[0], f"p{i} {c[1]}"))
    if not found:
        return None
    worst = max(found, key=lambda f: RANK[f[0]])[0]
    return worst, "; ".join(t for _c, t in found)


def compare_vars(decl, ref, typedefs_of):
    da = canon(decl["type"], typedefs_of[decl["tu"]])
    db = canon(ref["type"], typedefs_of[ref["tu"]])
    if da == db:
        return None
    # `T x[]` against `T x[N]` is the normal extern form.
    ba = re.sub(r"\[\d*\]", "[]", da)
    bb = re.sub(r"\[\d*\]", "[]", db)
    if ba == bb:
        return None
    if strip_quals(ba) == strip_quals(bb):
        return "low", f"qualifiers: {da} / {db}"
    ca, cb = value_class(da), value_class(db)
    if ca != cb:
        return "high", f"{da} / {db}"
    if ca == "int" and int_shape(da) != int_shape(db):
        return "high", f"{da} / {db}"  # a different-width view of a global reads the wrong bytes (big-endian)
    return "low", f"{da} / {db}"


def decls_pass(files, out, jobs, markdown, touching, fail_on_high):
    all_files = find_sources([])
    results = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for res in ex.map(lambda s: extract_decls(s, out), all_files):
            results.append(res)
    typedefs_of = {r["tu"]: r["typedefs"] for r in results}
    sites = collections.defaultdict(dict)  # name -> (file, line) -> decl  (dedupe header decls seen by many TUs)
    for r in results:
        for d in r["decls"]:
            key = (d["file"], d["line"])
            prev = sites[d["name"]].get(key)
            if prev is None or (d["def"] and not prev["def"]):
                sites[d["name"]][key] = d
    with open(os.path.join(out, "decls.json"), "w") as fh:
        json.dump({n: list(v.values()) for n, v in sites.items()}, fh)

    touch = set(os.path.normpath(t) for t in touching) if touching else None
    rows = {"FunctionDecl": [], "VarDecl": []}
    for name, by_site in sorted(sites.items()):
        ds = list(by_site.values())
        if len(ds) < 2:
            continue
        if touch is not None and not any(d["file"] in touch for d in ds):
            continue
        if all(d["file"].startswith("ultralib") for d in ds):
            continue
        kinds = set(d["kind"] for d in ds)
        kind = "FunctionDecl" if "FunctionDecl" in kinds else "VarDecl"
        defs = [d for d in ds if d["def"]]
        ref = defs[0] if defs else sorted(ds, key=lambda d: (not d["file"].startswith("include"), d["file"],
                                                             d["line"] or 0))[0]
        cmp = compare_functions if kind == "FunctionDecl" else compare_vars
        diffs = collections.defaultdict(list)
        worst = None
        for d in ds:
            if d is ref:
                continue
            if d["kind"] != ref["kind"]:
                res = ("high", f"{d['kind']} against {ref['kind']}")
            else:
                res = cmp(d, ref, typedefs_of)
            if not res:
                continue
            diffs[res].append(d)
            if worst is None or RANK[res[0]] > RANK[worst]:
                worst = res[0]
        if worst:
            rows[kind].append((worst, name, ref, defs, diffs))
    write_decl_markdown(rows, markdown or os.path.join(out, "declaration_mismatches.md"), touch)
    nhigh = sum(1 for k in rows for r in rows[k] if r[0] == "high")
    return 1 if (fail_on_high and nhigh) else 0


def site(d):
    f = d["file"]
    if f.startswith("src/"):
        f = f[4:]
    return f"{f}:{d['line']}"


def write_decl_markdown(rows, path, touch):
    funcs, gvars = rows["FunctionDecl"], rows["VarDecl"]
    by_class = collections.defaultdict(list)
    for r in funcs:
        by_class[r[0]].append(r)
    gclass = collections.defaultdict(list)
    for r in gvars:
        gclass[r[0]].append(r)
    head = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=REPO, capture_output=True, text=True)
    commit = head.stdout.strip() or "(git not available here; see the commit that added this file)"
    with open(path, "w") as fh:
        fh.write("# Declaration mismatches\n\n")
        fh.write("Generated by `python3 tools/audit/audit.py decls` (clang 18 JSON AST of every preprocessed "
                 "`src/**/*.c`, compared by name). **Not reviewed by hand**; regenerate rather than edit.\n\n")
        if touch:
            fh.write("Only symbols with a declaration in these files: " + ", ".join(sorted(touch)) + "\n\n")
        fh.write("How to read it: the reference is the definition, or for a symbol still in assembly the first "
                 "declaration (headers first), marked *(no C definition)*. `ret decl X def Y` means a declaration "
                 "says it returns `X` and the reference returns `Y`; `p0` is the first parameter; `count` shows "
                 "both parameter lists. Types are shown after typedefs are expanded (`s32` is `long`). Paths are "
                 "relative to `src/` unless they start with `include/`.\n\n")
        fh.write("- **High:** return or parameter value class differs (void, integer, 64-bit integer, float, "
                 "double, pointer, struct), or the parameter count differs. For globals: a different value class "
                 "or a different integer width (on this big-endian CPU a narrower view reads the upper bytes).\n")
        fh.write("- **Medium:** an integer return or parameter of a different width or signedness.\n")
        fh.write("- **Low:** pointer target types, `void *` against another pointer, `()` lists, qualifiers.\n\n")
        for cls, title in (("high", "High class"), ("medium", "Medium class"), ("low", "Low class")):
            rs = by_class.get(cls, [])
            fh.write(f"## {title} functions ({len(rs)} symbols)\n\n")
            write_rows(fh, rs)
        for cls, title in (("high", "high"), ("low", "low")):
            rs = gclass.get(cls, [])
            fh.write(f"## Globals with conflicting types, {title} class ({len(rs)})\n\n")
            write_rows(fh, rs)
    print(f"decls: {len(funcs)} functions and {len(gvars)} globals with mismatches -> {path}")
    for cls in ("high", "medium", "low"):
        print(f"  functions {cls}: {len(by_class.get(cls, []))}")
    for cls in ("high", "low"):
        print(f"  globals {cls}: {len(gclass.get(cls, []))}")


def write_rows(fh, rs):
    if not rs:
        fh.write("None.\n\n")
        return
    fh.write("| Symbol | Reference | Differing declarations: difference |\n|---|---|---|\n")
    for _cls, name, ref, defs, diffs in rs:
        refs = site(ref) + ("" if defs else " *(no C definition)*")
        parts = []
        for (_c, text), ds in sorted(diffs.items(), key=lambda kv: -RANK[kv[0][0]]):
            locs = sorted(set(site(d) for d in ds))
            parts.append(", ".join(locs) + ": " + text.replace("|", "\\|"))
        fh.write(f"| `{name}` | {refs} | " + "<br>".join(parts) + " |\n")
    fh.write("\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("pass_name", choices=["warnings", "analyze", "gcc", "decls", "all"])
    ap.add_argument("files", nargs="*", help="C files (default: every src/**/*.c)")
    ap.add_argument("--out", default=os.path.expanduser("~/rs64_audit/static"))
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--markdown", help="decls: where to write the markdown list")
    ap.add_argument("--touching", nargs="*", help="decls: report only symbols declared in these files")
    ap.add_argument("--fail-on-high", action="store_true", help="decls: exit 1 if a high-class mismatch is found")
    a = ap.parse_intermixed_args()  # files may come after the options
    out = os.path.abspath(a.out)
    if out == REPO or out.startswith(REPO + os.sep):
        sys.exit("--out must be outside the repository")
    os.makedirs(out, exist_ok=True)
    files = find_sources(a.files)
    rc = 0
    passes = ["warnings", "analyze", "gcc", "decls"] if a.pass_name == "all" else [a.pass_name]
    for p in passes:
        if p == "decls":
            rc |= decls_pass(files, out, a.jobs, a.markdown, a.touching, a.fail_on_high)
        else:
            diag_pass(p, files, out, a.jobs)
    return rc


if __name__ == "__main__":
    sys.exit(main())
