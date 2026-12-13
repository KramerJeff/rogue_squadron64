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

    BSS = "\t.bss\n\t.globl gBar\ngBar:\n\t.space 8\n\t.globl gFoo\ngFoo:\n\t.space 0x10\n"
    LOAD_FOO = "\t.text\n\tlui $2, %hi(gFoo)\n\tlw $2, %lo(gFoo)($2)\n"

    def text_pair(self, ref_asm, cand_asm):
        r = self.assemble("build/ref/src/main/f.o", ref_asm)
        c = self.assemble("cand/f.o", cand_asm)
        return cf.load(r, with_dis=False), cf.load(c, with_dis=False)

    def score(self, ref, cand):
        return cf.compare_function(ref, cand, "f", (0, ref["elf"].size(".text")),
                                   (0, cand["elf"].size(".text")))[0]

    def test_own_section_reloc_resolves_to_symbol_name(self):
        ref, cand = self.text_pair(self.LOAD_FOO, self.LOAD_FOO + self.BSS)
        self.assertEqual(self.score(ref, cand), 0)

    def test_own_section_reloc_field_offset_resolves(self):
        load = "\t.text\n\tlui $2, %hi(gFoo+4)\n\tlw $2, %lo(gFoo+4)($2)\n"
        ref, cand = self.text_pair(load, load + self.BSS)
        self.assertEqual(self.score(ref, cand), 0)

    def test_own_section_reloc_wrong_offset_still_differs(self):
        load = "\t.text\n\tlui $2, %hi(.bss+4)\n\tlw $2, %lo(.bss+4)($2)\n"
        ref, cand = self.text_pair(self.LOAD_FOO, load + self.BSS)
        self.assertGreater(self.score(ref, cand), 0)

    def test_own_section_reloc_without_symbol_still_differs(self):
        load = "\t.text\n\tlui $2, %hi(.bss+8)\n\tlw $2, %lo(.bss+8)($2)\n"
        ref, cand = self.text_pair(self.LOAD_FOO, load + "\t.bss\n\t.space 0x18\n")
        self.assertGreater(self.score(ref, cand), 0)

    def test_data_reloc_to_own_bss_resolves_to_symbol_name(self):
        data = "\t.text\n\tnop\n\t.data\n\t.word gFoo\n"
        ref, cand = self.text_pair(data, data + self.BSS)
        self.assertIsNone(cf.compare_data_section(ref, cand, ".data"))

    PIECE = "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 0x10\n\t.globl gTail\ngTail:\n\t.space 0x10\n"
    LOAD_TAIL = "\t.text\n\tlui $2, %hi(gTail)\n\tlw $2, %lo(gTail)($2)\n"

    def alias_pair(self, cand):
        self.assemble("build/ref/src/main/f.o", self.LOAD_TAIL)
        self.assemble("build/ref/asm/data/main/f.bss.o", self.PIECE)
        self.write_owners("asm/data/main/f.bss.o 0x0 0x20 " + SRC + "\n")
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        c = cf.load(self.assemble("cand/f.o", cand), with_dis=False)
        cf.resolve_reference_aliases(ref, c, SRC)
        return ref, c

    def test_reference_label_inside_candidate_global_resolves(self):
        ref, cand = self.alias_pair("\t.text\n\tlui $2, %hi(gFoo+0x10)\n\tlw $2, %lo(gFoo+0x10)($2)\n"
                                    "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 0x14\n")
        self.assertEqual(self.score(ref, cand), 0)
        self.assertIsNone(cf.compare_data_section(ref, cand, ".bss", SRC))
        self.assertEqual(cf.compare_symbols(ref, cand, SRC), [])

    def test_reference_label_past_candidate_global_stays_different(self):
        ref, cand = self.alias_pair("\t.text\n\tlui $2, %hi(.bss+0x10)\n\tlw $2, %lo(.bss+0x10)($2)\n"
                                    "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 8\n\t.size gFoo, 8\n\t.space 0x18\n")
        self.assertGreater(self.score(ref, cand), 0)

    CAND_PIECE = "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 0x10\n\t.size gFoo, 0x10\n\t.globl gTail\ngTail:\n\t.space 0x10\n"

    def test_ref_label_with_negative_addend_resolves(self):
        load = "\t.text\n\tlui $2, %hi(gTail-12)\n\tlw $2, %lo(gTail-12)($2)\n"
        self.assemble("build/ref/src/main/f.o", load)
        self.assemble("build/ref/asm/data/main/f.bss.o", self.PIECE)
        self.write_owners("asm/data/main/f.bss.o 0x0 0x20 " + SRC + "\n")
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        cand = cf.load(self.assemble("cand/f.o", load + self.CAND_PIECE), with_dis=False)
        cf.resolve_reference_aliases(ref, cand, SRC)
        self.assertEqual(self.score(ref, cand), 0)

    def test_ref_label_with_negative_addend_wrong_offset_differs(self):
        load = "\t.text\n\tlui $2, %hi(gTail-12)\n\tlw $2, %lo(gTail-12)($2)\n"
        other = "\t.text\n\tlui $2, %hi(gFoo+8)\n\tlw $2, %lo(gFoo+8)($2)\n"
        self.assemble("build/ref/src/main/f.o", load)
        self.assemble("build/ref/asm/data/main/f.bss.o", self.PIECE)
        self.write_owners("asm/data/main/f.bss.o 0x0 0x20 " + SRC + "\n")
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        cand = cf.load(self.assemble("cand/f.o", other + self.CAND_PIECE), with_dis=False)
        cf.resolve_reference_aliases(ref, cand, SRC)
        self.assertGreater(self.score(ref, cand), 0)

    WIDE_FOO = "\t.bss\n\t.globl gFoo\ngFoo:\n\t.space 0x20\n\t.size gFoo, 0x20\n"

    def test_candidate_undefined_piece_label_resolves(self):
        ref, cand = self.alias_pair(self.LOAD_TAIL + self.WIDE_FOO)
        self.assertEqual(self.score(ref, cand), 0)
        self.assertEqual(cf.compare_symbols(ref, cand, SRC), [])

    def test_candidate_undefined_name_not_in_piece_differs(self):
        ref, cand = self.alias_pair("\t.text\n\tlui $2, %hi(gOther)\n\tlw $2, %lo(gOther)($2)\n" + self.WIDE_FOO)
        self.assertGreater(self.score(ref, cand), 0)

    def test_candidate_undefined_piece_label_at_other_offset_differs(self):
        self.assemble("build/ref/src/main/f.o", "\t.text\n\tlui $2, %hi(gFoo+4)\n\tlw $2, %lo(gFoo+4)($2)\n")
        self.assemble("build/ref/asm/data/main/f.bss.o", self.PIECE)
        self.write_owners("asm/data/main/f.bss.o 0x0 0x20 " + SRC + "\n")
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        cand = cf.load(self.assemble("cand/f.o", self.LOAD_TAIL + self.WIDE_FOO), with_dis=False)
        cf.resolve_reference_aliases(ref, cand, SRC)
        self.assertGreater(self.score(ref, cand), 0)

    STR_REF = "\t.text\n\tnop\n\t.section .rodata\n\t.space 0x10\n\t.globl strA\nstrA:\n\t.asciz \"abc\"\n\t.space 0xC\n"

    def piece_pair(self, ref_c, piece, cand, kind="data"):
        self.assemble("build/ref/src/main/f.o", ref_c)
        rel = f"asm/data/main/f.{kind}.o"
        self.assemble(os.path.join("build", "ref", rel), piece)
        self.write_owners(f"{rel} 0x0 0x10 {SRC}\n")
        ref = cf.load(os.path.join(self.ref_dir, "src/main/f.o"), with_dis=False)
        return ref, cf.load(self.assemble("cand/f.o", cand), with_dis=False)

    def test_own_rodata_reloc_resolves_to_ref_string_name(self):
        ref, cand = self.piece_pair(self.STR_REF, "\t.data\n\t.word strA\n",
                                    "\t.text\n\tnop\n\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x10\n")
        self.assertIsNone(cf.compare_data_section(ref, cand, ".data", SRC))

    def test_own_rodata_reloc_at_other_offset_still_differs(self):
        ref, cand = self.piece_pair(self.STR_REF, "\t.data\n\t.word strA\n",
                                    "\t.text\n\tnop\n\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x14\n")
        problem = cf.compare_data_section(ref, cand, ".data", SRC)
        self.assertTrue(problem and problem.startswith(".data: first difference"), problem)

    def test_own_rodata_reloc_without_ref_symbol_still_differs(self):
        ref, cand = self.piece_pair("\t.text\n\tnop\n\t.section .rodata\n\t.space 0x20\n", "\t.data\n\t.word strA\n",
                                    "\t.text\n\tnop\n\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x10\n")
        problem = cf.compare_data_section(ref, cand, ".data", SRC)
        self.assertTrue(problem and problem.startswith(".data: first difference"), problem)

    FUNC = "\t.text\n\t.globl pauseMission\n\t.type pauseMission, @function\npauseMission:\n\tnop\n\tnop\n"

    def test_data_reloc_to_own_function_matches_ref_extern(self):
        ref, cand = self.piece_pair(self.FUNC, "\t.data\n\t.word 0, pauseMission\n",
                                    self.FUNC + "\t.data\n\t.word 0, pauseMission\n")
        self.assertIsNone(cf.compare_data_section(ref, cand, ".data", SRC))

    def test_data_reloc_to_other_function_still_differs(self):
        ref, cand = self.piece_pair(self.FUNC, "\t.data\n\t.word 0, otherFunc\n",
                                    self.FUNC + "\t.data\n\t.word 0, pauseMission\n")
        problem = cf.compare_data_section(ref, cand, ".data", SRC)
        self.assertTrue(problem and problem.startswith(".data: first difference at +0x4"), problem)

    def write_undefined(self, text):
        with open(os.path.join(self.ref_dir, "undefined_names.txt"), "w", newline="\n") as f:
            f.write(text)

    def test_name_needed_only_by_absorbed_piece_is_not_required(self):
        ref, cand = self.piece_pair(self.STR_REF, "\t.data\n\t.word strA\n",
                                    "\t.text\n\tnop\n\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x10\n")
        self.write_undefined("strA asm/data/main/f.data.o\n")
        self.assertEqual(cf.compare_symbols(ref, cand, SRC), [])

    def test_name_needed_by_another_object_is_still_required(self):
        ref, cand = self.piece_pair(self.STR_REF, "\t.data\n\t.word strA\n",
                                    "\t.text\n\tnop\n\t.section .rodata\n\t.space 0x20\n\t.data\n\t.word .rodata+0x10\n")
        self.write_undefined("strA asm/data/main/f.data.o src/main/g.o\n")
        problems = cf.compare_symbols(ref, cand, SRC)
        self.assertTrue(any("symbol strA" in p for p in problems), problems)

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
