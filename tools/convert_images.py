#!/usr/bin/env python3
import json
import os
import struct
import sys
import zlib

ALPHA = 0x8000
KEY = 0x4000
LAYER_I4 = 0x0800
LAYER_I8 = 0x0400


class ImageError(Exception):
    pass


def w5(v):
    return (v << 3) | (v >> 2)


def row_bytes(t, ft, w):
    if t == 0:
        return (w + 1) // 2
    if t == 1:
        return w
    if t == 2:
        return 2 * w
    if t == 3:
        return 4 * w if ft & ALPHA else 3 * w
    if t == 4:
        return w if ft & ALPHA else (w + 1) // 2
    if t == 5:
        return 2 * w if ft & ALPHA else w
    raise ImageError(f"unknown image type {t}")


def take(data, off, size, what):
    if off is None:
        raise ImageError(f"NULL {what} offset")
    if off < 0 or off + size > len(data):
        raise ImageError(f"{what} at 0x{off:X}+0x{size:X} runs past the file end 0x{len(data):X}")
    return data[off:off + size]


def palette_rgba(data, img, count):
    ft = img["ft"]
    size = 4 if ft & ALPHA else 3
    raw = take(data, img["palette"], count * size, "palette")
    key = img["trans"][:3]
    out = []
    for i in range(count):
        e = raw[i * size:i * size + size]
        if ft & ALPHA:
            a = 255 if e[3] else 0
        elif ft & KEY:
            a = 0 if e[:3] == key else 255
        else:
            a = 255
        out.append(bytes(e[:3]) + bytes([a]))
    return out


def nibbles(row, w):
    out = []
    for x in range(w):
        b = row[x >> 1]
        out.append(b >> 4 if x % 2 == 0 else b & 0xF)
    return out


def decode_pixels(t, ft, w, h, src, trans, pal):
    rb = row_bytes(t, ft, w)
    out = bytearray()
    key = trans[:3]
    for y in range(h):
        row = src[y * rb:(y + 1) * rb]
        if t == 0:
            for i in nibbles(row, w):
                out += pal[i]
        elif t == 1:
            for i in row:
                out += pal[i]
        elif t == 2:
            kr, kg, kb = key[0] >> 3, key[1] >> 3, key[2] >> 3
            for x in range(w):
                px = (row[2 * x] << 8) | row[2 * x + 1]
                r, g, b = (px >> 10) & 31, (px >> 5) & 31, px & 31
                if ft & ALPHA:
                    a = 255 if px & 0x8000 else 0
                elif ft & KEY:
                    a = 0 if (r, g, b) == (kr, kg, kb) else 255
                else:
                    a = 255
                out += bytes([w5(r), w5(g), w5(b), a])
        elif t == 3:
            if ft & ALPHA:
                out += row
            else:
                for x in range(w):
                    p = row[3 * x:3 * x + 3]
                    a = 0 if ft & KEY and p == key else 255
                    out += p + bytes([a])
        elif t == 4:
            if ft & ALPHA:
                for b in row:
                    i, a = (b >> 4) * 17, (b & 0xF) * 17
                    out += bytes([i, i, i, a])
            else:
                kv = trans[0] & 0xF0
                for n in nibbles(row, w):
                    a = 0 if ft & KEY and (n << 4) == kv else 255
                    out += bytes([n * 17] * 3 + [a])
        elif t == 5:
            if ft & ALPHA:
                for x in range(w):
                    i, a = row[2 * x], row[2 * x + 1]
                    out += bytes([i, i, i, a])
            else:
                for i in row:
                    a = 0 if ft & KEY and i == trans[0] else 255
                    out += bytes([i, i, i, a])
    return bytes(out)


def decode_image(data, img, layer=False):
    w, h = img["width"], img["height"]
    if layer:
        if img["ft"] & LAYER_I4:
            t = 4
        elif img["ft"] & LAYER_I8:
            t = 5
        else:
            raise ImageError("image has no extra layer")
        ft, w, h, off = t, w >> img["lod"], h >> img["lod"], img["pixels"][1]
    else:
        ft = img["ft"]
        t, off = ft & 0xF, img["pixels"][0]
    src = take(data, off, row_bytes(t, ft, w) * h, "pixels")
    pal = None
    if t in (0, 1):
        pal = palette_rgba(data, {**img, "ft": ft}, 16 if t == 0 else 256)
    return decode_pixels(t, ft, w, h, src, img["trans"], pal)


def png_chunk(kind, body):
    return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)


