import os
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import data_queue  # noqa: E402

LD = """
        build/asm/data/mission_overlay/tow_cable.bss.o(.bss);
        build/asm/data/main/8010D200.bss.o(.bss);
"""


class DataQueueTest(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp(prefix="dqtest_")
        self.addCleanup(shutil.rmtree, self.root, ignore_errors=True)
        self.write("provisional.ld", LD)
        self.write("asm/data/main/8010D200.bss.s")
        self.write("asm/data/mission_overlay/tow_cable.bss.s")
        self.write("undefined_syms_auto.txt")
        self.write("undefined_funcs_auto.txt")
        self.assemble("build/src/main/base.o", ".text\n.globl gBaseFn\ngBaseFn:\nnop\n")

    def write(self, rel, text=""):
        path = os.path.join(self.root, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", newline="\n") as f:
            f.write(text)
        return path

    def assemble(self, rel, asm):
        source = self.write(rel[:-2] + ".s", asm)
        subprocess.run(["mips-linux-gnu-as", "-EB", "-mabi=32", "-G0", "-o", source[:-2] + ".o", source], check=True)

    def check(self):
        return data_queue.check(self.root)

    def test_passes_clean_tree(self):
        self.assertEqual(self.check(), (0, "OK\n"))

    def test_fails_without_built_objects(self):
        shutil.rmtree(os.path.join(self.root, "build", "src"))
        code, out = self.check()
        self.assertEqual(code, 1)
        self.assertIn("no built objects", out)

    def test_fails_without_nm(self):
        saved = os.environ["PATH"]
        os.environ["PATH"] = os.path.join(self.root, "empty")
        try:
            code, out = self.check()
        finally:
            os.environ["PATH"] = saved
        self.assertEqual(code, 1)
        self.assertIn("mips-linux-gnu-nm", out)

    def test_flags_stale_asm_source(self):
        for rel in ("mission_overlay/old_file.data.s", "mission_overlay/old_file.rodata.s", "libultra/gu/foo.data.s",
                    "main/8F970.s", "main_bss.bss.s"):
            self.write("asm/data/" + rel)
        self.assertEqual(self.check(), (1, "stale asm source: asm/data/mission_overlay/old_file.data.s\n"
                                           "stale asm source: asm/data/mission_overlay/old_file.rodata.s\n"
                                           "2 problems\n"))

    def test_flags_stale_assignment(self):
        self.assemble("build/src/main/c.o", '.section .bss, "wa"\n.globl gFoo\ngFoo:\n.space 16\n')
        self.write("undefined_syms_auto.txt", "gFoo = 0x8010D200;\n")
        self.assertEqual(self.check(), (1, "stale assignment: gFoo is defined in build/src/main/c.o"
                                           " but still assigned in undefined_syms_auto.txt\n1 problems\n"))

    def test_ignores_assignment_of_code_symbol(self):
        self.write("undefined_funcs_auto.txt", "gBaseFn = 0x80001000;\n")
        self.assertEqual(self.check(), (0, "OK\n"))


if __name__ == "__main__":
    unittest.main()
