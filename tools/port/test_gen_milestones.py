import importlib.util
import pathlib
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parents[1]
spec = importlib.util.spec_from_file_location("gen_milestones", HERE / "gen_milestones.py")
gen_milestones = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen_milestones)


def write(root, rel, text):
    path = root / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


class FindTest(unittest.TestCase):
    def test_real_tree_has_the_script_milestones(self):
        names = gen_milestones.find_milestones(REPO)
        for name in ("title_screen", "account_select", "bridge", "hangar_launch"):
            self.assertIn(name, names)

    def test_real_tree_has_the_demo_milestones(self):
        names = gen_milestones.find_milestones(REPO)
        for name in ("demo_start", "level_cutscene", "mission_start", "mission_frame"):
            self.assertIn(name, names)

    def test_literal_and_variable_calls(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            write(root, "port/patches/src/a.c.patch",
                  "--- a/src/a.c\n+++ b/src/a.c\n@@ -1 +1,9 @@\n"
                  "+    rs64_milestone(\"alpha\");\n"
                  "-    rs64_milestone(\"removed\");\n"
                  "+    switch (s) {\n"
                  "+    case 1:\n"
                  "+        name = \"beta\";\n"
                  "+        break;\n"
                  "+    }\n"
                  "+    rs64_milestone(name);\n")
            write(root, "port/src/b.c", "void f(void) {\n    rs64_milestone(\"gamma\");\n}\n")
            write(root, "port/src/c.c", "void rs64_milestone(const char *name) {\n    other = \"not_one\";\n}\n")
            self.assertEqual(gen_milestones.find_milestones(root), ["alpha", "beta", "gamma"])

    def test_no_milestones_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            write(root, "port/src/a.c", "int x;\n")
            out = root / "milestones.c"
            r = subprocess.run([sys.executable, "-B", str(HERE / "gen_milestones.py"), str(root), str(out)],
                               capture_output=True, text=True)
            self.assertNotEqual(r.returncode, 0)
            self.assertIn("no milestones", r.stderr)
            self.assertFalse(out.exists())


class SourceTest(unittest.TestCase):
    def test_source_lists_each_name_then_null(self):
        text = gen_milestones.render(["alpha", "beta"])
        self.assertIn('"alpha",\n', text)
        self.assertIn('"beta",\n', text)
        self.assertIn("NULL", text)
        self.assertIn("rs64_milestone_names[]", text)


if __name__ == "__main__":
    unittest.main()
