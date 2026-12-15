import importlib.util
import pathlib
import sys
import unittest

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("recomp_funcs", HERE / "recomp_funcs.py")
recomp_funcs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(recomp_funcs)

NM = """80007510 0000000c T floatToInt
80041234 00000040 T vec3Cross
800a5200 00000010 T overlayThing
800a1990 00000020 D adpcmTable
"""

OBJDUMP = """
build/tyler.elf:     file format elf32-tradbigmips

Sections:
Idx Name          Size      VMA       LMA       File off  Algn
  1 .boot         00000fc0  a4000040  00000040  00010040  2**4
                  CONTENTS, ALLOC, LOAD, CODE
  5 .main         000a4cf0  80000440  00001040  00020440  2**5
                  CONTENTS, ALLOC, LOAD, CODE
  6 .mission_overlay 000665a0  800a5130  000a5d30  000c5130  2**4
                  CONTENTS, ALLOC, LOAD, CODE
  8 .menu_overlay 00010000  800a5130  00200000  00200000  2**4
                  CONTENTS, ALLOC, LOAD, CODE
"""


class ParseTest(unittest.TestCase):
    def test_nm_gives_address_and_size(self):
        syms = recomp_funcs.parse_nm(NM)
        self.assertEqual(syms["vec3Cross"], (0x80041234, 0x40))
        self.assertEqual(syms["adpcmTable"], (0x800A1990, 0x20))

    def test_sections_keep_only_code(self):
        sections = recomp_funcs.parse_sections(OBJDUMP)
        self.assertEqual(sections[0], (".boot", 0xA4000040, 0x40, 0xFC0))
        self.assertEqual([s[0] for s in sections], [".boot", ".main", ".mission_overlay", ".menu_overlay"])


class SymbolsTest(unittest.TestCase):
    def setUp(self):
        self.syms = recomp_funcs.parse_nm(NM)
        self.sections = recomp_funcs.parse_sections(OBJDUMP)

    def test_functions_get_rom_offsets_and_prefix(self):
        text = recomp_funcs.symbols_toml(["vec3Cross", "floatToInt"], self.syms, self.sections)
        self.assertIn("[[section]]\nname = \"main\"\nrom = 0x00001040\nvram = 0x80000440\nsize = 0x000A4CF0\n", text)
        self.assertIn("{ name = \"recomp_floatToInt\", vram = 0x80007510, size = 0xC }", text)
        self.assertIn("{ name = \"recomp_vec3Cross\", vram = 0x80041234, size = 0x40 }", text)
        self.assertEqual(text.count("[[section]]"), 1)
        self.assertLess(text.index("recomp_floatToInt"), text.index("recomp_vec3Cross"))

    def test_unknown_function_is_an_error(self):
        with self.assertRaises(SystemExit):
            recomp_funcs.symbols_toml(["noSuchFunc"], self.syms, self.sections)

    def test_overlay_address_is_ambiguous(self):
        with self.assertRaises(SystemExit):
            recomp_funcs.symbols_toml(["overlayThing"], self.syms, self.sections)


class ConfigTest(unittest.TestCase):
    def test_config_names_inputs_and_runtime_header(self):
        text = recomp_funcs.config_toml("/out/syms.toml", "/r/tyler.z64", "/out")
        self.assertIn("[input]\n", text)
        self.assertIn("symbols_file_path = \"/out/syms.toml\"\n", text)
        self.assertIn("rom_file_path = \"/r/tyler.z64\"\n", text)
        self.assertIn("output_func_path = \"/out\"\n", text)
        self.assertIn("recomp_include = \"#include \\\"recomp_runtime.h\\\"\"\n", text)
        self.assertNotIn("entrypoint", text)
        self.assertNotIn("[patches]", text)

    def test_config_lists_stubbed_functions(self):
        text = recomp_funcs.config_toml("/out/syms.toml", "/r/tyler.z64", "/out", ["osWritebackDCache", "osInvalDCache"])
        self.assertIn("[patches]\nstubs = [\"recomp_osWritebackDCache\", \"recomp_osInvalDCache\"]\n", text)


if __name__ == "__main__":
    unittest.main()
