import argparse
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]


def parse_nm(text):
    syms = {}
    for line in text.splitlines():
        parts = line.split()
        if len(parts) == 4:
            syms[parts[3]] = (int(parts[0], 16), int(parts[1], 16))
    return syms


def parse_sections(text):
    sections = []
    lines = text.splitlines()
    for i, line in enumerate(lines):
        m = re.match(r"\s*\d+\s+(\S+)\s+([0-9a-f]{8})\s+([0-9a-f]{8})\s+([0-9a-f]{8})\s", line)
        if m and i + 1 < len(lines) and "CODE" in lines[i + 1]:
            name, size, vma, lma = m.group(1), int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16)
            sections.append((name, vma, lma, size))
    return sections


def section_of(name, vram, sections):
    found = [s for s in sections if s[1] <= vram < s[1] + s[3]]
    if len(found) != 1:
        sys.exit("recomp_funcs: %s at 0x%08X is in %d code sections" % (name, vram, len(found)))
    return found[0]


def symbols_toml(funcs, syms, sections):
    groups = {}
    for name in funcs:
        if name not in syms:
            sys.exit("recomp_funcs: no symbol %s" % name)
        vram, size = syms[name]
        groups.setdefault(section_of(name, vram, sections), []).append((vram, name, size))
    out = []
    for (sname, vma, lma, size), entries in sorted(groups.items(), key=lambda kv: kv[0][1]):
        out.append("[[section]]\nname = \"%s\"\nrom = 0x%08X\nvram = 0x%08X\nsize = 0x%08X\nfunctions = [\n"
                   % (sname.lstrip("."), lma, vma, size))
        for vram, name, fsize in sorted(entries):
            out.append("    { name = \"recomp_%s\", vram = 0x%08X, size = 0x%X },\n" % (name, vram, fsize))
        out.append("]\n\n")
    return "".join(out)


def config_toml(syms_path, rom_path, out_dir, stubs=()):
    text = ("[input]\n"
            "symbols_file_path = \"%s\"\n"
            "rom_file_path = \"%s\"\n"
            "output_func_path = \"%s\"\n"
            "recomp_include = \"#include \\\"recomp_runtime.h\\\"\"\n"
            "functions_per_output_file = 1\n" % (syms_path, rom_path, out_dir))
    if stubs:
        text += "[patches]\nstubs = [%s]\n" % ", ".join("\"recomp_%s\"" % s for s in stubs)
    return text


def main(argv):
    ap = argparse.ArgumentParser(description="Recompile named functions of the matching build with N64Recomp")
    ap.add_argument("--elf", default=str(ROOT / "build/tyler.elf"))
    ap.add_argument("--rom", default=str(ROOT / "build/tyler.z64"))
    ap.add_argument("--out", default=str(ROOT / "build/recomp"))
    ap.add_argument("--stub", action="append", default=[])
    ap.add_argument("funcs", nargs="+")
    args = ap.parse_args(argv)
    nm = os.environ.get("RS64_MIPS_NM", "mips-linux-gnu-nm")
    objdump = os.environ.get("RS64_MIPS_OBJDUMP", "mips-linux-gnu-objdump")
    recomp = os.environ.get("RS64_N64RECOMP", os.path.expanduser("~/ppl-tools/N64Recomp-build/N64Recomp"))
    syms = parse_nm(subprocess.run([nm, "-S", args.elf], check=True, capture_output=True, text=True).stdout)
    sections = parse_sections(subprocess.run([objdump, "-h", args.elf], check=True, capture_output=True, text=True).stdout)
    out = pathlib.Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    syms_path = out / "syms.toml"
    syms_path.write_text(symbols_toml(args.funcs + args.stub, syms, sections))
    config = out / "recomp.toml"
    config.write_text(config_toml(syms_path, pathlib.Path(args.rom).resolve(), out, args.stub))
    return subprocess.run([recomp, str(config)], cwd=out).returncode


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
