#!/usr/bin/env python3
"""Write a host-compilable copy of a game C file that contains MIPS-only inline assembly.

usage: hostify.py <game file.c> <output.c>

The game file is not changed. Every game file the host harness compiles goes through this script; a file without
inline assembly is copied unchanged. A `#line 1 "<game file>"` directive at the top, and replacements that keep the
line count, point every compiler and sanitizer report back at the original file and line.

What is replaced:

  static inline f32 sqrtfAsm(f32 x) { ... sqrt.s ... }         -> returns sqrtf(x)
  static inline f32 sqrtfAsmMovable(f32 x) { ... sqrt.s ... }  -> returns sqrtf(x)
  static inline f32 fabsfAsm(f32 x) { ... abs.s ... }          -> returns the absolute value
      (sqrt.s and abs.s are IEEE single-precision square root and absolute value, so the values are the same)

  file-scope __asm__ / asm blocks:
    data under a label (.globl NAME / NAME: / .word, .half, .byte)
                                    -> a C byte array NAME holding the bytes in the game's (big-endian) order,
                                       so code that reads the symbol as bytes sees what the N64 sees
    data with no label (alignment padding words)       -> dropped
    only .set NAME, VALUE (absolute symbols)           -> kept: the host assembler accepts it as it is

Anything else inside an __asm__ block is an error: the script does not guess what it means.
"""
import re
import sys

HELPERS = {
    "sqrtfAsm": "static inline f32 sqrtfAsm(f32 x) { return sqrtf(x); } /* host: sqrt.s */",
    "sqrtfAsmMovable": "static inline f32 sqrtfAsmMovable(f32 x) { return sqrtf(x); } /* host: sqrt.s */",
    "fabsfAsm": "static inline f32 fabsfAsm(f32 x) { return x < 0.0f ? -x : x; } /* host: abs.s */",
}
HELPER_DEF = re.compile(r"^\s*static\s+(?:inline|__inline__)\s+f32\s+(\w+)\s*\(\s*f32\s+\w+\s*\)\s*\{.*__asm__")
BLOCK_START = re.compile(r"^\s*(?:__asm__|asm)\s*\(")
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
SIZES = {".word": 4, ".half": 2, ".short": 2, ".byte": 1}


def block_text(lines):
    """The assembler text of an asm(...) block: its string literals joined, escapes resolved."""
    parts = []
    for line in lines:
        for s in STRING.findall(line):
            parts.append(bytes(s, "utf-8").decode("unicode_escape"))
    return "".join(parts)


def convert_block(text, where):
    """Return (replacement C text or None to keep the block, description)."""
    stmts = [s.strip() for s in re.split(r"[\n;]", text) if s.strip()]
    if stmts and all(s.startswith(".set ") for s in stmts):
        return None, "kept .set"
    arrays = []  # [name, bytearray]
    current = None
    for s in stmts:
        m = re.match(r"^(\w+):$", s)
        if m:
            current = [m.group(1), bytearray()]
            arrays.append(current)
            continue
        op = s.split()[0]
        if op in (".section", ".align", ".globl", ".global", ".balign"):
            continue
        if op in SIZES:
            for v in s[len(op):].split(","):
                val = int(v.strip(), 0) & ((1 << (8 * SIZES[op])) - 1)
                if current is not None:
                    current[1] += val.to_bytes(SIZES[op], "big")
            continue
        sys.exit(f"{where}: unknown directive in __asm__ block, not converted: {s}")
    # Re-emitted as host assembly (.byte in big-endian order) rather than as a C definition, so the file's own
    # extern declaration of the symbol, whatever its C type, still matches.
    body = []
    for name, data in arrays:
        body.append(f".globl {name}\\n{name}:\\n.byte " + ",".join(f"0x{b:02X}" for b in data) + "\\n")
    if not body:
        return "/* host: __asm__ padding words dropped */", "dropped padding"
    return ('__asm__(".section .rodata\\n.balign 4\\n' + "".join(body) +
            '.text"); /* host: __asm__ data as big-endian bytes */'), "data -> big-endian .byte"


def main():
    src, out = sys.argv[1], sys.argv[2]
    lines = open(src, encoding="utf-8").read().split("\n")
    result = [f'#line 1 "{src}"']
    notes = []
    i = 0
    while i < len(lines):
        line = lines[i]
        m = HELPER_DEF.match(line)
        if m and m.group(1) in HELPERS:
            result.append(HELPERS[m.group(1)])
            notes.append(f"{i + 1}: {m.group(1)}")
            i += 1
            continue
        if BLOCK_START.match(line):
            j = i
            while not lines[j].rstrip().endswith(");"):
                j += 1
            block = lines[i:j + 1]
            repl, what = convert_block(block_text(block), f"{src}:{i + 1}")
            if repl is None:
                result.extend(block)
            else:
                result.append(repl)
                result.extend([""] * (len(block) - 1))
            notes.append(f"{i + 1}: {what}")
            i = j + 1
            continue
        code = "" if line.strip().startswith(("/*", "*")) else line.split("//")[0]
        if "__asm__" in code or re.search(r"\basm\s*\(", code):
            sys.exit(f"{src}:{i + 1}: unknown inline assembly, not converted: {line.strip()}")
        result.append(line)
        i += 1
    open(out, "w", encoding="utf-8", newline="\n").write("\n".join(result))
    if notes:
        print(f"hostify: {src}: " + "; ".join(notes))


if __name__ == "__main__":
    main()
