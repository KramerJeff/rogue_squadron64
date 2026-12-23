import contextlib
import hashlib
import io
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_func as cf  # noqa: E402

SRC = "src/main/f.c"
NOP = "\t.text\n\tnop\n"
BSS = "\t.bss\n\t.globl gBar\ngBar:\n\t.space 8\n\t.globl gFoo\ngFoo:\n\t.space 0x10\n"
FUNC = "\t.text\n\t.globl pauseMission\n\t.type pauseMission, @function\npauseMission:\n\tnop\n\tnop\n"
FOO_AND_TAIL = ("\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 0x10\n\t.size gFoo, 0x10\n"
                "\t.globl gTail\ngTail:\n\t.space 0x10\n")
WIDE_FOO = "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 0x20\n\t.size gFoo, 0x20\n"


def load_word(target):
    return f"\t.text\n\tlui $2, %hi({target})\n\tlw $2, %lo({target})($2)\n"


class DataCheckTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="cfdata_")
        self.addCleanup(shutil.rmtree, self.tmp, ignore_errors=True)
        self.ref_dir = os.path.join(self.tmp, "build", "ref")
        patch = mock.patch.multiple(cf, ROOT=self.tmp, REF_DIR=self.ref_dir)
        patch.start()
        self.addCleanup(patch.stop)

    def write(self, rel, text=""):
        path = os.path.join(self.tmp, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", newline="\n") as f:
            f.write(text)
        return path

    def assemble(self, rel, asm):
        source = self.write(rel[:-2] + ".s", asm)
        subprocess.run(["mips-linux-gnu-as", "-EB", "-mabi=32", "-G0", "-o", source[:-2] + ".o", source], check=True)
        return source[:-2] + ".o"

    def pair(self, ref_asm, cand_asm):
        ref, cand = cf.load(self.assemble("ref.o", ref_asm)), cf.load(self.assemble("cand.o", cand_asm))
        cf.resolve_data_labels(ref, cand)
        return ref, cand

    def score(self, ref, cand):
        return cf.compare_function(ref, cand, (0, ref["elf"].size(".text")), (0, cand["elf"].size(".text")))[0]

    def assert_text_matches(self, ref_asm, cand_asm):
        self.assertEqual(self.score(*self.pair(ref_asm, cand_asm)), 0)

    def assert_text_differs(self, ref_asm, cand_asm):
        self.assertGreater(self.score(*self.pair(ref_asm, cand_asm)), 0)

    def data_problem(self, ref_asm, cand_asm):
        return cf.compare_data_section(*self.pair(ref_asm, cand_asm), ".data")

    def test_equal_data_matches(self):
        self.assertIsNone(self.data_problem("\t.data\n\t.word 1, 2\n", "\t.data\n\t.word 1, 2\n"))

    def test_changed_data_differs(self):
        self.assertEqual(self.data_problem("\t.data\n\t.word 1, 2\n", "\t.data\n\t.word 1, 3\n"),
                         ".data: first difference at +0x4: target 00000002 vs yours 00000003")

    def test_data_size_differs(self):
        self.assertEqual(self.data_problem("\t.data\n\t.space 0x10\n", "\t.data\n\t.space 0x20\n"),
                         ".data: size 0x20, target 0x10")

    def test_data_relocation_to_rodata_compared(self):
        asm = "\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x%X\n"
        self.assertIsNone(self.data_problem(asm % 0x10, asm % 0x10))
        self.assertIn(".data: first difference", self.data_problem(asm % 0x10, asm % 0x14))

    def test_data_relocation_to_own_bss_resolves_to_symbol_name(self):
        data = NOP + "\t.data\n\t.word gFoo\n"
        self.assertIsNone(self.data_problem(data, data + BSS))

    def test_data_relocation_to_function_compared(self):
        own, other = "\t.data\n\t.word 0, pauseMission\n", "\t.data\n\t.word 0, otherFunc\n"
        self.assertIsNone(self.data_problem(FUNC + own, FUNC + own))
        self.assertIn(".data: first difference at +0x4", self.data_problem(FUNC + other, FUNC + own))

    def test_moved_bss_symbol_is_a_problem(self):
        asm = "\t.bss\n\t.globl {0}\n{0}:\n\t.space 8\n\t.globl {1}\n{1}:\n\t.space 8\n"
        ref, cand = self.pair(asm.format("a", "b"), asm.format("b", "a"))
        self.assertIsNone(cf.compare_data_section(ref, cand, ".bss"))
        self.assertIn("symbol a: at .bss+0x8, target .bss+0x0", cf.compare_symbols(ref, cand, SRC))

    def test_own_section_relocation_resolves_to_symbol_name(self):
        self.assert_text_matches(load_word("gFoo"), load_word("gFoo") + BSS)
        self.assert_text_matches(load_word("gFoo+4"), load_word("gFoo+4") + BSS)

    def test_own_section_relocation_at_wrong_offset_differs(self):
        self.assert_text_differs(load_word("gFoo"), load_word(".bss+4") + BSS)

    def test_own_section_relocation_without_symbol_differs(self):
        self.assert_text_differs(load_word("gFoo"), load_word(".bss+8") + "\t.bss\n\t.space 0x18\n")

    def test_hi16_uses_the_next_lo16_of_its_symbol(self):
        asm = ("\t.text\n\tlui $2, %hi(gFoo+{0})\n\tlui $3, %hi(gBar+8)\n"
               "\tlw $3, %lo(gBar+8)($3)\n\tlw $2, %lo(gFoo+{0})($2)\n")
        elf = cf.Elf(self.assemble("hi.o", asm.format("0x18000")))
        self.assertEqual(elf.normalized(".text")[1][0], ("R_MIPS_HI16", "ext", "gFoo", 0x18000))

    def test_reference_global_inside_wider_candidate_global_matches(self):
        ref, cand = self.pair(load_word("gTail") + FOO_AND_TAIL, load_word("gFoo+0x10") + WIDE_FOO)
        self.assertEqual(self.score(ref, cand), 0)
        self.assertIsNone(cf.compare_data_section(ref, cand, ".bss"))
        self.assertEqual(cf.compare_symbols(ref, cand, SRC), [])

    def test_reference_global_past_candidate_global_differs(self):
        self.assert_text_differs(load_word("gTail") + FOO_AND_TAIL, load_word(".bss+0x10")
                                 + "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 8\n\t.size gFoo, 8\n\t.space 0x18\n")

    def test_negative_addend_resolves_to_the_global_it_reaches(self):
        ref = load_word("gTail-12") + FOO_AND_TAIL
        self.assert_text_matches(ref, load_word("gTail-12") + FOO_AND_TAIL)
        self.assert_text_matches(ref, load_word("gFoo+4") + FOO_AND_TAIL)
        self.assert_text_differs(ref, load_word("gFoo+8") + FOO_AND_TAIL)

    def test_reference_global_left_undefined_by_candidate_resolves(self):
        ref = load_word("gTail") + FOO_AND_TAIL
        self.assert_text_matches(ref, load_word("gTail") + WIDE_FOO)
        self.assert_text_differs(ref, load_word("gOther") + WIDE_FOO)
        self.assert_text_differs(load_word("gFoo+4") + FOO_AND_TAIL, load_word("gTail") + WIDE_FOO)

    def test_dropped_symbol_is_a_problem_only_when_another_object_needs_it(self):
        ref, cand = self.pair(NOP + "\t.data\n\t.globl gOld\ngOld:\n\t.word 1\n", NOP)
        self.write("build/ref/undefined_names.txt", "gOld src/main/f.o\n")
        self.assertEqual(cf.compare_symbols(ref, cand, SRC), [])
        self.write("build/ref/undefined_names.txt", "gOld src/main/f.o src/main/g.o\n")
        self.assertEqual(cf.compare_symbols(ref, cand, SRC),
                         ["symbol gOld: other objects reference it but this file no longer defines it"])

    def test_snapshot_copies_objects_and_prunes_those_without_a_source(self):
        rom = self.write("build/tyler.z64", "rom")
        self.write("src/main/f.c")
        self.assemble("build/src/main/f.o", load_word("gFoo"))
        self.assemble("build/src/main/gone.o", NOP)
        self.assemble("build/ref/src/main/older.o", NOP)
        with open(rom, "rb") as f:
            sha1 = hashlib.sha1(f.read()).hexdigest()
        with mock.patch.object(cf, "ROM_SHA1", sha1), contextlib.redirect_stdout(io.StringIO()) as out:
            cf.snapshot()
        objects = [f for f in os.listdir(os.path.join(self.ref_dir, "src", "main")) if f.endswith(".o")]
        self.assertEqual(objects, ["f.o"])
        self.assertIn("snapshotted 1 reference objects", out.getvalue())
        self.assertEqual(cf.read_undefined(), {"gFoo": {"src/main/f.o"}})


if __name__ == "__main__":
    unittest.main()
