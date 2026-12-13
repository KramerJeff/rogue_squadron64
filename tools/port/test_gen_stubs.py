import importlib.util
import pathlib
import sys
import unittest

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("gen_stubs", HERE / "gen_stubs.py")
gen_stubs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen_stubs)


class ClassifyTest(unittest.TestCase):
    def test_calls_only_are_functions(self):
        functions, data = gen_stubs.classify_relocations({
            "f": {"R_X86_64_PLT32"},
            "g": {"R_X86_64_PLT32", "R_X86_64_PC32"},
            "h": {"R_AARCH64_CALL26"},
            "j": {"R_AARCH64_JUMP26", "R_AARCH64_CALL26"},
        })
        self.assertEqual(functions, {"f", "h", "j"})
        self.assertEqual(data, {"g"})


class RenderTest(unittest.TestCase):
    def test_sorted_and_named(self):
        text = gen_stubs.render_stubs({"b", "a"})
        self.assertLess(text.index("void a(void)"), text.index("void b(void)"))
        self.assertIn('rs64_unimplemented("a");', text)
        self.assertIn('rs64_unimplemented("b");', text)
        self.assertIn("void rs64_unimplemented(const char *name);", text)


class ParseTest(unittest.TestCase):
    def test_parse_readelf_relocations(self):
        text = (
            "Relocation section '.rela.text' at offset 0x1 contains 2 entries:\n"
            "    Offset             Info             Type               Symbol's Value  Symbol's Name + Addend\n"
            "0000000000000010  0000000500000004 R_X86_64_PLT32         0000000000000000 osGetTime - 4\n"
            "0000000000000020  0000000600000002 R_X86_64_PC32          0000000000000000 gThing + 0\n"
            "0000000000000030  0000000600000002 R_X86_64_PC32          0000000000000000 .rodata + 10\n"
        )
        self.assertEqual(gen_stubs.parse_relocations(text),
                         {"osGetTime": {"R_X86_64_PLT32"}, "gThing": {"R_X86_64_PC32"}, ".rodata": {"R_X86_64_PC32"}})


class DataTest(unittest.TestCase):
    def test_render_data(self):
        text = gen_stubs.render_data([("strA", "rom", 1, 0x20, 8), ("gZ", "zero", 1, 0, 256)])
        self.assertIn("unsigned char strA[8] __attribute__((aligned(16)));", text)
        self.assertIn("unsigned char gZ[256] __attribute__((aligned(16)));", text)
        self.assertIn("{strA, 0x20, 8, 1}", text)
        self.assertNotIn("{gZ,", text)
        self.assertIn("const unsigned int rs64_rom_symbol_count = 1;", text)


if __name__ == "__main__":
    unittest.main()
