#!/usr/bin/env python3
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


def main(argv):
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
