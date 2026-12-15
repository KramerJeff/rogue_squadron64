#!/usr/bin/env python3
import hashlib
import json
import os
import struct
import sys
import zlib

SEGMENT_HEADERS_SIZE = 0x40
FILL = 0xFF
EDIT_LEVEL = 9


class PackError(Exception):
    pass


def a8(x):
    return (x + 7) // 8 * 8


def compress(data, level):
    c = zlib.compressobj(level, zlib.DEFLATED, 15)
    return c.compress(data) + c.flush()


def stored_bytes(entry, data, zz):
    unchanged = hashlib.sha1(data).hexdigest() == entry["sha1"]
    if entry["storage"] == "raw":
        return data, unchanged
    if unchanged and entry.get("zz"):
        if entry["zz"] not in zz:
            raise PackError("missing saved stream: " + entry["zz"])
        return zz[entry["zz"]], unchanged
    if unchanged and entry.get("level") is not None:
        stream = compress(data, entry["level"])
        if "stream_sha1" not in entry:
            raise PackError("layout.json predates stream checks; delete assets/blob and run make to extract again")
        if hashlib.sha1(stream).hexdigest() != entry["stream_sha1"]:
            raise PackError("zlib output differs from the ROM for " + entry["path"]
                            + "; delete assets/blob and run make to extract again")
        return stream, unchanged
    return compress(data, EDIT_LEVEL), unchanged


def build_block(seg, files, zz):
    entries = seg["entries"]
    body = bytearray(8)
    placed = [None] * len(entries)
    unchanged = [True] * len(entries)
    for i, entry in enumerate(entries):
        if entry["kind"] == "dir":
            continue
        if entry["path"] not in files:
            raise PackError("missing file: " + entry["path"])
        data = files[entry["path"]]
        stored, unchanged[i] = stored_bytes(entry, data, zz)
        body += bytes(a8(len(body)) - len(body))
        placed[i] = (len(body), len(stored), len(data))
        body += stored
    body += bytes(a8(len(body)) - len(body))
    manifest = bytearray()
    for i, entry in enumerate(entries):
        raw_name = bytes.fromhex(entry["name_raw"])
        if entry["kind"] == "dir":
            kids = [j for j in range(i + 1, i + entry["count"]) if entries[j]["kind"] == "file"]
            first = placed[kids[0]][0]
            if all(unchanged[j] for j in kids):
                ds, cs = entry["decompressed_size"], entry["compressed_size"]
            else:
                last = placed[kids[-1]]
                ds = sum(a8(placed[j][2]) for j in kids) + entry.get("decompressed_extra", 0)
                cs = a8(last[0] + last[1]) - first
            manifest += struct.pack(">IIIBBH16s", first, ds, cs, 0x80, 0, entry["count"] * 32, raw_name)
        elif entry["storage"] == "raw":
            off, n, _ = placed[i]
            manifest += struct.pack(">IIIBBH16s", off, n, 0xFFFFFFFF, 0, 0, 0, raw_name)
        else:
            off, n, dsize = placed[i]
            manifest += struct.pack(">IIIBBH16s", off, dsize, n + 10, 0, 1, 0, raw_name)
    struct.pack_into(">IHH", body, 0, len(body), seg["block_flags"], len(manifest))
    return bytes(body) + bytes(manifest)


def build_blob(layout, files, zz):
    headers = bytearray()
    blocks = bytearray()
    for seg in layout["segments"]:
        headers += bytes.fromhex(seg["name_raw"])
        headers += struct.pack(">IIII", seg["unk10"], seg["unk14"], seg["unk18"], len(blocks))
        blocks += build_block(seg, files, zz)
    blob = bytes(headers) + bytes(blocks)
    over = len(blob) - layout["blob_size"]
    if over > 0:
        raise PackError(f"blob is {over} bytes over its {layout['blob_size']} byte space")
    return blob + bytes([FILL]) * -over


def read_file(path):
    with open(path, "rb") as f:
        return f.read()


def read_tree(outdir):
    with open(os.path.join(outdir, "layout.json")) as f:
        layout = json.load(f)
    files = {}
    zz = {}
    for seg in layout["segments"]:
        for entry in seg["entries"]:
            if entry["kind"] != "file":
                continue
            path = os.path.join(outdir, "files", *entry["path"].split("/"))
            if not os.path.isfile(path):
                raise PackError("missing file: " + entry["path"])
            files[entry["path"]] = read_file(path)
            if entry.get("zz"):
                zzpath = os.path.join(outdir, "zz", *entry["zz"].split("/"))
                if os.path.isfile(zzpath):
                    zz[entry["zz"]] = read_file(zzpath)
    return layout, files, zz


def expected_paths(outdir):
    with open(os.path.join(outdir, "layout.json")) as f:
        layout = json.load(f)
    paths = []
    for seg in layout["segments"]:
        for entry in seg["entries"]:
            if entry["kind"] != "file":
                continue
            paths.append(outdir + "/files/" + entry["path"])
            if entry.get("zz"):
                paths.append(outdir + "/zz/" + entry["zz"])
    return paths


def main(argv):
    if len(argv) == 3 and argv[1] == "--deps":
        if os.path.isfile(os.path.join(argv[2], "layout.json")):
            print(" ".join(expected_paths(argv[2])))
        return 0
    if len(argv) != 3:
        print("usage: pack_assets.py <outdir> <out.bin>", file=sys.stderr)
        return 2
    try:
        blob = build_blob(*read_tree(argv[1]))
    except PackError as e:
        print("pack_assets: " + str(e), file=sys.stderr)
        return 1
    tmp = argv[2] + ".tmp"
    with open(tmp, "wb") as f:
        f.write(blob)
    os.replace(tmp, argv[2])
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
