#!/usr/bin/env python3
"""Package upscaled HD PNGs (hd_src/) into a mipmapped KTX2 (ASTC 4x4) ZIP_STORED pack.

Reads hd_src/ (and hd_src/manifest.json), generates full mipmap chains with alpha-border color
bleeding, compresses each level to ASTC 4x4 via astcenc (or uncompressed RGBA8 with --format rgba8),
wraps each texture in a KTX 2.0 container, and writes an uncompressed ZIP_STORED archive containing
manifest.json + <rel>.ktx2 entries for fast offset-based loading in the Android GLES3 port.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import zipfile

import numpy as np
from PIL import Image

KTX2_MAGIC = b"\xabKTX 20\xbb\r\n\x1a\n"
KTX2_HEADER_STRUCT = struct.Struct("<12s13I2Q")
KTX2_LEVEL_STRUCT = struct.Struct("<3Q")

VK_FORMAT_R8G8B8A8_UNORM = 37
VK_FORMAT_ASTC_4x4_UNORM_BLOCK = 157
GL_RGBA8 = 0x8058
GL_COMPRESSED_RGBA_ASTC_4x4_KHR = 0x93B0

ASTC_FILE_MAGIC = b"\x13\xab\xa1\x5c"
ASTC_FILE_HEADER_SIZE = 16


class PackBuildError(Exception):
    pass


def mip_count(w, h):
    return int(math.floor(math.log2(max(w, h)))) + 1


def mip_size(w, h, level):
    return max(1, w >> level), max(1, h >> level)


def astc_4x4_bytes(w, h):
    return ((w + 3) // 4) * ((h + 3) // 4) * 16


def _shift(a, dy, dx):
    out = np.zeros_like(a)
    h, w = a.shape[:2]
    ys, yd = (slice(0, h - dy), slice(dy, h)) if dy >= 0 else (slice(-dy, h), slice(0, h + dy))
    xs, xd = (slice(0, w - dx), slice(dx, w)) if dx >= 0 else (slice(-dx, w), slice(0, w + dx))
    out[yd, xd] = a[ys, xs]
    return out


def bleed_rgba(rgba, max_iter=16):
    """Bleed RGB from opaque/semitransparent pixels into fully transparent pixels."""
    a = rgba[..., 3]
    if (a > 0).all() or not (a > 0).any():
        return rgba
    rgb = rgba[..., :3].astype(np.float32)
    known = a > 0
    for _ in range(max_iter):
        if known.all():
            break
        k = known[..., None].astype(np.float32)
        acc = np.zeros_like(rgb)
        cnt = np.zeros(known.shape + (1,), np.float32)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if dy == 0 and dx == 0:
                    continue
                acc += _shift(rgb * k, dy, dx)
                cnt += _shift(k, dy, dx)
        fill = (~known) & (cnt[..., 0] > 0)
        rgb[fill] = acc[fill] / cnt[fill]
        known |= fill
    out = rgba.copy()
    out[..., :3] = np.clip(np.rint(rgb), 0, 255).astype(np.uint8)
    return out


def generate_mips(rgba):
    """Return list of (w, h, rgba_uint8_array) for mip levels 0 .. mip_count-1."""
    h0, w0 = rgba.shape[:2]
    levels = mip_count(w0, h0)
    out = [(w0, h0, bleed_rgba(rgba))]
    base_img = Image.fromarray(out[0][2], "RGBA")
    for lvl in range(1, levels):
        w, h = mip_size(w0, h0, lvl)
        mip_arr = np.asarray(base_img.resize((w, h), Image.LANCZOS), dtype=np.uint8)
        out.append((w, h, bleed_rgba(mip_arr, max_iter=8)))
    return out


def build_dfd_astc_4x4():
    """Khronos Basic DFD block for VK_FORMAT_ASTC_4x4_UNORM_BLOCK (44 bytes)."""
    total_size = 48  # 4-byte totalSize + 44-byte basic block
    # Basic header: vendorId=0, descType=0, version=2, descBlockSize=44
    # colorModel=162 (ASTC), primaries=1 (BT709), transfer=2 (LINEAR), flags=0
    # texelBlockDims = (3, 3, 0, 0) -> 4x4x1
    # bytesPlane[0..7] = (16, 0, 0, 0, 0, 0, 0, 0)
    # 1 sample: bitOffset=0, bitLength=127, channelType=0 (RGBA), samplePos=(0,0,0,0), lower=0, upper=0xFFFFFFFF
    return struct.pack(
        "<IIHHBBBBBBBB8BHHBBBBIIII",
        total_size,
        0,                  # vendorId (low17) | descriptorType (high15)
        2,                  # versionNumber
        44,                 # descriptorBlockSize
        162, 1, 2, 0,       # model=ASTC, primaries=BT709, transfer=LINEAR, flags=0
        3, 3, 0, 0,         # texelBlockDimension 4x4x1 (stored as dim-1)
        16, 0, 0, 0, 0, 0, 0, 0,  # bytesPlane
        0,                  # bitOffset
        127,                # bitLength (128 bits - 1)
        0,                  # channelType (0 = RGBA)
        0, 0, 0, 0,         # samplePosition
        0,                  # sampleLower
        0xFFFFFFFF,         # sampleUpper
        0,                  # pad? wait - check exact size!
    ) if False else _pack_dfd_astc_4x4()


def _pack_dfd_astc_4x4():
    # Total DFD = uint32 totalSize (4) + basic block header (24) + 1 sample (16) = 44 bytes
    total_size = 44
    basic = struct.pack(
        "<IHHBBBBBBBB8B",
        0,                  # vendorId=0, descriptorType=0
        2,                  # versionNumber=2
        40,                 # descriptorBlockSize = 24 + 16
        162, 1, 2, 0,       # ASTC, BT709, LINEAR, flags=0
        3, 3, 0, 0,         # 4x4x1
        16, 0, 0, 0, 0, 0, 0, 0,
    )
    sample = struct.pack("<HBBBBBBII", 0, 127, 0, 0, 0, 0, 0, 0, 0xFFFFFFFF)
    return struct.pack("<I", total_size) + basic + sample


def _pack_dfd_rgba8():
    # Total DFD = 4 + 24 + 4*16 = 92 bytes
    total_size = 92
    basic = struct.pack(
        "<IHHBBBBBBBB8B",
        0,
        2,
        88,                 # 24 + 4*16
        1, 1, 2, 0,         # RGBSDA, BT709, LINEAR, flags=0
        0, 0, 0, 0,         # 1x1x1
        4, 0, 0, 0, 0, 0, 0, 0,
    )
    samples = bytearray()
    for ch_id, bit_off in ((0, 0), (1, 8), (2, 16), (15, 24)):
        samples += struct.pack("<HBBBBBBII", bit_off, 7, ch_id, 0, 0, 0, 0, 0, 255)
    return struct.pack("<I", total_size) + basic + bytes(samples)


def pack_ktx2(w, h, vk_format, level_blobs):
    """Assemble a KTX 2.0 file from mip blobs ordered [level 0 .. level N-1]."""
    n_levels = len(level_blobs)
    if n_levels == 0:
        raise PackBuildError("KTX2 requires at least 1 mip level")
    dfd = _pack_dfd_astc_4x4() if vk_format == VK_FORMAT_ASTC_4x4_UNORM_BLOCK else _pack_dfd_rgba8()
    dfd_off = KTX2_HEADER_STRUCT.size + n_levels * KTX2_LEVEL_STRUCT.size
    cursor = dfd_off + len(dfd)

    # KTX2 stores mip levels smallest-to-largest in the file body, 16-byte aligned.
    level_entries = [None] * n_levels
    body = bytearray()
    for lvl in range(n_levels - 1, -1, -1):
        pad = (-cursor) & 15
        if pad:
            body += bytes(pad)
            cursor += pad
        blob = level_blobs[lvl]
        level_entries[lvl] = (cursor, len(blob), len(blob))
        body += blob
        cursor += len(blob)

    header = KTX2_HEADER_STRUCT.pack(
        KTX2_MAGIC,
        vk_format,
        1,              # typeSize
        w,
        h,
        0,              # pixelDepth
        0,              # layerCount
        1,              # faceCount
        n_levels,
        0,              # supercompressionScheme
        dfd_off,
        len(dfd),
        0, 0,           # kvdByteOffset, kvdByteLength
        0, 0,           # sgdByteOffset, sgdByteLength
    )
    idx_bytes = b"".join(KTX2_LEVEL_STRUCT.pack(*e) for e in level_entries)
    return header + idx_bytes + dfd + bytes(body)


def verify_ktx2(data):
    """Validate a KTX2 buffer and return (vk_format, w, h, levels_info)."""
    if len(data) < KTX2_HEADER_STRUCT.size:
        raise PackBuildError("KTX2 truncated header")
    fields = KTX2_HEADER_STRUCT.unpack_from(data, 0)
    magic, vk_format, _ts, w, h, depth, layers, faces, n_levels, supercomp = fields[:10]
    if magic != KTX2_MAGIC:
        raise PackBuildError("bad KTX2 magic")
    if depth != 0 or layers != 0 or faces != 1 or supercomp != 0:
        raise PackBuildError("unsupported KTX2 dimensions/supercompression")
    if n_levels < 1 or len(data) < KTX2_HEADER_STRUCT.size + n_levels * KTX2_LEVEL_STRUCT.size:
        raise PackBuildError("KTX2 truncated level index")
    levels = []
    for lvl in range(n_levels):
        off, blen, ulen = KTX2_LEVEL_STRUCT.unpack_from(data, KTX2_HEADER_STRUCT.size + lvl * KTX2_LEVEL_STRUCT.size)
        if off + blen > len(data) or blen != ulen:
            raise PackBuildError(f"KTX2 level {lvl} out of bounds")
        mw, mh = mip_size(w, h, lvl)
        expected = astc_4x4_bytes(mw, mh) if vk_format == VK_FORMAT_ASTC_4x4_UNORM_BLOCK else mw * mh * 4
        if blen != expected:
            raise PackBuildError(f"KTX2 level {lvl} ({mw}x{mh}) size {blen} != expected {expected}")
        levels.append((mw, mh, off, blen))
    return vk_format, w, h, levels


def find_astcenc(explicit=None):
    if explicit:
        return explicit
    for cand in (os.path.expanduser("~/bin/astcenc"), shutil.which("astcenc")):
        if cand and os.path.isfile(cand):
            return cand
    return None


def compress_astc_4x4_level(rgba, astcenc_bin, quality, tmp_dir, tag):
    h, w = rgba.shape[:2]
    in_png = os.path.join(tmp_dir, f"{tag}.png")
    out_astc = os.path.join(tmp_dir, f"{tag}.astc")
    Image.fromarray(rgba, "RGBA").save(in_png, compress_level=1)
    cmd = [astcenc_bin, "-cl", in_png, out_astc, "4x4", f"-{quality}", "-silent"]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise PackBuildError(f"astcenc failed: {r.stderr or r.stdout}")
    with open(out_astc, "rb") as f:
        raw = f.read()
    os.remove(in_png)
    os.remove(out_astc)
    if len(raw) < ASTC_FILE_HEADER_SIZE or raw[:4] != ASTC_FILE_MAGIC:
        raise PackBuildError("invalid .astc output header")
    blocks = raw[ASTC_FILE_HEADER_SIZE:]
    expected = astc_4x4_bytes(w, h)
    if len(blocks) != expected:
        raise PackBuildError(f"ASTC block size {len(blocks)} != expected {expected} for {w}x{h}")
    return blocks


def encode_ktx2_from_rgba(rgba, fmt, astcenc_bin=None, quality="medium"):
    h0, w0 = rgba.shape[:2]
    mips = generate_mips(rgba)
    if fmt == "rgba8":
        blobs = [m[2].tobytes() for m in mips]
        return pack_ktx2(w0, h0, VK_FORMAT_R8G8B8A8_UNORM, blobs), len(blobs)
    if fmt == "astc4x4":
        if not astcenc_bin:
            raise PackBuildError("astcenc binary not found; install astcenc or use --format rgba8")
        with tempfile.TemporaryDirectory() as td:
            blobs = [compress_astc_4x4_level(m[2], astcenc_bin, quality, td, f"m{i}") for i, m in enumerate(mips)]
        return pack_ktx2(w0, h0, VK_FORMAT_ASTC_4x4_UNORM_BLOCK, blobs), len(blobs)
    raise PackBuildError(f"unknown format {fmt}")


def collect_hd_sources(src_dir):
    mpath = os.path.join(src_dir, "manifest.json")
    manifest = {}
    if os.path.isfile(mpath):
        with open(mpath) as f:
            manifest = json.load(f)
    items = []
    for dirpath, dirnames, filenames in os.walk(src_dir):
        dirnames.sort()
        for fn in sorted(filenames):
            if not fn.endswith(".png"):
                continue
            rel = os.path.relpath(os.path.join(dirpath, fn), src_dir).replace(os.sep, "/")
            items.append((rel, manifest.get(rel, {})))
    return items


def ktx2_rel(png_rel):
    return png_rel[:-4] + ".ktx2"


def asset_key(png_rel):
    return png_rel[:-4]


def cache_key(src_bytes, fmt, quality):
    h = hashlib.sha1(src_bytes)
    h.update(f"|{fmt}|{quality if fmt == 'astc4x4' else '-'}|v1".encode())
    return h.hexdigest()


def build_pack(src_dir, out_zip, fmt="astc4x4", quality="medium", astcenc_bin=None,
               cache_dir=None, workers=None, only=None):
    if not os.path.isdir(src_dir):
        raise PackBuildError(f"source directory not found: {src_dir}")
    if fmt == "astc4x4":
        astcenc_bin = find_astcenc(astcenc_bin)
        if not astcenc_bin:
            raise PackBuildError("astcenc binary not found; pass --astcenc or use --format rgba8")
    items = collect_hd_sources(src_dir)
    if only:
        items = [(r, m) for r, m in items if any(o in r for o in only)]
    if not items:
        raise PackBuildError(f"no PNG files found in {src_dir}")

    if cache_dir:
        os.makedirs(cache_dir, exist_ok=True)

    def process_one(item):
        rel, meta = item
        png_path = os.path.join(src_dir, *rel.split("/"))
        with open(png_path, "rb") as f:
            src_bytes = f.read()
        ck = cache_key(src_bytes, fmt, quality)
        cpath = os.path.join(cache_dir, ck + ".ktx2") if cache_dir else None
        if cpath and os.path.isfile(cpath):
            with open(cpath, "rb") as f:
                ktx = f.read()
            _vk, w, h, levels = verify_ktx2(ktx)
            n_levels = len(levels)
        else:
            with Image.open(png_path) as im:
                rgba = np.asarray(im.convert("RGBA"), dtype=np.uint8)
            h, w = rgba.shape[:2]
            ktx, n_levels = encode_ktx2_from_rgba(rgba, fmt, astcenc_bin, quality)
            if cpath:
                tmp_c = cpath + f".tmp.{os.getpid()}.{threading.get_ident()}"
                with open(tmp_c, "wb") as f:
                    f.write(ktx)
                os.replace(tmp_c, cpath)
        src_size = meta.get("src_size") or [w, h]
        entry = {
            "ktx2": ktx2_rel(rel),
            "n64_width": int(src_size[0]),
            "n64_height": int(src_size[1]),
            "gpu_width": int(w),
            "gpu_height": int(h),
            "scale": int(meta.get("scale", max(1, w // max(1, src_size[0])))),
            "levels": int(n_levels),
            "category": meta.get("category", "unknown"),
            "mode_s": meta.get("mode_s", "clamp"),
            "mode_t": meta.get("mode_t", "clamp"),
        }
        return rel, ktx, entry

    n_workers = workers or min(os.cpu_count() or 4, 8)
    entries = {}
    os.makedirs(os.path.dirname(os.path.abspath(out_zip)), exist_ok=True)
    tmp_zip = out_zip + ".tmp"
    done_count = 0
    with zipfile.ZipFile(tmp_zip, "w", compression=zipfile.ZIP_STORED) as zf:
        with ThreadPoolExecutor(max_workers=n_workers) as pool:
            for rel, ktx, entry in pool.map(process_one, items):
                zf.writestr(entry["ktx2"], ktx)
                entries[asset_key(rel)] = entry
                done_count += 1
                if done_count % 200 == 0:
                    print(f"[{done_count}/{len(items)}] packed", flush=True)
        pack_meta = {
            "version": 1,
            "format": fmt,
            "gl_internalformat": GL_COMPRESSED_RGBA_ASTC_4x4_KHR if fmt == "astc4x4" else GL_RGBA8,
            "vk_format": VK_FORMAT_ASTC_4x4_UNORM_BLOCK if fmt == "astc4x4" else VK_FORMAT_R8G8B8A8_UNORM,
            "count": len(entries),
            "entries": entries,
        }
        zf.writestr("manifest.json", json.dumps(pack_meta, indent=0, sort_keys=True) + "\n")
    os.replace(tmp_zip, out_zip)
    return pack_meta


def verify_pack(pack_zip):
    problems = []
    with zipfile.ZipFile(pack_zip, "r") as zf:
        for info in zf.infolist():
            if info.compress_type != zipfile.ZIP_STORED:
                problems.append(f"{info.filename}: compressed (expected ZIP_STORED)")
        names = set(zf.namelist())
        manifest_name = "manifest.json" if "manifest.json" in names else ("pack.json" if "pack.json" in names else None)
        if manifest_name is None:
            return ["missing manifest.json"]
        meta = json.loads(zf.read(manifest_name).decode("utf-8"))
        expected_vk = meta.get("vk_format")
        for key, entry in meta.get("entries", {}).items():
            kpath = entry["ktx2"]
            try:
                data = zf.read(kpath)
                vk, w, h, levels = verify_ktx2(data)
                if vk != expected_vk:
                    problems.append(f"{kpath}: vk_format {vk} != {expected_vk}")
                if (w, h) != (entry["gpu_width"], entry["gpu_height"]):
                    problems.append(f"{kpath}: size {w}x{h} != manifest {entry['gpu_width']}x{entry['gpu_height']}")
                if len(levels) != entry["levels"]:
                    problems.append(f"{kpath}: levels {len(levels)} != manifest {entry['levels']}")
            except (KeyError, PackBuildError) as e:
                problems.append(f"{key}: {e}")
    return problems


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", default="hd_src", help="input HD PNG directory (default: hd_src)")
    ap.add_argument("--out", default="build/rogue_hd_astc.zip", help="output ZIP_STORED pack path")
    ap.add_argument("--format", choices=("astc4x4", "rgba8"), default="astc4x4", help="texture pixel format")
    ap.add_argument("--quality", choices=("fastest", "fast", "medium", "thorough"), default="medium",
                    help="astcenc quality preset (default: medium)")
    ap.add_argument("--astcenc", help="path to astcenc binary")
    ap.add_argument("--cache", default="build/ktx2_cache", help="directory to cache compiled .ktx2 files")
    ap.add_argument("--workers", type=int, help="parallel compression workers")
    ap.add_argument("--only", action="append", help="only pack files matching substring (repeatable)")
    ap.add_argument("--verify", action="store_true", help="verify an existing --out pack archive and exit")
    args = ap.parse_args(argv[1:])

    try:
        if args.verify:
            problems = verify_pack(args.out)
            for p in problems[:25]:
                print(p, file=sys.stderr)
            print(f"{len(problems)} problem(s)")
            return 1 if problems else 0
        meta = build_pack(args.src, args.out, fmt=args.format, quality=args.quality,
                          astcenc_bin=args.astcenc, cache_dir=args.cache,
                          workers=args.workers, only=args.only)
    except PackBuildError as e:
        print(f"build_hd_pack: {e}", file=sys.stderr)
        return 1
    size_mb = os.path.getsize(args.out) / (1024.0 * 1024.0)
    print(f"packed {meta['count']} textures ({args.format}) to {args.out} ({size_mb:.2f} MiB)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
