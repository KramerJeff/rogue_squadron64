#!/usr/bin/env python3
"""Reference-decode the game's JFIF images and compare the JFIF harness output with them.

The reference is an independent baseline JPEG decoder written here from the JPEG specification (ITU T.81):
Huffman decoding, dequantisation, an exact (separable cosine) inverse DCT, nearest-neighbour chroma upsampling and
the JFIF YCbCr -> RGB equations. It handles only what the game's decoder accepts: baseline, 8-bit, 1 or 3
components, no restart markers. No third-party module is needed (PIL is not installed in the WSL image).

usage: jpeg_compare.py <inputs dir> <jfif_jobs.tsv> <harness out dir> <reference out dir>

For each harness run it prints the mean and maximum absolute difference per channel against the reference,
over the image area only (tile padding past the image edge is not compared), and a verdict:
  ok     within the tolerance for that configuration
  DIFF   outside it
  noout  the harness produced no image (see its log)
"""
import math
import os
import struct
import sys

ZIGZAG = [0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14,
          21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53,
          60, 61, 54, 47, 55, 62, 63]

# BASIS[k] = the 8x8 spatial pattern of natural-order coefficient k, so a block is the sum of coef * pattern over
# the (few) non-zero coefficients.
_C = [[(math.sqrt(0.5) if u == 0 else 1.0) * math.cos((2 * x + 1) * u * math.pi / 16) / 2 for u in range(8)]
      for x in range(8)]
BASIS = []
for _k in range(64):
    _v, _u = divmod(_k, 8)
    BASIS.append([_C[y][_v] * _C[x][_u] for y in range(8) for x in range(8)])


class Bits:
    def __init__(self, data, pos):
        self.d = data
        self.p = pos
        self.acc = 0
        self.n = 0

    def bit(self):
        if self.n == 0:
            b = self.d[self.p] if self.p < len(self.d) else 0
            if b == 0xFF:
                nxt = self.d[self.p + 1] if self.p + 1 < len(self.d) else 0
                if nxt == 0:
                    self.p += 2
                elif nxt == 0xD9:
                    b = 0  # past EOI: zeros, like the game's eoi latch
                else:
                    self.p += 2
            else:
                self.p += 1
            self.acc = b
            self.n = 8
        self.n -= 1
        return (self.acc >> self.n) & 1

    def bits(self, k):
        v = 0
        for _ in range(k):
            v = (v << 1) | self.bit()
        return v


def build_huff(counts, symbols):
    table = {}
    code = 0
    k = 0
    for length in range(1, 17):
        for _ in range(counts[length - 1]):
            table[(length, code)] = symbols[k]
            k += 1
            code += 1
        code <<= 1
    return table


def decode_sym(br, table):
    code = 0
    for length in range(1, 17):
        code = (code << 1) | br.bit()
        s = table.get((length, code))
        if s is not None:
            return s
    raise ValueError("bad Huffman code")


def extend(v, t):
    return v - (1 << t) + 1 if t and v < (1 << (t - 1)) else v


def decode(data):
    qt = {}
    ht = {}
    frame = None
    scan = None
    i = 2
    while True:
        if data[i] != 0xFF:
            raise ValueError("marker expected")
        m = data[i + 1]
        if m == 0xD8:
            i += 2
            continue
        seg_len = struct.unpack(">H", data[i + 2:i + 4])[0]
        seg = data[i + 4:i + 2 + seg_len]
        if m == 0xDB:
            j = 0
            while j < len(seg):
                tq = seg[j] & 15
                q = [0] * 64
                for k in range(64):
                    q[ZIGZAG[k]] = seg[j + 1 + k]
                qt[tq] = q
                j += 65
        elif m == 0xC4:
            j = 0
            while j < len(seg):
                tc, th = seg[j] >> 4, seg[j] & 15
                counts = list(seg[j + 1:j + 17])
                total = sum(counts)
                ht[(tc, th)] = build_huff(counts, list(seg[j + 17:j + 17 + total]))
                j += 17 + total
        elif m == 0xC0:
            h, w, n = struct.unpack(">HHB", seg[1:6])
            comps = []
            for k in range(n):
                cid, hv, tq = seg[6 + 3 * k], seg[7 + 3 * k], seg[8 + 3 * k]
                comps.append({"id": cid, "h": hv >> 4, "v": hv & 15, "tq": tq})
            frame = (w, h, comps)
        elif m == 0xDA:
            ns = seg[0]
            scan = [(seg[1 + 2 * k], seg[2 + 2 * k] >> 4, seg[2 + 2 * k] & 15) for k in range(ns)]
            i += 2 + seg_len
            break
        i += 2 + seg_len
    w, h, comps = frame
    hmax = max(c["h"] for c in comps)
    vmax = max(c["v"] for c in comps)
    mx = (w + 8 * hmax - 1) // (8 * hmax)
    my = (h + 8 * vmax - 1) // (8 * vmax)
    for c, (cid, td, ta) in zip(comps, scan):
        c["td"], c["ta"] = td, ta
        c["pw"] = mx * c["h"] * 8
        c["ph"] = my * c["v"] * 8
        c["plane"] = bytearray(c["pw"] * c["ph"])
        c["pred"] = 0
    br = Bits(data, i)
    for my_ in range(my):
        for mx_ in range(mx):
            for c in comps:
                q = qt[c["tq"]]
                for by in range(c["v"]):
                    for bx in range(c["h"]):
                        coef = [0] * 64
                        t = decode_sym(br, ht[(0, c["td"])])
                        c["pred"] += extend(br.bits(t), t)
                        coef[0] = c["pred"] * q[0]
                        k = 1
                        while k < 64:
                            rs = decode_sym(br, ht[(1, c["ta"])])
                            r, s = rs >> 4, rs & 15
                            if s == 0:
                                if r != 15:
                                    break
                                k += 16
                                continue
                            k += r
                            if k > 63:
                                break
                            coef[ZIGZAG[k]] = extend(br.bits(s), s) * q[ZIGZAG[k]]
                            k += 1
                        out = [0.0] * 64
                        for kk in range(64):
                            cv = coef[kk]
                            if cv:
                                b = BASIS[kk]
                                for p in range(64):
                                    out[p] += cv * b[p]
                        x0 = (mx_ * c["h"] + bx) * 8
                        y0 = (my_ * c["v"] + by) * 8
                        plane = c["plane"]
                        pw = c["pw"]
                        for yy in range(8):
                            row = (y0 + yy) * pw + x0
                            for xx in range(8):
                                v = int(round(out[yy * 8 + xx] + 128))
                                plane[row + xx] = 0 if v < 0 else 255 if v > 255 else v
    return w, h, hmax, vmax, comps


