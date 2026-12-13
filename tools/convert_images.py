#!/usr/bin/env python3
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
SAFE = set(b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-")
JFIF_MAGIC = b"\xff\xd8\xff\xe0"
MAX_SIDE = 1024


def safe_name(raw):
    raw = raw.split(b"\0", 1)[0]
    name = "".join(chr(c) if c in SAFE else "_" for c in raw)
    return name or "unnamed"


def read_name(data, off):
    if off <= 0 or off >= len(data):
        return "unnamed"
    return safe_name(data[off:off + 32])


def parse_entry(data, pos, base):
    fields = ENTRY.unpack(take(data, pos, ENTRY.size, "texture entry"))
    offs, pal, name, w, h, levels, lod, ft, trans = list(fields[:8]), *fields[8:]
    return {"name": read_name(data, base + name if base or name else 0), "width": w, "height": h, "ft": ft,
            "levels": levels, "lod": lod, "trans": trans, "pixels": [base + o for o in offs],
            "palette": base + pal if pal else 0}


def parse_hmt(data):
    _materials, _pad, toff = struct.unpack(">HHI", take(data, 0, 8, "HMT header"))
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
    if img["pixels"][0] < pos + 4 + ENTRY.size:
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


def convert_images(data, imgs, rel, dst, counts, key):
    outdir = os.path.join(dst, *rel.split("/"))
    for i, img in enumerate(imgs):
        stem = os.path.join(outdir, f"{i:02d}_{img['name']}")
        try:
            rgba = decode_image(data, img)
            layer = decode_image(data, img, layer=True) if img["ft"] & (LAYER_I4 | LAYER_I8) else None
        except ImageError as e:
            counts["skipped"].append(f"{rel} #{i}: {e}")
            continue
        os.makedirs(outdir, exist_ok=True)
        write_png(stem + ".png", img["width"], img["height"], rgba)
        counts[key] += 1
        if layer is not None:
            write_png(stem + "_layer.png", img["width"] >> img["lod"], img["height"] >> img["lod"], layer)
            counts["layers"] += 1


def convert_tree(src, dst):
    counts = {"hmt_textures": 0, "full_images": 0, "layers": 0, "jfif": 0, "skipped": []}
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
                convert_images(data, imgs, rel, dst, counts, "hmt_textures")
            elif data.startswith(JFIF_MAGIC):
                write_bytes(os.path.join(dst, *rel.split("/")) + ".jpg", data)
                counts["jfif"] += 1
            else:
                imgs = parse_full_chain(data)
                if imgs:
                    convert_images(data, imgs, rel, dst, counts, "full_images")
                elif chain_entry(data, 0) is not None:
                    counts["skipped"].append(f"{rel}: starts like an image chain but does not parse")
    os.makedirs(dst, exist_ok=True)
    lines = [f"{k}: {counts[k]}" for k in ("hmt_textures", "full_images", "layers", "jfif")]
    lines += ["skipped:"] + ["  " + s for s in counts["skipped"]]
    with open(os.path.join(dst, "report.txt"), "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    return counts


def main(argv):
    src = argv[1] if len(argv) > 1 else "assets/blob/files"
    dst = argv[2] if len(argv) > 2 else "assets/png"
    if not os.path.isdir(src):
        print(f"convert_images: {src} not found; run make first to unpack the blob", file=sys.stderr)
        return 1
    counts = convert_tree(src, dst)
    print(f"{counts['hmt_textures']} HMT textures, {counts['full_images']} images, {counts['layers']} layers, "
          f"{counts['jfif']} JPEGs, {len(counts['skipped'])} skipped; see {dst}/report.txt")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
