import importlib.util
import json
import os
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

TOOLS = pathlib.Path(__file__).resolve().parent
REPO = TOOLS.parent


def load(name):
    spec = importlib.util.spec_from_file_location(name, TOOLS / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


ea = load("extract_assets")

HELLO = b"hello" * 50
DBG_BYTES = b"debug!!"
CFG_BYTES = b"cfgdata1"
BLOB_SIZE = 0x400
ROM = REPO / "rogue_squadron.z64"


def a8(x):
    return (x + 7) // 8 * 8


def name16(s):
    return s.encode().ljust(16, b"\0")


def odd_stream():
    c = zlib.compressobj(9, zlib.DEFLATED, 9)
    s = c.compress(HELLO) + c.flush()
    for level in range(10):
        c2 = zlib.compressobj(level, zlib.DEFLATED, 15)
        assert c2.compress(HELLO) + c2.flush() != s
    return s


def level9(data):
    c = zlib.compressobj(9, zlib.DEFLATED, 15)
    return c.compress(data) + c.flush()


def block(flags, items, dir_extra=0):
    body = bytearray()
    placed = []
    pos = 8
    for kind, name, payload, dsize in items:
        if kind == "dir":
            placed.append(None)
            continue
        pos = a8(pos)
        body += bytes(pos - 8 - len(body))
        body += payload
        placed.append((pos, len(payload)))
        pos += len(payload)
    manifest_off = a8(pos)
    body += bytes(manifest_off - 8 - len(body))
    man = bytearray()
    for i, (kind, name, payload, dsize) in enumerate(items):
        if kind == "dir":
            count = payload
            kids = [j for j in range(i + 1, i + count) if items[j][0] != "dir"]
            first = placed[kids[0]][0]
            last_end = placed[kids[-1]][0] + placed[kids[-1]][1]
            ds = sum(a8(items[j][3]) for j in kids) + dir_extra
            man += struct.pack(">IIIBBH16s", first, ds, a8(last_end) - first, 0x80, 0, count * 32, name16(name))
        elif kind == "zlib":
            off, n = placed[i]
            man += struct.pack(">IIIBBH16s", off, dsize, n + 10, 0, 1, 0, name16(name))
        else:
            off, n = placed[i]
            man += struct.pack(">IIIBBH16s", off, n, 0xFFFFFFFF, 0, 0, 0, name16(name))
    return struct.pack(">IHH", manifest_off, flags, len(man)) + bytes(body) + bytes(man)


def make_blob(a_stream=None, b_bytes=b"xyz", dbg_zlib=False, dir_extra=0):
    a_stream = a_stream if a_stream is not None else level9(HELLO)
    seg0 = block(0x8000, [
        ("dir", "dir1", 3, 0),
        ("zlib", "a_HOB", a_stream, len(HELLO)),
        ("raw", "b_TXT", b_bytes, len(b_bytes)),
        ("raw", "c_CFG", CFG_BYTES, len(CFG_BYTES)),
    ], dir_extra)
    if dbg_zlib:
        seg1 = block(0, [("zlib", "f", level9(DBG_BYTES), len(DBG_BYTES))])
    else:
        seg1 = block(0, [("raw", "f", DBG_BYTES, len(DBG_BYTES))])
    hdr = name16("data") + struct.pack(">IIII", 0, 0, 0, 0)
    hdr += name16("dbg_data") + struct.pack(">IIII", 0, 0, 0, len(seg0))
    blob = hdr + seg0 + seg1
    return blob + b"\xff" * (BLOB_SIZE - len(blob))


def run_cli(args):
    return subprocess.run([sys.executable] + args, cwd=REPO, capture_output=True, text=True)


class ExtractTest(unittest.TestCase):
    def test_parse_paths_and_bytes(self):
        layout, files, zz = ea.parse_blob(make_blob())
        self.assertEqual(files["data/dir1/a_HOB"], HELLO)
        self.assertEqual(files["data/dir1/b_TXT"], b"xyz")
        self.assertEqual(files["data/c_CFG"], CFG_BYTES)
        self.assertEqual(files["dbg_data/f"], DBG_BYTES)
        self.assertEqual([e["kind"] for e in layout["segments"][0]["entries"]], ["dir", "file", "file", "file"])
        self.assertEqual(layout["blob_size"], BLOB_SIZE)

    def test_level_found_for_reproducible_stream(self):
        layout, _, zz = ea.parse_blob(make_blob())
        a = layout["segments"][0]["entries"][1]
        self.assertEqual((a["storage"], a["level"], a["zz"]), ("zlib", 9, None))
        self.assertEqual(zz, {})

    def test_unreproducible_stream_is_saved(self):
        layout, files, zz = ea.parse_blob(make_blob(a_stream=odd_stream()))
        a = layout["segments"][0]["entries"][1]
        self.assertIsNone(a["level"])
        self.assertEqual(zz[a["zz"]], odd_stream())
        self.assertEqual(files["data/dir1/a_HOB"], HELLO)

    def test_write_tree(self):
        layout, files, zz = ea.parse_blob(make_blob(a_stream=odd_stream()))
        with tempfile.TemporaryDirectory() as d:
            ea.write_tree(d, layout, files, zz)
            self.assertEqual(json.loads(pathlib.Path(d, "layout.json").read_text()), layout)
            self.assertEqual(pathlib.Path(d, "files", "data", "dir1", "a_HOB").read_bytes(), HELLO)
            zzpath = layout["segments"][0]["entries"][1]["zz"]
            self.assertEqual(pathlib.Path(d, "zz", zzpath).read_bytes(), odd_stream())

    def test_stream_last_in_block(self):
        _, files, _ = ea.parse_blob(make_blob(dbg_zlib=True))
        self.assertEqual(files["dbg_data/f"], DBG_BYTES)

    def test_wrong_rom_refused(self):
        with tempfile.TemporaryDirectory() as d:
            rom = os.path.join(d, "bad.z64")
            pathlib.Path(rom).write_bytes(bytes(0x1000))
            r = run_cli(["tools/extract_assets.py", rom, os.path.join(d, "out")])
            self.assertEqual(r.returncode, 1)
            self.assertIn("ROM sha1 mismatch", r.stderr)
            self.assertFalse(os.path.exists(os.path.join(d, "out")))


class PackTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        global pa
        pa = load("pack_assets")

    def test_round_trip_synthetic(self):
        blob = make_blob(a_stream=odd_stream())
        self.assertEqual(pa.build_blob(*ea.parse_blob(blob)), blob)

    def test_round_trip_reproducible_stream(self):
        blob = make_blob()
        self.assertEqual(pa.build_blob(*ea.parse_blob(blob)), blob)

    def test_edit_grows_file_and_shifts_rest(self):
        layout, files, zz = ea.parse_blob(make_blob())
        files["data/dir1/b_TXT"] = b"xyz" * 40
        _, files2, _ = ea.parse_blob(pa.build_blob(layout, files, zz))
        self.assertEqual(files2, files)

    def test_edit_matches_hand_built_layout(self):
        layout, files, zz = ea.parse_blob(make_blob())
        files["data/dir1/b_TXT"] = b"xyz" * 40
        self.assertEqual(pa.build_blob(layout, files, zz), make_blob(b_bytes=b"xyz" * 40))

    def test_edited_saved_stream_is_recompressed(self):
        layout, files, zz = ea.parse_blob(make_blob(a_stream=odd_stream()))
        files["data/dir1/a_HOB"] = b"changed" * 30
        _, files2, _ = ea.parse_blob(pa.build_blob(layout, files, zz))
        self.assertEqual(files2["data/dir1/a_HOB"], b"changed" * 30)

    def test_changed_zlib_output_refused(self):
        layout, files, zz = ea.parse_blob(make_blob())
        a = layout["segments"][0]["entries"][1]
        self.assertNotEqual(pa.compress(HELLO, 1), level9(HELLO))
        a["level"] = 1
        with self.assertRaisesRegex(pa.PackError, "zlib output differs"):
            pa.build_blob(layout, files, zz)

    def test_directory_extra_size_kept_after_edit(self):
        layout, files, zz = ea.parse_blob(make_blob(dir_extra=16))
        files["data/dir1/b_TXT"] = b"xyz" * 40
        self.assertEqual(pa.build_blob(layout, files, zz), make_blob(b_bytes=b"xyz" * 40, dir_extra=16))

    def test_overflow_refused(self):
        layout, files, zz = ea.parse_blob(make_blob())
        files["data/c_CFG"] = bytes(0x1000)
        with self.assertRaisesRegex(pa.PackError, "bytes over"):
            pa.build_blob(layout, files, zz)

    def test_round_trip_stream_last_in_block(self):
        blob = make_blob(dbg_zlib=True)
        self.assertEqual(pa.build_blob(*ea.parse_blob(blob)), blob)

    @unittest.skipUnless(ROM.exists(), "rogue_squadron.z64 not present")
    def test_real_rom_round_trip(self):
        blob = ROM.read_bytes()[ea.BLOB_START:ea.BLOB_END]
        layout, files, zz = ea.parse_blob(blob)
        self.assertEqual(len(files), 804)
        self.assertEqual(pa.build_blob(layout, files, zz), blob)

    def test_tree_round_trip(self):
        blob = make_blob(a_stream=odd_stream())
        with tempfile.TemporaryDirectory() as d:
            ea.write_tree(d, *ea.parse_blob(blob))
            out = os.path.join(d, "blob.bin")
            r = run_cli(["tools/pack_assets.py", d, out])
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertEqual(pathlib.Path(out).read_bytes(), blob)

    def test_missing_file_refused(self):
        with tempfile.TemporaryDirectory() as d:
            ea.write_tree(d, *ea.parse_blob(make_blob()))
            os.remove(os.path.join(d, "files", "data", "c_CFG"))
            out = os.path.join(d, "blob.bin")
            r = run_cli(["tools/pack_assets.py", d, out])
            self.assertEqual(r.returncode, 1)
            self.assertIn("missing file: data/c_CFG", r.stderr)
            self.assertNotIn("Traceback", r.stderr)
            self.assertFalse(os.path.exists(out))

    def test_missing_zz_refused_without_traceback(self):
        blob = make_blob(a_stream=odd_stream())
        with tempfile.TemporaryDirectory() as d:
            ea.write_tree(d, *ea.parse_blob(blob))
            os.remove(os.path.join(d, "zz", "data", "dir1", "a_HOB.zz"))
            out = os.path.join(d, "blob.bin")
            r = run_cli(["tools/pack_assets.py", d, out])
            self.assertEqual(r.returncode, 1)
            self.assertIn("missing saved stream: data/dir1/a_HOB.zz", r.stderr)
            self.assertNotIn("Traceback", r.stderr)
            self.assertFalse(os.path.exists(out))

    def test_missing_zz_allowed_when_file_edited(self):
        blob = make_blob(a_stream=odd_stream())
        with tempfile.TemporaryDirectory() as d:
            ea.write_tree(d, *ea.parse_blob(blob))
            os.remove(os.path.join(d, "zz", "data", "dir1", "a_HOB.zz"))
            pathlib.Path(d, "files", "data", "dir1", "a_HOB").write_bytes(b"edited!" * 20)
            out = os.path.join(d, "blob.bin")
            r = run_cli(["tools/pack_assets.py", d, out])
            self.assertEqual(r.returncode, 0, r.stderr)
            _, files2, _ = ea.parse_blob(pathlib.Path(out).read_bytes())
            self.assertEqual(files2["data/dir1/a_HOB"], b"edited!" * 20)

    def test_nested_directories_round_trip_and_edit(self):
        def make_nested_blob(inner_bytes):
            seg0 = block(0x8000, [
                ("dir", "level", 5, 0),
                ("raw", "lv_0_TEX", b"tex0", 4),
                ("dir", "lv_0", 3, 0),
                ("zlib", "dat", level9(inner_bytes), len(inner_bytes)),
                ("raw", "hmp", b"hmpdata!", 8),
            ])
            seg1 = block(0, [("raw", "f", DBG_BYTES, len(DBG_BYTES))])
            hdr = name16("data") + struct.pack(">IIII", 0, 0, 0, 0)
            hdr += name16("dbg_data") + struct.pack(">IIII", 0, 0, 0, len(seg0))
            b = hdr + seg0 + seg1
            return b + b"\xff" * (BLOB_SIZE - len(b))

        blob = make_nested_blob(HELLO)
        layout, files, zz = ea.parse_blob(blob)
        self.assertEqual(files["data/level/lv_0/dat"], HELLO)
        self.assertEqual(files["data/level/lv_0/hmp"], b"hmpdata!")
        self.assertEqual(pa.build_blob(layout, files, zz), blob)

        grown = b"hello_nested!" * 30
        files["data/level/lv_0/dat"] = grown
        self.assertEqual(pa.build_blob(layout, files, zz), make_nested_blob(grown))

    def test_deps_and_make_notices_deleted_asset(self):
        blob = make_blob(a_stream=odd_stream())
        with tempfile.TemporaryDirectory() as d:
            blob_dir = os.path.join(d, "blob")
            ea.write_tree(blob_dir, *ea.parse_blob(blob))
            r = run_cli(["tools/pack_assets.py", "--deps", blob_dir])
            self.assertEqual(r.returncode, 0, r.stderr)
            deps = r.stdout.split()
            self.assertIn(blob_dir + "/files/data/c_CFG", deps)
            self.assertIn(blob_dir + "/zz/data/dir1/a_HOB.zz", deps)

            out = os.path.join(d, "build", "assets", "the_data_blob.bin")
            os.makedirs(os.path.dirname(out), exist_ok=True)
            mk = os.path.join(d, "Makefile")
            pathlib.Path(mk).write_text(
                f"PYTHON := {sys.executable}\n"
                f"TOOLSDIR := {TOOLS}\n"
                f"BLOB_DIR := {blob_dir}\n"
                "BLOB_FILES := $(shell $(PYTHON) $(TOOLSDIR)/pack_assets.py --deps $(BLOB_DIR))\n"
                "ifneq ($(BLOB_FILES),)\n"
                "$(BLOB_FILES):\n"
                "endif\n"
                f"{out}: $(BLOB_DIR)/layout.json $(TOOLSDIR)/pack_assets.py $(BLOB_FILES)\n"
                "\t$(PYTHON) $(TOOLSDIR)/pack_assets.py $(BLOB_DIR) $@\n"
            )
            r_build = subprocess.run(["make", "-f", mk, out], capture_output=True, text=True)
            self.assertEqual(r_build.returncode, 0, r_build.stderr)
            os.remove(os.path.join(blob_dir, "files", "data", "c_CFG"))
            r_del = subprocess.run(["make", "-f", mk, out], capture_output=True, text=True)
            self.assertNotEqual(r_del.returncode, 0)
            self.assertIn("missing file: data/c_CFG", r_del.stderr)


if __name__ == "__main__":
    unittest.main()
