import os
import pathlib
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
TOOL = HERE / "golden.py"

FAKE_RS64 = """#!/usr/bin/env python3
import os, shutil, sys
args = sys.argv[1:]
out = args[args.index("--screenshot") + 1]
shutil.copyfile(os.environ["FAKE_PNG"], out)
"""


def write_png(path, width, height, rgba):
    rows = b"".join(b"\x00" + bytes(rgba) * width for _ in range(height))

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    data += chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")
    pathlib.Path(path).write_bytes(data)


class Golden(unittest.TestCase):
    def setUp(self):
        self.dir = pathlib.Path(tempfile.mkdtemp())
        self.golden = self.dir / "golden"
        self.fake = self.dir / "rs64"
        self.fake.write_text(FAKE_RS64)
        self.fake.chmod(self.fake.stat().st_mode | stat.S_IEXEC)
        self.rom = self.dir / "rom.z64"
        self.rom.write_bytes(b"rom")
        self.red = self.dir / "red.png"
        self.blue = self.dir / "blue.png"
        write_png(self.red, 8, 8, (255, 0, 0, 255))
        write_png(self.blue, 8, 8, (0, 0, 255, 255))

    def tearDown(self):
        shutil.rmtree(self.dir)

    def run_tool(self, *args, png=None):
        env = dict(os.environ)
        env["RS64_GOLDEN_DIR"] = str(self.golden)
        if png is not None:
            env["FAKE_PNG"] = str(png)
        return subprocess.run([sys.executable, "-I", str(TOOL), *args], capture_output=True, text=True, env=env)

    def check(self, png):
        return self.run_tool("check", str(self.fake), str(self.rom), "title_screen", png=png)

    def test_check_without_reference_skips(self):
        out = self.check(self.red)
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        self.assertIn("SKIP: no reference", out.stdout)
        self.assertTrue((self.golden / "title_screen.new.png").exists())

    def test_accept_then_check_passes(self):
        self.check(self.red)
        out = self.run_tool("accept", "title_screen")
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        self.assertTrue((self.golden / "title_screen.png").exists())
        self.assertFalse((self.golden / "title_screen.new.png").exists())
        out = self.check(self.red)
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        self.assertNotIn("SKIP", out.stdout)

    def test_different_image_fails(self):
        self.check(self.red)
        self.run_tool("accept", "title_screen")
        out = self.check(self.blue)
        self.assertNotEqual(out.returncode, 0, out.stdout + out.stderr)

    def test_accept_without_new_image_fails(self):
        out = self.run_tool("accept", "title_screen")
        self.assertNotEqual(out.returncode, 0)


if __name__ == "__main__":
    unittest.main()
