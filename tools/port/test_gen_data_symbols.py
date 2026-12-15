import importlib.util
import pathlib
import sys
import unittest

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("gen_data_symbols", HERE / "gen_data_symbols.py")
gds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gds)

SECTIONS_TEXT = """
  5 .main         000a4cf0  80000440  00001040  00020440  2**5
  8 .menu_overlay 000283f0  800a5130  0010c2d0  00135130  2**4
 15 .main_bss_bss 00047490  8010d200  0019e0a0  0103d200  2**4
"""

SYMBOLS_TEXT = """
800a5c50 g     O .menu_overlay	00000008 strMenuAlpha
800009f0 g     F .main	00000004 D_main_800009F0
801529cb g       *ABS*	00000000 curSeqIdByte
8010d300 g     O .main_bss_bss	00000010 gSomeBss
"""


class ParseTest(unittest.TestCase):
    def test_sections(self):
        self.assertEqual(gds.parse_sections(SECTIONS_TEXT)[".menu_overlay"], (0x800A5130, 0x10C2D0, 0x283F0))

    def test_symbols(self):
        syms = gds.parse_symbols(SYMBOLS_TEXT)
        self.assertEqual(syms["strMenuAlpha"], (0x800A5C50, ".menu_overlay", 8))
        self.assertEqual(syms["curSeqIdByte"], (0x801529CB, "*ABS*", 0))


class WidthTest(unittest.TestCase):
    def test_widths(self):
        self.assertEqual(gds.width_for("aanscalefactor", "extern const f64 aanscalefactor[8];"), 8)
        self.assertEqual(gds.width_for("gFade", "extern f32 gFade;"), 4)
        self.assertEqual(gds.width_for("gCount", "extern u16 gCount;"), 2)
        self.assertEqual(gds.width_for("strWaterwhite1", "extern u32 strWaterwhite1[];"), 1)
        self.assertEqual(gds.width_for("strMenuAlpha", "extern char strMenuAlpha[];"), 1)
        self.assertIsNone(gds.width_for("gTemplate", "extern struct texture_entry gTemplate;"))
        self.assertEqual(gds.width_for("gColor", "extern struct UnkColor4 gColor;", {"UnkColor4"}), 1)


class RowTest(unittest.TestCase):
    def test_rows(self):
        sections = gds.parse_sections(SECTIONS_TEXT)
        syms = gds.parse_symbols(SYMBOLS_TEXT)
        decls = {
            "strMenuAlpha": "extern char strMenuAlpha[];",
            "D_main_800009F0": "extern f32 D_main_800009F0;",
            "curSeqIdByte": "extern u8 curSeqIdByte;",
            "gSomeBss": "extern u8 gSomeBss[];",
        }
        rows = {r[0]: r for r in gds.build_rows(sorted(decls), syms, sections, decls)}
        self.assertEqual(rows["strMenuAlpha"], ("strMenuAlpha", "rom", 1, 0x10C2D0 + 0xB20, 8))
        self.assertEqual(rows["D_main_800009F0"], ("D_main_800009F0", "rom", 4, 0x1040 + 0x5B0, 4))
        self.assertEqual(rows["curSeqIdByte"][1], "zero")
        self.assertEqual(rows["gSomeBss"][1], "zero")

    def test_render_round_trip(self):
        rows = [("a", "rom", 4, 16, 8), ("b", "zero", 1, 0, 256)]
        self.assertEqual(gds.parse_tsv(gds.render_tsv(rows)), rows)


if __name__ == "__main__":
    unittest.main()
