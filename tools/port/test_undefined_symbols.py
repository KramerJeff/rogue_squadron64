import contextlib
import importlib.util
import io
import pathlib
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parent


def load():
    spec = importlib.util.spec_from_file_location("undefined_symbols", HERE / "undefined_symbols.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


us = load()

TABLES = {
    "libultra": {"osRecvMesg", "bcopy"},
    "hand_written_asm": {"musyxSynthFrame", "zmemcpy"},
    "asm_rodata": {"D_main_80030000"},
    "linker": {"gFrameBufferEnd"},
    "libc": {"memcpy", "bcopy"},
}


class ClassifyTest(unittest.TestCase):
    def test_libultra(self):
        self.assertEqual(us.classify("osRecvMesg", TABLES), "libultra")

    def test_hand_written_asm(self):
        self.assertEqual(us.classify("musyxSynthFrame", TABLES), "hand_written_asm")

    def test_linker_suffix(self):
        self.assertEqual(us.classify("mission_overlay_ROM_START", TABLES), "linker")

    def test_linker_script_symbol(self):
        self.assertEqual(us.classify("gFrameBufferEnd", TABLES), "linker")

    def test_libc(self):
        self.assertEqual(us.classify("memcpy", TABLES), "libc")

    def test_libc_wins_over_libultra(self):
        self.assertEqual(us.classify("bcopy", TABLES), "libc")

    def test_asm_rodata(self):
        self.assertEqual(us.classify("D_main_80030000", TABLES), "asm_rodata")

    def test_other(self):
        self.assertEqual(us.classify("someUnknown", TABLES), "other")


class RenderTest(unittest.TestCase):
    def test_sorted_with_counts(self):
        text = us.render({"libc": {"strlen", "memcpy"}, "other": set()})
        self.assertIn("## libc (2)", text)
        self.assertLess(text.index("`memcpy`"), text.index("`strlen`"))
        self.assertIn("## other (0)", text)

    def test_other_entries_carry_their_note(self):
        text = us.render({"other": {"rspbootTextStart"}})
        self.assertIn("- `rspbootTextStart`: " + us.OTHER_NOTES["rspbootTextStart"], text)

    def test_other_entry_without_note_says_so(self):
        text = us.render({"other": {"brandNewSymbol"}})
        self.assertIn("- `brandNewSymbol`: no note yet", text)


class GameObjectsTest(unittest.TestCase):
    def test_reads_only_listed_objects(self):
        with tempfile.TemporaryDirectory() as d:
            build = pathlib.Path(d)
            obj_dir = build / "CMakeFiles" / "rs64_game.dir"
            obj_dir.mkdir(parents=True)
            (obj_dir / "kept.c.o").write_bytes(b"")
            (obj_dir / "stale.c.o").write_bytes(b"")
            (build / us.OBJECT_LIST).write_text(str(obj_dir / "kept.c.o") + "\n", encoding="utf-8")
            self.assertEqual(us.game_objects(build), [obj_dir / "kept.c.o"])

    def test_missing_list_stops(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaises(SystemExit):
                us.game_objects(pathlib.Path(d))


class PortSubtractTest(unittest.TestCase):
    def test_port_and_rom_backed_symbols_are_done(self):
        tsv = "strA\trom\t1\t0x10\t4\ngZ\tzero\t1\t0x0\t256\n"
        self.assertEqual(us.rom_backed_names(tsv), {"strA"})
        self.assertEqual(us.remaining({"osGetTime", "strA", "gZ", "guScale"}, {"osGetTime"}, {"strA"}),
                         {"gZ", "guScale"})

    def test_port_objects_optional(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(us.port_objects(pathlib.Path(d)), [])


class TablesTest(unittest.TestCase):
    def test_real_tables(self):
        t = us.build_tables(us.REPO)
        self.assertEqual(us.classify("zmemcpy", t), "hand_written_asm")
        self.assertEqual(us.classify("D_B0144340", t), "linker")
        self.assertEqual(us.classify("fabsf", t), "libc")
        self.assertEqual(us.classify("osRecvMesg", t), "libultra")


class CheckTest(unittest.TestCase):
    def test_check_fails_when_file_differs(self):
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "list.md"
            path.write_text("old\n", encoding="utf-8")
            self.assertEqual(us.check("new\n", path), 1)

    def test_check_passes_when_file_matches(self):
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "list.md"
            path.write_text("same\n", encoding="utf-8")
            self.assertEqual(us.check("same\n", path), 0)

    def test_check_fails_when_file_missing(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(us.check("x\n", pathlib.Path(d) / "missing.md"), 1)


class RequireEmptyTest(unittest.TestCase):
    def test_empty_class_passes(self):
        out = io.StringIO()
        self.assertEqual(us.require_empty({"hand_written_asm": set()}, "hand_written_asm", out), 0)
        self.assertEqual(out.getvalue(), "")

    def test_class_with_entries_fails_and_names_them(self):
        out = io.StringIO()
        status = us.require_empty({"hand_written_asm": {"decrypt_ns_hmt", "__udivdi3"}}, "hand_written_asm", out)
        self.assertEqual(status, 1)
        self.assertIn("__udivdi3", out.getvalue())
        self.assertIn("decrypt_ns_hmt", out.getvalue())

    def test_unknown_class_exits_2(self):
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(us.main(["--require-empty", "bogus", "/nonexistent"]), 2)

    def test_missing_class_argument_exits_2(self):
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(us.main(["--require-empty"]), 2)


if __name__ == "__main__":
    unittest.main()
