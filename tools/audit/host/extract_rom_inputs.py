#!/usr/bin/env python3
"""Extract the host sanitizer harness inputs from the ROM into a directory OUTSIDE the repo.

Walks the data blob manifest (docs/data_blob/data_blob.md) and writes:

  <out>/zz/<segment>/<path>.zz      every compressed asset, exactly the bytes the game feeds to inflate
                                    (manifest compressed_size bytes from the asset offset)
  <out>/zz/<segment>/<path>.ref     Python zlib.decompress of the same bytes (the reference output)
  <out>/zz_index.tsv                one line per stream: path, compressed size, manifest decompressed size,
                                    reference size, reference status
  <out>/jfif/<segment>/<path>.jpg   every asset (raw, or decompressed) that starts with a JFIF SOI/APP0
  <out>/jfif_index.tsv              path, size, stored compressed (0/1)
  <out>/manifest_<seg>.bin          the raw (big-endian) manifest of each segment, for the lookup harness
  <out>/lookup_index.tsv            segment, file/dir, path relative to the segment, sizes, flags
  <out>/hmt_rgb/<path>__<n>.rgb     the pixels of every HMT texture whose format nibble is 3 (24-bit RGB, the
                                    only format downscaleImageHalfResBoxFilter changes): width * height * 3 bytes
  <out>/hmt_rgb_index.tsv           rgb file, width, height, format word, and a histogram line per format
  <out>/rodata.c                    C definitions of the rodata tables the harnessed C files reference
                                    through INCLUDE_RODATA / extern, generated from splat's asm/ output

Nothing derived from the ROM is written into the repository.
"""
import argparse
import hashlib
import os
import re
import struct
import sys
import zlib

ROM_SHA1 = "ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d"
SEGMENT_OFFSET = 0x144340
NUM_SEGMENTS = 2
DATA_OFFSET = SEGMENT_OFFSET + 0x20 * NUM_SEGMENTS

# Tables referenced by the harnessed files that live in splat output, not in C.
RODATA_TABLES = [
    # (asm file relative to repo, label, C declaration)
    ("asm/nonmatchings/menu_overlay/jfif_handling/D_menu_overlay_800A76E0.s", "D_menu_overlay_800A76E0",
     "const u8 D_menu_overlay_800A76E0[80]"),
    ("asm/nonmatchings/menu_overlay/jfif_handling/D_menu_overlay_800A7730.s", "D_menu_overlay_800A7730",
     "const f64 D_menu_overlay_800A7730[8]"),
    ("asm/data/main/38440.data.s", "D_main_80037840", "u8 D_main_80037840[4]"),
    ("asm/data/main/38440.data.s", "D_main_80037844", "f32 D_main_80037844"),
    ("asm/data/main/38440.data.s", "D_main_80037848", "f32 D_main_80037848"),
    ("asm/data/main/38440.data.s", "D_main_8003784C", "Vec3f D_main_8003784C"),
]


def safe_name(raw):
    name = raw.split(b"\0", 1)[0].decode("latin-1")
    name = name.replace("/", "_").replace("\\", "_")
    if name in ("", ".", ".."):
        name = "_unnamed"
    return name


def is_jfif(data):
    return len(data) > 11 and data[0:4] == b"\xff\xd8\xff\xe0" and data[6:11] == b"JFIF\0"


def walk(entries, start, count, prefix, out, dirs=None):
    i = start
    end = start + count
    while i < end:
        off, dsize, csize, flags, _unk, dirsize, name = entries[i]
        if flags == 0x80:
            n = dirsize // 32
            if dirs is not None:
                dirs.append(prefix + [safe_name(name)])
            walk(entries, i + 1, n - 1, prefix + [safe_name(name)], out, dirs)
            i += n
        else:
            out.append((prefix + [safe_name(name)], off, dsize, csize, flags))
            i += 1


