import importlib.util
import os
import pathlib
import shutil
import subprocess
import tempfile
import unittest

TOOLS = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("check_func", TOOLS / "check_func.py")
cf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cf)

SRC = "src/main/f.c"
ASM_FLAGS = ["-EB", "-mabi=32", "-G0"]


class DataCheckTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="cfdata_")
        self.ref_dir = os.path.join(self.tmp, "build", "ref")
        self.owners = os.path.join(self.tmp, "data_owners.txt")
        open(self.owners, "w").close()
        self.saved = (cf.ROOT, cf.REF_DIR, getattr(cf, "OWNERS_PATH", None), getattr(cf, "LD_PATH", None))
        cf.ROOT = self.tmp
        cf.REF_DIR = self.ref_dir
        cf.OWNERS_PATH = self.owners
        cf.LD_PATH = os.path.join(self.tmp, "provisional.ld")

    def tearDown(self):
        cf.ROOT, cf.REF_DIR, cf.OWNERS_PATH, cf.LD_PATH = self.saved
        shutil.rmtree(self.tmp, ignore_errors=True)

    def assemble(self, relpath, source):
        path = os.path.join(self.tmp, relpath)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        s = path[:-2] + ".s"
        with open(s, "w", newline="\n") as f:
            f.write(source)
        subprocess.run(["mips-linux-gnu-as", *ASM_FLAGS, "-o", path, s], check=True)
        return path

    def write_owners(self, text):
        with open(self.owners, "w", newline="\n") as f:
            f.write(text)

    def pair(self, ref_asm_rel, ref_asm, cand, owners_line):
        self.assemble("build/ref/src/main/f.o", "\t.text\n\tnop\n")
        self.assemble(os.path.join("build", "ref", ref_asm_rel), ref_asm)
        self.write_owners(owners_line)
        c = self.assemble("cand/f.o", cand)
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        return ref, cf.load(c, with_dis=False)

    def test_absorbed_data_matches(self):
        ref, cand = self.pair("asm/data/main/f.data.o", "\t.data\n\t.word 1, 2\n",
                              "\t.data\n\t.word 1, 2\n", "asm/data/main/f.data.o 0x0 0x10 " + SRC + "\n")
        self.assertIsNone(cf.compare_data_section(ref, cand, ".data", SRC))

    def test_absorbed_data_differs(self):
        ref, cand = self.pair("asm/data/main/f.data.o", "\t.data\n\t.word 1, 2\n",
                              "\t.data\n\t.word 1, 3\n", "asm/data/main/f.data.o 0x0 0x10 " + SRC + "\n")
        problem = cf.compare_data_section(ref, cand, ".data", SRC)
        self.assertTrue(problem.startswith(".data: first difference at +0x4"), problem)

    def test_bss_symbol_offsets_compared(self):
        asm = "\t.bss\n\t.globl a\na:\n\t.space 8\n\t.globl b\nb:\n\t.space 8\n"
        cand = "\t.bss\n\t.globl b\nb:\n\t.space 8\n\t.globl a\na:\n\t.space 8\n"
        ref, c = self.pair("asm/data/main/f.bss.o", asm, cand, "asm/data/main/f.bss.o 0x0 0x10 " + SRC + "\n")
        self.assertIsNone(cf.compare_data_section(ref, c, ".bss", SRC))
        problems = cf.compare_symbols(ref, c, SRC)
        self.assertTrue(any("symbol a" in p for p in problems), problems)

    def test_data_relocation_to_rodata_compared(self):
        asm = "\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x10\n"
        cand = "\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x14\n"
        ref, c = self.pair("asm/data/main/f.data.o", asm, cand, "asm/data/main/f.data.o 0x0 0x10 " + SRC + "\n")
        problem = cf.compare_data_section(ref, c, ".data", SRC)
        self.assertTrue(problem and problem.startswith(".data"), problem)

    def test_owner_range_line(self):
        self.assemble("build/ref/src/main/f.o", "\t.text\n\tnop\n")
        self.assemble("build/ref/x.bss.o", "\t.bss\n\t.space 0x40\n")
        self.write_owners("x.bss.o 0x10 0x30 " + SRC + "\n")
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        data, _relocs, _syms = cf.expected_section(ref, SRC, ".bss")
        self.assertEqual(len(data), 0x20)

    def test_default_owner_by_name(self):
        rel = "asm/data/mission_overlay/tow_cable.bss.o"
        self.assemble(os.path.join("build", "ref", rel), "\t.bss\n\t.space 0x20\n")
        pieces = cf.absorbed_pieces("src/mission_overlay/tow_cable.c")
        self.assertEqual(pieces, [(".bss", os.path.join(self.ref_dir, rel), 0, 0x20)])

    def test_no_ref_object_means_no_piece(self):
        self.assertEqual(cf.absorbed_pieces("src/mission_overlay/tow_cable.c"), [])


if __name__ == "__main__":
    unittest.main()
