import os
import pathlib
import re
import shlex
import shutil
import subprocess
import sys

CALL_TYPES = {"R_X86_64_PLT32", "R_AARCH64_CALL26", "R_AARCH64_JUMP26"}
RELOC_LINE = re.compile(r"^[0-9a-f]+\s+[0-9a-f]+\s+(R_\w+)\s+[0-9a-f]+\s+(\S+)")


def parse_relocations(text):
    relocs = {}
    for line in text.splitlines():
        m = RELOC_LINE.match(line.strip())
        if m:
            relocs.setdefault(m.group(2), set()).add(m.group(1))
    return relocs


def classify_relocations(relocs):
    functions = {name for name, kinds in relocs.items() if kinds and kinds <= CALL_TYPES}
    return functions, set(relocs) - functions


def render_stubs(functions):
    lines = ["void rs64_unimplemented(const char *name);", ""]
    for name in sorted(functions):
        lines.append(f"void {name}(void) {{")
        lines.append(f'    rs64_unimplemented("{name}");')
        lines.append("}")
        lines.append("")
    return "\n".join(lines)


def render_data(rows):
    lines = ['#include "rom_symbols.h"', ""]
    for name, kind, width, offset, size in rows:
        lines.append(f"unsigned char {name}[{size}] __attribute__((aligned(16)));")
    rom_rows = [r for r in rows if r[1] == "rom"]
    lines.append("")
    lines.append(f"const Rs64RomSymbol rs64_rom_symbols[{max(len(rom_rows), 1)}] = {{")
    for name, kind, width, offset, size in rom_rows:
        lines.append(f"    {{{name}, 0x{offset:X}, {size}, {width}}},")
    lines.append("};")
    lines.append(f"const unsigned int rs64_rom_symbol_count = {len(rom_rows)};")
    lines.append("")
    return "\n".join(lines)


def parse_tsv(text):
    rows = []
    for line in text.splitlines():
        if line.strip():
            n, k, w, o, s = line.split("\t")
            rows.append((n, k, int(w), int(o, 16), int(s)))
    return rows


SYSTEM_LIBRARIES = ("libc.so.6", "libm.so.6", "libc.so", "libm.so")


def tool(env, fallbacks):
    if os.environ.get(env):
        return os.environ[env]
    for name in fallbacks:
        if shutil.which(name):
            return name
    raise SystemExit(f"none of {', '.join(fallbacks)} found")


def compiler_command():
    if os.environ.get("RS64_CC"):
        return shlex.split(os.environ["RS64_CC"])
    return [os.environ.get("CC") or shutil.which("clang") or "cc"]


TABLE = pathlib.Path(__file__).resolve().parents[2] / "port" / "src" / "data_symbols.tsv"


def read_list(path):
    return [line for line in path.read_text().splitlines() if line.strip()]


def nm_symbols(paths, defined):
    out = subprocess.run([tool("RS64_NM", ["llvm-nm", "llvm-nm-18", "nm"]), "-P", "-A", *paths], capture_output=True, text=True, check=True).stdout
    names = set()
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 3:
            continue
        name, kind = parts[1], parts[2]
        if defined and kind not in ("U", "w", "v"):
            names.add(name)
        if not defined and kind == "U":
            names.add(name)
    return names


def system_symbols():
    cc = compiler_command()
    nm = tool("RS64_NM", ["llvm-nm", "llvm-nm-18", "nm"])
    names = set()
    for lib in SYSTEM_LIBRARIES:
        path = subprocess.run([*cc, f"-print-file-name={lib}"], capture_output=True, text=True).stdout.strip()
        if not path or path == lib or not pathlib.Path(path).exists():
            continue
        out = subprocess.run([nm, "-D", "--defined-only", path], capture_output=True, text=True).stdout
        for line in out.splitlines():
            parts = line.split()
            if parts:
                names.add(parts[-1].split("@")[0])
    return names


def readelf():
    return tool("RS64_READELF", ["llvm-readelf", "llvm-readelf-18", "readelf"])


def missing_symbols(build_dir, table_names=()):
    game = read_list(build_dir / "rs64_game_objects.txt")
    port = read_list(build_dir / "rs64_port_objects.txt")
    defined = nm_symbols(game + port, True) | system_symbols() | set(table_names)
    wanted = nm_symbols(game, False) - defined
    out = subprocess.run([readelf(), "-r", "-W", *game], capture_output=True, text=True, check=True).stdout
    relocs = {k: v for k, v in parse_relocations(out).items() if k in wanted}
    for name in wanted - set(relocs):
        relocs[name] = set()
    return classify_relocations(relocs)


def main(argv):
    if len(argv) != 2:
        print("usage: gen_stubs.py <build_dir> <out.c>", file=sys.stderr)
        return 2
    rows = parse_tsv(TABLE.read_text()) if TABLE.exists() else []
    functions, data = missing_symbols(pathlib.Path(argv[0]), [r[0] for r in rows])
    out = pathlib.Path(argv[1])
    text = render_stubs(functions) + "\n" + render_data(rows)
    if not out.exists() or out.read_text() != text:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text, newline="\n")
    if data:
        for name in sorted(data):
            print(f"undefined data symbol: {name}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