def parse_label(path, label):
    """Return the big-endian bytes of one splat data label."""
    lines = open(path, encoding="utf-8").read().splitlines()
    data = bytearray()
    inside = False
    for line in lines:
        if re.match(r"\s*dlabel\s+" + re.escape(label) + r"\s*$", line):
            inside = True
            continue
        if inside and re.match(r"\s*(enddlabel|dlabel)\b", line):
            break
        if not inside:
            continue
        m = re.match(r"\s*/\*\s*[0-9A-F]+\s+[0-9A-F]+\s+([0-9A-F]+)\s*\*/\s*\.(double|float|word)\b", line)
        if m:
            data += bytes.fromhex(m.group(1))
            continue
        m = re.match(r"\s*/\*.*\*/\s*\.byte\s+(0x[0-9A-Fa-f]+|\d+)", line)
        if m:
            data.append(int(m.group(1), 0) & 0xFF)
            continue
        m = re.match(r"\s*/\*.*\*/\s*\.(short|half)\s+(0x[0-9A-Fa-f]+|-?\d+)", line)
        if m:
            data += struct.pack(">H", int(m.group(2), 0) & 0xFFFF)
            continue
        m = re.match(r"\s*/\*.*\*/\s*\.word\s+(0x[0-9A-Fa-f]+|-?\d+)", line)
        if m:
            data += struct.pack(">I", int(m.group(1), 0) & 0xFFFFFFFF)
            continue
    if not data:
        raise SystemExit(f"could not parse {label} from {path}")
    return bytes(data)


