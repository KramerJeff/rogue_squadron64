#!/usr/bin/env python3
import hashlib
import json
import os
import struct
import sys
import zlib

ROM_SHA1 = "ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d"
BLOB_START = 0x144340
BLOB_END = 0x1000000
NUM_SEGMENTS = 2
SEGMENT_HEADERS_SIZE = 0x20 * NUM_SEGMENTS
LEVEL_ORDER = [9, 8, 7, 6, 5, 4, 3, 2, 1, 0]


def safe_name(raw):
    name = raw.split(b"\0", 1)[0].decode("latin-1")
    name = name.replace("/", "_").replace("\\", "_")
    if name in ("", ".", ".."):
        name = "_unnamed"
    return name


def find_level(stream, data):
    for level in LEVEL_ORDER:
        c = zlib.compressobj(level, zlib.DEFLATED, 15)
        if c.compress(data) + c.flush() == stream:
            return level
    return None


def parse_file(block, base_path, entry):
    off, dsize, csize, flags, unk0d, _dirsize, raw_name = entry
    path = base_path + "/" + safe_name(raw_name)
    item = {"kind": "file", "name_raw": raw_name.hex(), "path": path}
    if csize == 0xFFFFFFFF:
        data = bytes(block[off:off + dsize])
        if len(data) != dsize:
            raise ValueError(f"{path}: raw file runs past its block")
        item["storage"] = "raw"
        return item, data, None
    d = zlib.decompressobj()
    data = d.decompress(block[off:off + csize]) + d.flush()
    true_len = csize - len(d.unused_data)
    if csize - true_len != 10 or len(data) != dsize:
        raise ValueError(f"{path}: stream size {true_len} for compressed_size {csize}, data {len(data)} for {dsize}")
    stream = bytes(block[off:off + true_len])
    level = find_level(stream, data)
    item.update({"storage": "zlib", "level": level, "zz": None if level is not None else path + ".zz"})
    if level is not None:
        item["stream_sha1"] = hashlib.sha1(stream).hexdigest()
    return item, data, (stream if level is None else None)


def walk(block, entries, start, count, base_path, out, files, zz):
    i = start
    while i < start + count:
        entry = entries[i]
        off, dsize, csize, flags, unk0d, dirsize, raw_name = entry
        if flags == 0x80:
            n = dirsize // 32
            path = base_path + "/" + safe_name(raw_name)
            out.append({"kind": "dir", "name_raw": raw_name.hex(), "path": path, "count": n,
                        "decompressed_size": dsize, "compressed_size": csize})
            walk(block, entries, i + 1, n - 1, path, out, files, zz)
            i += n
            continue
        item, data, stream = parse_file(block, base_path, entry)
        item["sha1"] = hashlib.sha1(data).hexdigest()
        out.append(item)
        files[item["path"]] = data
        if stream is not None:
            zz[item["zz"]] = stream
        i += 1


def a8(x):
    return (x + 7) // 8 * 8


def add_directory_extras(out, files):
    for i, entry in enumerate(out):
        if entry["kind"] != "dir":
            continue
        kids = [k for k in out[i + 1:i + entry["count"]] if k["kind"] == "file"]
        entry["decompressed_extra"] = entry["decompressed_size"] - sum(a8(len(files[k["path"]])) for k in kids)


def parse_blob(blob):
    blob = memoryview(blob)
    layout = {"version": 1, "blob_size": len(blob), "segments": []}
    files = {}
    zz = {}
    for seg in range(NUM_SEGMENTS):
        hdr = bytes(blob[seg * 0x20:(seg + 1) * 0x20])
        raw_name = hdr[:16]
        unk10, unk14, unk18, data_offset = struct.unpack(">IIII", hdr[16:])
        start = SEGMENT_HEADERS_SIZE + data_offset
        block_size, block_flags, manifest_size = struct.unpack(">IHH", blob[start:start + 8])
        block = blob[start:start + block_size + manifest_size]
        manifest = bytes(blob[start + block_size:start + block_size + manifest_size])
        entries = [struct.unpack(">IIIBBH16s", manifest[i:i + 32]) for i in range(0, len(manifest), 32)]
        out = []
        walk(block, entries, 0, len(entries), safe_name(raw_name), out, files, zz)
        add_directory_extras(out, files)
        layout["segments"].append({"name_raw": raw_name.hex(), "unk10": unk10, "unk14": unk14, "unk18": unk18,
                                   "block_flags": block_flags, "entries": out})
    return layout, files, zz


def write_bytes(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def write_tree(outdir, layout, files, zz):
    for path, data in files.items():
        write_bytes(os.path.join(outdir, "files", *path.split("/")), data)
    for path, data in zz.items():
        write_bytes(os.path.join(outdir, "zz", *path.split("/")), data)
    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, "layout.json"), "w", newline="\n") as f:
        json.dump(layout, f, indent=1, sort_keys=True)
        f.write("\n")


def main(argv):
    if len(argv) != 3:
        print("usage: extract_assets.py <rom> <outdir>", file=sys.stderr)
        return 2
    with open(argv[1], "rb") as f:
        rom = f.read()
    if hashlib.sha1(rom).hexdigest() != ROM_SHA1:
        print("ROM sha1 mismatch: expected " + ROM_SHA1, file=sys.stderr)
        return 1
    layout, files, zz = parse_blob(rom[BLOB_START:BLOB_END])
    write_tree(argv[2], layout, files, zz)
    print(f"extracted {len(files)} files to {argv[2]}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
