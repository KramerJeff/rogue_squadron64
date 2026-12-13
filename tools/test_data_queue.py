import importlib.util
import os
import pathlib
import shutil
import subprocess
import tempfile
import unittest

TOOLS = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("data_queue", TOOLS / "data_queue.py")
dq = importlib.util.module_from_spec(spec)
spec.loader.exec_module(dq)

MAP = """
 build/asm/data/mission_overlay/tow_cable.bss.o(.bss)
 .bss           0x000000008010b6e0       0x60 build/asm/data/mission_overlay/tow_cable.bss.o
 build/asm/data/main/8010D200.bss.o(.bss)
 .bss
                0x000000008010d200       0x40 build/asm/data/main/8010D200.bss.o
 build/asm/data/libultra/foo.data.o(.data)
 .data          0x0000000080001000       0x10 build/asm/data/libultra/foo.data.o
 build/asm/data/main/zero.data.o(.data)
 .data          0x0000000080002000        0x0 build/asm/data/main/zero.data.o
"""

LD = """
        build/asm/data/mission_overlay/tow_cable.bss.o(.bss);
        build/asm/data/main/8010D200.bss.o(.bss);
"""

BSS_MAIN = """.include "macro.inc"

.section .bss, "wa"

nonmatching gA, 0x18

dlabel gA
    /* 8010D200 */ .space 0x18

dlabel gB
    /* 8010D220 */ .space 0x20
"""

BSS_TOW = """.include "macro.inc"

.section .bss, "wa"

dlabel gTowCableSegments
    /* 8010B6E0 */ .space 0x60
"""