def c_initializer(decl, data):
    """Emit host-endian values for a big-endian table, by element type."""
    if decl.startswith("const u8") or decl.startswith("u8"):
        n = int(re.search(r"\[(\d+)\]", decl).group(1))
        vals = list(data[:n]) + [0] * max(0, n - len(data))
        return "{" + ", ".join(f"0x{v:02X}" for v in vals) + "}"
    if "f64" in decl:
        vals = struct.unpack(f">{len(data) // 8}d", data[: len(data) // 8 * 8])
        return "{" + ", ".join(repr(v) for v in vals) + "}"
    if decl.startswith("Vec3f"):
        vals = struct.unpack(">3f", data[:12])
        return "{" + ", ".join(repr(v) + "f" for v in vals) + "}"
    if decl.startswith("f32"):
        return repr(struct.unpack(">f", data[:4])[0]) + "f"
    raise SystemExit(f"no initializer rule for {decl}")


def write_rodata(repo, out):
    lines = [
        "/* Generated by tools/audit/host/extract_rom_inputs.py from splat's asm/ output. Not for the repo. */",
        '#include "PR/ultratypes.h"',
        "typedef f32 Vec3f[3];",
    ]
    for rel, label, decl in RODATA_TABLES:
        data = parse_label(os.path.join(repo, rel), label)
        lines.append(f"{decl} = {c_initializer(decl, data)};")
    with open(os.path.join(out, "rodata.c"), "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def hmt_textures(data):
    """(index, width, height, flags_type, pixel offset) of every texture entry of an HMT file (docs/hmt_files)."""
    out = []
    if len(data) < 8:
        return out
    tex_off = struct.unpack(">I", data[4:8])[0]
    if tex_off + 4 > len(data):
        return out
    count = struct.unpack(">H", data[tex_off:tex_off + 2])[0]  # u16 count, u16 padding
    for n in range(min(count, 4096)):
        e = tex_off + 4 + n * 0x34
        if e + 0x34 > len(data):
            break
        pix0 = struct.unpack(">I", data[e:e + 4])[0]
        w, h, _one, _depth, fmt = struct.unpack(">HHBBH", data[e + 0x28:e + 0x30])
        out.append((n, w, h, fmt, pix0))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", required=True)
    ap.add_argument("--repo", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    rom = open(args.rom, "rb").read()
    sha = hashlib.sha1(rom).hexdigest()
    if sha != ROM_SHA1:
        print(f"warning: ROM sha1 {sha} is not the USA 1.0 ROM", file=sys.stderr)

    repo_abs = os.path.realpath(args.repo)
    out_abs = os.path.realpath(args.out)
    if out_abs == repo_abs or out_abs.startswith(repo_abs + os.sep):
        raise SystemExit("refusing to write ROM-derived data inside the repository")
    os.makedirs(out_abs, exist_ok=True)

    assets = []
    lookup_lines = []
    for seg in range(NUM_SEGMENTS):
        hdr = rom[SEGMENT_OFFSET + seg * 0x20: SEGMENT_OFFSET + (seg + 1) * 0x20]
        seg_name = safe_name(hdr[0:16])
        seg_off = struct.unpack(">I", hdr[0x1C:0x20])[0]
        base = DATA_OFFSET + seg_off
        block_size, _flags, manifest_size = struct.unpack(">IHH", rom[base: base + 8])
        manifest = rom[base + block_size: base + block_size + manifest_size]
        entries = [struct.unpack(">IIIBBH16s", manifest[i: i + 32]) for i in range(0, len(manifest) - 31, 32)]
        found = []
        dirs = []
        walk(entries, 0, len(entries), [seg_name], found, dirs)
        # Raw (big-endian) manifest for the lookup harness, which byte-swaps it the way the game would see it.
        open(os.path.join(out_abs, f"manifest_{seg}.bin"), "wb").write(manifest)
        for path, off, dsize, csize, flags in found:
            assets.append((path, base + off, dsize, csize, flags))
            # Lookup names are relative to the segment, as the game passes them (e.g. "backdrop/title").
            lookup_lines.append(f"{seg}\tfile\t{'/'.join(path[1:])}\t{dsize}\t{csize}\t{flags}")
        for path in dirs:
            lookup_lines.append(f"{seg}\tdir\t{'/'.join(path[1:])}\t0\t0\t128")
    with open(os.path.join(out_abs, "lookup_index.tsv"), "w", newline="\n") as f:
        f.write("\n".join(lookup_lines) + "\n")

    zz_lines = []
    jf_lines = []
    rgb_lines = []
    fmt_hist = {}
    n_zz = n_bad = 0
    for path, romoff, dsize, csize, flags in assets:
        rel = os.path.join(*path)
        if csize != 0xFFFFFFFF and not (flags & 4):
            stream = rom[romoff: romoff + csize]
            status = "ok"
            try:
                d = zlib.decompressobj()
                ref = d.decompress(stream)
                if not d.eof:
                    status = "truncated"
            except zlib.error as e:
                ref = b""
                status = "error:" + str(e).replace("\t", " ")
            if status != "ok" or len(ref) != dsize:
                n_bad += 1
            dst = os.path.join(out_abs, "zz", rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            open(dst + ".zz", "wb").write(stream)
            open(dst + ".ref", "wb").write(ref)
            zz_lines.append(f"{rel}\t{csize}\t{dsize}\t{len(ref)}\t{status}")
            n_zz += 1
            content = ref
            stored_compressed = 1
        else:
            content = rom[romoff: romoff + dsize]
            stored_compressed = 0
        if is_jfif(content):
            dst = os.path.join(out_abs, "jfif", rel) + ".jpg"
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            open(dst, "wb").write(content)
            jf_lines.append(f"{rel}\t{len(content)}\t{stored_compressed}")
        if rel.endswith("_HMT"):
            for n, w, h, fmt, pix0 in hmt_textures(content):
                fmt_hist[fmt & 0xF] = fmt_hist.get(fmt & 0xF, 0) + 1
                if (fmt & 0xF) == 3 and w and h and pix0 + w * h * 3 <= len(content):
                    name = os.path.join("hmt_rgb", rel) + f"__{n}.rgb"
                    dst = os.path.join(out_abs, name)
                    os.makedirs(os.path.dirname(dst), exist_ok=True)
                    open(dst, "wb").write(content[pix0: pix0 + w * h * 3])
                    rgb_lines.append(f"{name}\t{w}\t{h}\t0x{fmt:04X}")

    with open(os.path.join(out_abs, "zz_index.tsv"), "w", newline="\n") as f:
        f.write("\n".join(zz_lines) + "\n")
    with open(os.path.join(out_abs, "jfif_index.tsv"), "w", newline="\n") as f:
        f.write("\n".join(jf_lines) + "\n")
    with open(os.path.join(out_abs, "hmt_rgb_index.tsv"), "w", newline="\n") as f:
        f.write("".join(line + "\n" for line in rgb_lines))
        for k in sorted(fmt_hist):
            f.write(f"# format {k}: {fmt_hist[k]} textures\n")
    write_rodata(args.repo, out_abs)
    print(f"HMT 24-bit RGB textures: {len(rgb_lines)}; texture formats {dict(sorted(fmt_hist.items()))}")
    print(f"assets: {len(assets)}  compressed streams: {n_zz} (reference problems: {n_bad})  JFIF: {len(jf_lines)}")


if __name__ == "__main__":
    main()