def write_png(path, width, height, rgba):
    stride = width * 4
    raw = b"".join(b"\0" + rgba[y * stride:(y + 1) * stride] for y in range(height))
    png = b"\x89PNG\r\n\x1a\n"
    png += png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    png += png_chunk(b"IDAT", zlib.compress(raw, 9))
    png += png_chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def read_png(path):
    with open(path, "rb") as f:
        data = f.read()
    pos = 8
    idat = b""
    width = height = 0
    while pos < len(data):
        n = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            width, height = struct.unpack(">II", body[:8])
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    raw = zlib.decompress(idat)
    stride = width * 4
    rgba = b"".join(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)] for y in range(height))
    return width, height, rgba


ENTRY = struct.Struct(">8IIIHHBBH4s")
PARTIAL = struct.Struct(">HBBHH4s")
NAME_LEN = 16
SAFE = set(b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-")
JFIF_MAGIC = b"\xff\xd8\xff\xe0"
MAX_SIDE = 1024
MAX_PARTIAL_HEIGHT = 8192
TERRAIN_TILE_BYTES = 0x820
TERRAIN_PIX_BYTES = 0x800
TERRAIN_SIDE = 64


def safe_name(raw):
    raw = raw.split(b"\0", 1)[0]
    name = "".join(chr(c) if c in SAFE else "_" for c in raw)
    return name or "unnamed"


def read_name(data, off):
    if off is None or off <= 0 or off >= len(data):
        return "unnamed"
    return safe_name(data[off:off + NAME_LEN])


def parse_entry(data, pos, base):
    fields = ENTRY.unpack(take(data, pos, ENTRY.size, "texture entry"))
    offs, pal, name, w, h, levels, lod, ft, trans = list(fields[:8]), *fields[8:]
    return {"name": read_name(data, base + name if name else None), "width": w, "height": h, "ft": ft,
            "levels": levels, "lod": lod, "trans": trans,
            "pixels": [base + o if o else None for o in offs],
            "palette": base + pal if pal else None}


def parse_hmt(data):
    _materials, _pad, toff = struct.unpack(">HHI", take(data, 0, 8, "HMT header"))
    if toff == 0:
        return []
    count = struct.unpack(">H", take(data, toff, 2, "texture count"))[0]
    take(data, toff + 4, count * ENTRY.size, "texture table")
    return [parse_entry(data, toff + 4 + i * ENTRY.size, 0) for i in range(count)]


CHAIN_TAIL = 0x10


def chain_entry(data, pos):
    if pos + 4 + ENTRY.size > len(data):
        return None
    size = struct.unpack(">I", data[pos:pos + 4])[0]
    img = parse_entry(data, pos + 4, pos + 4)
    if size < ENTRY.size or not (0 < img["width"] <= MAX_SIDE and 0 < img["height"] <= MAX_SIDE):
        return None
    if img["ft"] & 0xF > 5 or not 1 <= img["levels"] <= 8:
        return None
    if img["pixels"][0] is None or img["pixels"][0] < pos + 4 + ENTRY.size:
        return None
    return size, img


def parse_full_chain(data):
    pos = 0
    imgs = []
    while pos < len(data) - CHAIN_TAIL:
        found = chain_entry(data, pos)
        if found is None:
            return None
        size, img = found
        imgs.append(img)
        pos += (size + 7) & ~3
    if not imgs or pos > len(data) + 3 or any(data[pos:]):
        return None
    return imgs


def parse_partial(data):
    if len(data) < PARTIAL.size:
        return None
    ft, zero, lod, w, h, trans = PARTIAL.unpack(data[:PARTIAL.size])
    t = ft & 0xF
    if t > 5 or zero != 0 or lod != 0 or (ft & ~(ALPHA | KEY | 0xF)) != 0:
        return None
    if not (0 < w <= MAX_SIDE and 0 < h <= MAX_PARTIAL_HEIGHT):
        return None
    if t == 0:
        pal_bytes = 16 * (4 if ft & ALPHA else 3)
    elif t == 1:
        pal_bytes = 256 * (4 if ft & ALPHA else 3)
    else:
        pal_bytes = 0
    if len(data) != PARTIAL.size + pal_bytes + row_bytes(t, ft, w) * h:
        return None
    return {"name": "unnamed", "width": w, "height": h, "ft": ft, "levels": 1, "lod": 0, "trans": trans,
            "pixels": [PARTIAL.size + pal_bytes] + [None] * 7,
            "palette": PARTIAL.size if pal_bytes else None}


def decode_terrain_tile(tile):
    if len(tile) != TERRAIN_TILE_BYTES:
        raise ImageError(f"terrain tile is 0x{len(tile):X} bytes, expected 0x{TERRAIN_TILE_BYTES:X}")
    pal = []
    for c in struct.unpack(">16H", tile[TERRAIN_PIX_BYTES:TERRAIN_TILE_BYTES]):
        r, g, b = (c >> 11) & 31, (c >> 6) & 31, (c >> 1) & 31
        pal.append(bytes([w5(r), w5(g), w5(b), 255 if c & 1 else 0]))
    out = bytearray()
    for y in range(TERRAIN_SIDE):
        base = y * 32
        swap = 4 if y & 1 else 0
        for x in range(32):
            b = tile[base + (x ^ swap)]
            out += pal[b >> 4] + pal[b & 0xF]
    return bytes(out)


def is_terrain_tex(rel):
    return rel == "data/level/tex" or rel == "level/tex"


def is_partial_image_path(rel):
    return rel.startswith(("data/fonts/", "fonts/", "data/backdrop/", "backdrop/")) or rel in ("dbg_data/dbg_font", "dbg_font")


NABOO_FILE = "koelsch_HMT"
NABOO_CODE = b"!YNGWIE!"
CRC_SEED = 0xFAC5FAC5


def crc_table():
    table = []
    for i in range(256):
        v = i
        for _ in range(8):
            v = (v >> 1) ^ 0xEDB88320 if v & 1 else v >> 1
        table.append(v)
    return table


CRC_TABLE = crc_table()


def rs_crc32(data):
    crc = CRC_SEED
    for b in data:
        crc = CRC_TABLE[(crc ^ b) & 0xFF] ^ (crc >> 8)
    return crc


def decrypt_ns_hmt(data, key):
    out = bytearray(len(data))
    for i, c in enumerate(data):
        out[i] = c ^ (key & 0xFF)
        key = (((key << 24) | (key >> 8)) + c) & 0xFFFFFFFF
    return bytes(out)


def naboo_hmt_valid(data):
    size = len(data)
    if size < 8:
        return False
    off = struct.unpack(">I", data[4:8])[0]
    if off > size - 2 or off & 3:
        return False
    count = struct.unpack(">H", data[off:off + 2])[0]
    if count > 40:
        return False
    for i in range(count):
        e = off + 4 + i * ENTRY.size
        if off + i * ENTRY.size >= size or e + 40 > size:
            return False
        pixel, name = struct.unpack(">I", data[e:e + 4])[0], struct.unpack(">I", data[e + 36:e + 40])[0]
        for v in (pixel, name):
            if v == 0 or v & 3 or v > size:
                return False
    return True


def write_bytes(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def manifest_add(counts, dst, path, kind, ft, w, h):
    rel = os.path.relpath(path, dst).replace(os.sep, "/")
    counts["manifest"][rel] = {"kind": kind, "ft": ft, "width": w, "height": h}


def convert_images(data, imgs, rel, dst, counts, key, written):
    outdir = os.path.join(dst, *rel.split("/"))
    for i, img in enumerate(imgs):
        stem = os.path.join(outdir, f"{i:02d}_{img['name']}")
        try:
            rgba = decode_image(data, img)
        except ImageError as e:
            counts["skipped"].append(f"{rel} #{i}: {e}")
            continue
        os.makedirs(outdir, exist_ok=True)
        out_path = stem + ".png"
        write_png(out_path, img["width"], img["height"], rgba)
        written.add(os.path.abspath(out_path))
        manifest_add(counts, dst, out_path, key, img["ft"], img["width"], img["height"])
        counts[key] += 1
        if img["ft"] & (LAYER_I4 | LAYER_I8):
            try:
                layer = decode_image(data, img, layer=True)
            except ImageError as e:
                counts["skipped"].append(f"{rel} #{i} layer: {e}")
                continue
            layer_path = stem + "_layer.png"
            write_png(layer_path, img["width"] >> img["lod"], img["height"] >> img["lod"], layer)
            written.add(os.path.abspath(layer_path))
            manifest_add(counts, dst, layer_path, "layer", 0, img["width"] >> img["lod"], img["height"] >> img["lod"])
            counts["layers"] += 1


def convert_terrain_tex(data, rel, dst, counts, written):
    if len(data) == 0 or len(data) % TERRAIN_TILE_BYTES != 0:
        counts["skipped"].append(f"{rel}: size 0x{len(data):X} is not a multiple of 0x{TERRAIN_TILE_BYTES:X}")
        return
    outdir = os.path.join(dst, *rel.split("/"))
    os.makedirs(outdir, exist_ok=True)
    for i in range(len(data) // TERRAIN_TILE_BYTES):
        tile = data[i * TERRAIN_TILE_BYTES:(i + 1) * TERRAIN_TILE_BYTES]
        out_path = os.path.join(outdir, f"{i:04d}.png")
        write_png(out_path, TERRAIN_SIDE, TERRAIN_SIDE, decode_terrain_tile(tile))
        written.add(os.path.abspath(out_path))
        manifest_add(counts, dst, out_path, "terrain_textures", 0x20, TERRAIN_SIDE, TERRAIN_SIDE)
        counts["terrain_textures"] += 1


def prune_stale(dst, written):
    root = os.path.abspath(dst)
    for dirpath, _dirnames, filenames in os.walk(root, topdown=False):
        for fn in filenames:
            p = os.path.abspath(os.path.join(dirpath, fn))
            if p not in written:
                os.remove(p)
        if dirpath != root and not os.listdir(dirpath):
            os.rmdir(dirpath)


COUNT_KEYS = ("hmt_textures", "full_images", "partial_images", "terrain_textures", "layers", "jfif")


def convert_tree(src, dst):
    counts = {k: 0 for k in COUNT_KEYS}
    counts["skipped"] = []
    counts["manifest"] = {}
    written = set()
    for dirpath, dirnames, filenames in os.walk(src):
        dirnames.sort()
        for fn in sorted(filenames):
            path = os.path.join(dirpath, fn)
            rel = os.path.relpath(path, src).replace(os.sep, "/")
            with open(path, "rb") as f:
                data = f.read()
            if fn == NABOO_FILE:
                data = decrypt_ns_hmt(data, rs_crc32(NABOO_CODE))
                if not naboo_hmt_valid(data):
                    counts["skipped"].append(f"{rel}: does not decrypt with the Naboo Starfighter code")
                    continue
            if fn.endswith("_HMT"):
                try:
                    imgs = parse_hmt(data)
                except ImageError as e:
                    counts["skipped"].append(f"{rel}: not a readable HMT ({e})")
                    continue
                convert_images(data, imgs, rel, dst, counts, "hmt_textures", written)
            elif is_terrain_tex(rel):
                convert_terrain_tex(data, rel, dst, counts, written)
            elif data.startswith(JFIF_MAGIC):
                out_path = os.path.join(dst, *rel.split("/")) + ".jpg"
                write_bytes(out_path, data)
                written.add(os.path.abspath(out_path))
                manifest_add(counts, dst, out_path, "jfif", 0, 0, 0)
                counts["jfif"] += 1
            else:
                imgs = parse_full_chain(data)
                if imgs:
                    convert_images(data, imgs, rel, dst, counts, "full_images", written)
                    continue
                partial = parse_partial(data)
                if partial is not None:
                    out_path = os.path.join(dst, *rel.split("/")) + ".png"
                    os.makedirs(os.path.dirname(out_path), exist_ok=True)
                    write_png(out_path, partial["width"], partial["height"], decode_image(data, partial))
                    written.add(os.path.abspath(out_path))
                    manifest_add(counts, dst, out_path, "partial_images", partial["ft"], partial["width"], partial["height"])
                    counts["partial_images"] += 1
                elif chain_entry(data, 0) is not None:
                    counts["skipped"].append(f"{rel}: starts like an image chain but does not parse")
                elif is_partial_image_path(rel):
                    counts["skipped"].append(f"{rel}: not a readable partial-header image")
    os.makedirs(dst, exist_ok=True)
    report_path = os.path.join(dst, "report.txt")
    lines = [f"{k}: {counts[k]}" for k in COUNT_KEYS]
    lines += ["skipped:"] + ["  " + s for s in counts["skipped"]]
    with open(report_path, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    written.add(os.path.abspath(report_path))
    manifest_path = os.path.join(dst, "manifest.json")
    with open(manifest_path, "w", newline="\n") as f:
        json.dump(counts["manifest"], f, indent=0, sort_keys=True)
        f.write("\n")
    written.add(os.path.abspath(manifest_path))
    prune_stale(dst, written)
    return counts


def main(argv):
    src = argv[1] if len(argv) > 1 else "assets/blob/files"
    dst = argv[2] if len(argv) > 2 else "assets/png"
    if not os.path.isdir(src):
        print(f"convert_images: {src} not found; run make first to unpack the blob", file=sys.stderr)
        return 1
    counts = convert_tree(src, dst)
    print(f"{counts['hmt_textures']} HMT textures, {counts['full_images']} images, "
          f"{counts['partial_images']} partial images, {counts['terrain_textures']} terrain textures, "
          f"{counts['layers']} layers, {counts['jfif']} JPEGs, "
          f"{len(counts['skipped'])} skipped; see {dst}/report.txt")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