class DataQueueTest(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp(prefix="dqtest_")
        self.write("build/tyler.elf.map", MAP)
        self.write("provisional.ld", LD)
        self.write("asm/data/main/8010D200.bss.s", BSS_MAIN)
        self.write("asm/data/mission_overlay/tow_cable.bss.s", BSS_TOW)
        self.write("src/mission_overlay/tow_cable.c", "int x;\n")
        self.write("src/main/user_a.c", "int f(void) { return gA; }\n")
        self.write("src/main/user_b.c", "int g(void) { return gB; }\n")
        self.write("tools/data_owners.txt", "")
        self.write("undefined_syms_auto.txt", "")
        self.write("undefined_funcs_auto.txt", "")
        self.make_obj("build/src/main/base.o", ".text\n.globl gBaseFn\ngBaseFn:\nnop\n")

    def make_obj(self, rel, asm):
        obj = os.path.join(self.root, rel)
        os.makedirs(os.path.dirname(obj), exist_ok=True)
        self.write("base.s", asm)
        subprocess.run(
            ["mips-linux-gnu-as", "-EB", "-mabi=32", "-G0", "-o", obj, os.path.join(self.root, "base.s")], check=True
        )

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def write(self, rel, text):
        path = os.path.join(self.root, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", newline="\n") as f:
            f.write(text)

    def run_dq(self, *args):
        return dq.run(self.root, list(args))

    def test_lists_object_with_default_owner(self):
        code, out = self.run_dq()
        self.assertEqual(code, 0)
        line = [l for l in out.splitlines() if "tow_cable.bss.o" in l][0]
        self.assertIn("src/mission_overlay/tow_cable.c", line)
        self.assertIn("0x60", line)

    def test_excludes_libultra_and_zero_size(self):
        code, out = self.run_dq()
        self.assertNotIn("libultra", out)
        self.assertNotIn("zero.data", out)

    def test_excludes_8F970_bss(self):
        self.write(
            "build/tyler.elf.map",
            MAP
            + " build/asm/data/main/8F970.bss.o(.bss)\n"
            + " .bss           0x0000000080149470      0x580 build/asm/data/main/8F970.bss.o\n",
        )
        self.write("provisional.ld", LD + "        build/asm/data/main/8F970.bss.o(.bss);\n")
        self.write("asm/data/main/8F970.bss.s", BSS_MAIN)
        code, out = self.run_dq()
        self.assertEqual(code, 0, out)
        self.assertNotIn("8F970", out)
        code, out = self.run_dq("--check")
        self.assertEqual(code, 0, out)

    def test_excludes_orphans_left_in_asm(self):
        names = ("381C0.data", "A2360.data", "A2380.data", "A2390.data")
        extra_map = "".join(
            " build/asm/data/main/%s.o(.data)\n .data          0x00000000800a%04x       0x10 build/asm/data/main/%s.o\n"
            % (n, 0x1000 + i * 0x10, n)
            for i, n in enumerate(names)
        )
        extra_ld = "".join("        build/asm/data/main/%s.o(.data);\n" % n for n in names)
        self.write("build/tyler.elf.map", MAP + extra_map)
        self.write("provisional.ld", LD + extra_ld)
        for n in names:
            self.write("asm/data/main/%s.s" % n, BSS_MAIN)
        code, out = self.run_dq()
        self.assertEqual(code, 0, out)
        for n in names:
            self.assertNotIn(n, out)
        code, out = self.run_dq("--check")
        self.assertEqual(code, 0, out)

    def test_address_named_object_has_unknown_owner_and_users(self):
        code, out = self.run_dq()
        line = [l for l in out.splitlines() if "8010D200.bss.o" in l][0]
        self.assertIn("?", line)
        self.assertIn("src/main/user_a.c", line)
        self.assertIn("src/main/user_b.c", line)

    def test_check_fails_without_built_objects(self):
        shutil.rmtree(os.path.join(self.root, "build", "src"))
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("no built objects", out)

    def test_check_fails_without_nm(self):
        saved = os.environ["PATH"]
        os.environ["PATH"] = os.path.join(self.root, "empty")
        try:
            code, out = self.run_dq("--check")
        finally:
            os.environ["PATH"] = saved
        self.assertEqual(code, 1)
        self.assertIn("mips-linux-gnu-nm", out)

    def test_check_passes_clean_tree(self):
        code, out = self.run_dq("--check")
        self.assertEqual(code, 0, out)

    def test_check_flags_stale_asm_source(self):
        self.write("asm/data/mission_overlay/old_file.data.s", BSS_TOW)
        self.write("asm/data/mission_overlay/old_file.rodata.s", BSS_TOW)
        self.write("asm/data/libultra/gu/foo.data.s", BSS_TOW)
        self.write("asm/data/main/8F970.s", BSS_TOW)
        self.write("asm/data/main_bss.bss.s", BSS_TOW)
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1, out)
        self.assertIn("stale asm source: asm/data/mission_overlay/old_file.data.s", out)
        self.assertIn("stale asm source: asm/data/mission_overlay/old_file.rodata.s", out)
        self.assertNotIn("libultra", out)
        self.assertNotIn("8F970", out)
        self.assertNotIn("main_bss", out)
        self.assertNotIn("tow_cable", out)
        self.assertNotIn("8010D200", out)

    def test_check_rejects_unaligned_range(self):
        self.write("src/main/user_a.c", "int f(void) { return gA; }\n")
        self.write("tools/data_owners.txt", "asm/data/main/8010D200.bss.o 0x0 0x18 src/main/user_a.c\n")
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("not 16-aligned", out)

    def test_check_rejects_gap(self):
        self.write(
            "tools/data_owners.txt",
            "asm/data/main/8010D200.bss.o 0x0 0x10 src/main/user_a.c\n"
            "asm/data/main/8010D200.bss.o 0x20 0x40 src/main/user_b.c\n",
        )
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("gap at 0x10", out)

    def test_check_rejects_overlap(self):
        self.write(
            "tools/data_owners.txt",
            "asm/data/main/8010D200.bss.o 0x0 0x20 src/main/user_a.c\n"
            "asm/data/main/8010D200.bss.o 0x10 0x40 src/main/user_b.c\n",
        )
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("overlap at 0x10", out)

    def test_check_accepts_exact_tiling(self):
        self.write(
            "tools/data_owners.txt",
            "asm/data/main/8010D200.bss.o 0x0 0x20 src/main/user_a.c\n"
            "asm/data/main/8010D200.bss.o 0x20 0x40 src/main/user_b.c\n",
        )
        code, out = self.run_dq("--check")
        self.assertEqual(code, 0, out)

    def test_check_rejects_range_short_of_object_end(self):
        self.write("tools/data_owners.txt", "asm/data/main/8010D200.bss.o 0x0 0x20 src/main/user_a.c\n")
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("gap at 0x20", out)

    def test_check_rejects_missing_owner_file(self):
        self.write("tools/data_owners.txt", "asm/data/main/8010D200.bss.o 0x0 0x40 src/main/nope.c\n")
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("src/main/nope.c", out)
        self.assertIn("does not exist", out)

    def test_check_rejects_double_owner(self):
        self.write("tools/data_owners.txt", "asm/data/mission_overlay/tow_cable.bss.o 0x0 0x60 src/main/user_a.c\n")
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("double-owned", out)
        self.assertIn("tow_cable.bss.o", out)

    def test_check_rejects_stale_assignment(self):
        self.write("src/main/c.c", "int gFoo[4];\n")
        obj = os.path.join(self.root, "build/src/main/c.o")
        os.makedirs(os.path.dirname(obj), exist_ok=True)
        s = os.path.join(self.root, "c.s")
        self.write("c.s", '.section .bss, "wa"\n.globl gFoo\ngFoo:\n.space 16\n')
        subprocess.run(["mips-linux-gnu-as", "-EB", "-mabi=32", "-G0", "-o", obj, s], check=True)
        self.write("undefined_syms_auto.txt", "gFoo = 0x8010D200;\n")
        code, out = self.run_dq("--check")
        self.assertEqual(code, 1)
        self.assertIn("gFoo", out)

    def test_check_ignores_assignment_of_code_symbol(self):
        obj = os.path.join(self.root, "build/src/main/c.o")
        os.makedirs(os.path.dirname(obj), exist_ok=True)
        s = os.path.join(self.root, "c.s")
        self.write("c.s", '.text\n.globl gFn\ngFn:\nnop\n')
        subprocess.run(["mips-linux-gnu-as", "-EB", "-mabi=32", "-G0", "-o", obj, s], check=True)
        self.write("undefined_funcs_auto.txt", "gFn = 0x80001000;\n")
        code, out = self.run_dq("--check")
        self.assertEqual(code, 0, out)

    def test_propose_skips_spanning_symbol(self):
        code, out = self.run_dq("--propose", "8010D200.bss.o")
        self.assertEqual(code, 0)
        offsets = [l.split()[1] for l in out.splitlines() if l.startswith("offset ")]
        self.assertIn("0x20", offsets)
        self.assertNotIn("0x10", offsets)
        line = [l for l in out.splitlines() if l.startswith("offset 0x20")][0]
        self.assertIn("src/main/user_a.c", line)
        self.assertIn("src/main/user_b.c", line)


if __name__ == "__main__":
    unittest.main()