def to_outputs(w, h, hmax, vmax, comps):
    """Y plane (w*h) and nearest-neighbour RGB (w*h*3)."""
    y = comps[0]
    yplane = bytearray(w * h)
    for r in range(h):
        yplane[r * w:(r + 1) * w] = y["plane"][r * y["pw"]: r * y["pw"] + w]
    if len(comps) == 1:
        return yplane, None
    cb, cr = comps[1], comps[2]
    rgb = bytearray(w * h * 3)
    sh = hmax // cb["h"]
    sv = vmax // cb["v"]
    for r in range(h):
        for c in range(w):
            Y = yplane[r * w + c]
            ci = (r // sv) * cb["pw"] + c // sh
            B_ = cb["plane"][ci] - 128
            R_ = cr["plane"][ci] - 128
            vals = (Y + 1.402 * R_, Y - 0.344136 * B_ - 0.714136 * R_, Y + 1.772 * B_)
            for k, v in enumerate(vals):
                v = int(round(v))
                rgb[(r * w + c) * 3 + k] = 0 if v < 0 else 255 if v > 255 else v
    return yplane, rgb


def read_pnm(path):
    d = open(path, "rb").read()
    parts = d.split(b"\n", 3)
    kind = parts[0]
    w, h = map(int, parts[1].split())
    return kind, w, h, parts[3]


def write_pnm(path, kind, w, h, data):
    with open(path, "wb") as f:
        f.write(b"%s\n%d %d\n255\n" % (kind, w, h))
        f.write(bytes(data))


def main():
    inputs, jobs, outdir, refdir = sys.argv[1:5]
    os.makedirs(refdir, exist_ok=True)
    cache = {}
    totals = {}
    print("tag\tkind\tverdict\tmean_abs\tmax_abs\tpct_over_tol")
    for line in open(jobs):
        tag, rel, tw, th, flags, mode, sdw, sdh, kind = line.rstrip("\n").split("\t")
        flags = int(flags, 16)
        mode = int(mode)
        out = os.path.join(outdir, tag + ".pnm")
        if rel not in cache:
            data = open(os.path.join(inputs, "jfif", rel), "rb").read()
            w, h, hmax, vmax, comps = decode(data)
            yplane, rgb = to_outputs(w, h, hmax, vmax, comps)
            base = rel.replace("/", "__")[:-4]
            write_pnm(os.path.join(refdir, base + ".pgm"), b"P5", w, h, yplane)
            if rgb is not None:
                write_pnm(os.path.join(refdir, base + ".ppm"), b"P6", w, h, rgb)
            cache[rel] = (w, h, yplane, rgb)
        w, h, yplane, rgb = cache[rel]
        if not os.path.exists(out):
            print(f"{tag}\t{kind}\tnoout\t-\t-\t-")
            totals.setdefault((kind, "noout"), 0)
            totals[(kind, "noout")] += 1
            continue
        pk, ow, oh, got = read_pnm(out)
        if flags & 0x80:
            # scaled: the game samples source pixel (col * width / scaleDivW, row * height / scaleDivH)
            want = bytearray(ow * oh * 3)
            for r in range(oh):
                sy = (r * h) // oh
                for c in range(ow):
                    sx = (c * w) // ow
                    want[(r * ow + c) * 3:(r * ow + c) * 3 + 3] = rgb[(sy * w + sx) * 3:(sy * w + sx) * 3 + 3]
            chans, tol = 3, 40
        elif mode in (2, 3):
            want = rgb
            chans = 3
            tol = 3 if (flags & 0x18) == 8 else 40
            if mode == 2:
                tol += 8
        else:
            want = yplane
            chans = 1
            tol = 2 if mode == 5 else 17
        n = ow * oh * chans
        if len(got) < n or len(want) < n:
            print(f"{tag}\t{kind}\tsize\t-\t-\t-")
            continue
        if mode == 2:
            want = bytes((v >> 3) << 3 for v in want[:n])
        elif mode == 4:
            want = bytes(v & 0xF0 for v in want[:n])
        diffs = [abs(got[k] - want[k]) for k in range(n)]
        mean = sum(diffs) / n
        mx = max(diffs)
        over = 100.0 * sum(1 for d in diffs if d > tol) / n
        verdict = "ok" if over < 1.0 and mean <= max(1.0, tol / 2) else "DIFF"
        totals.setdefault((kind, verdict), 0)
        totals[(kind, verdict)] += 1
        print(f"{tag}\t{kind}\t{verdict}\t{mean:.2f}\t{mx}\t{over:.3f}")
    print("\nsummary:")
    for (kind, verdict), n in sorted(totals.items()):
        print(f"  {kind:6s} {verdict:6s} {n}")


if __name__ == "__main__":
    main()
