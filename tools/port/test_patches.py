import importlib.util
import os
import pathlib
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent


def load():
    spec = importlib.util.spec_from_file_location("patches", HERE / "patches.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


patches = load()

PATCH_A = """--- a/src/a.c
+++ b/src/a.c
@@ -1,3 +1,3 @@
 int a(void) {
-    return 1;
+    return 2;
 }
"""

BAD_PATCH_A = """--- a/src/a.c
+++ b/src/a.c
@@ -1,3 +1,3 @@
 int a(void) {
-    return 7;
+    return 8;
 }
"""

FUZZY_PATCH_A = """--- a/src/a.c
+++ b/src/a.c
@@ -1,3 +1,3 @@
 int x(void) {
-    return 1;
+    return 2;
 }
"""

A_TEXT = "int a(void) {\n    return 1;\n}\n"
B_TEXT = "int b(void) {\n    return 0;\n}\n"


class Fixture:
    def __init__(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = pathlib.Path(self.tmp.name)
        self.repo = root / "repo"
        self.patch_dir = root / "patches"
        self.out = root / "out"
        (self.repo / "src").mkdir(parents=True)
        (self.repo / "include").mkdir()
        self.patch_dir.mkdir()
        (self.repo / "src" / "a.c").write_text(A_TEXT)
        (self.repo / "src" / "b.c").write_text(B_TEXT)
        (self.repo / "include" / "h.h").write_text("#define H 1\n")

    def add_patch(self, rel, text):
        path = self.patch_dir / (rel + ".patch")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def close(self):
        self.tmp.cleanup()


class ApplyTest(unittest.TestCase):
    def setUp(self):
        self.f = Fixture()

    def tearDown(self):
        self.f.close()

    def test_apply_changes_patched_file(self):
        self.f.add_patch("src/a.c", PATCH_A)
        self.assertEqual(patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out), [])
        self.assertIn("return 2;", (self.f.out / "src" / "a.c").read_text())
        self.assertEqual((self.f.out / "src" / "b.c").read_text(), B_TEXT)
        self.assertTrue((self.f.out / "include" / "h.h").exists())

    def test_apply_keeps_mtime_of_unchanged_files(self):
        self.f.add_patch("src/a.c", PATCH_A)
        patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out)
        before = {p: p.stat().st_mtime_ns for p in self.f.out.rglob("*") if p.is_file()}
        patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out)
        after = {p: p.stat().st_mtime_ns for p in self.f.out.rglob("*") if p.is_file()}
        self.assertEqual(before, after)

    def test_apply_removes_deleted_source(self):
        patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out)
        (self.f.repo / "src" / "b.c").unlink()
        patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out)
        self.assertFalse((self.f.out / "src" / "b.c").exists())

    def test_failing_patch_is_reported_and_out_untouched(self):
        patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out)
        self.f.add_patch("src/a.c", BAD_PATCH_A)
        self.assertEqual(patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out), ["src/a.c.patch"])
        self.assertEqual((self.f.out / "src" / "a.c").read_text(), A_TEXT)


    def test_patch_whose_context_differs_fails(self):
        self.f.add_patch("src/a.c", FUZZY_PATCH_A)
        self.assertEqual(patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out), ["src/a.c.patch"])


class SaveTest(unittest.TestCase):
    def setUp(self):
        self.f = Fixture()

    def tearDown(self):
        self.f.close()

    def test_save_then_apply_round_trips(self):
        edited = pathlib.Path(self.f.tmp.name) / "edited"
        (edited / "src").mkdir(parents=True)
        new_text = A_TEXT.replace("return 1;", "return 3;\n    /* x */")
        (edited / "src" / "a.c").write_text(new_text)
        path = patches.save_patch(self.f.repo, self.f.patch_dir, edited, "src/a.c")
        self.assertEqual(path, self.f.patch_dir / "src" / "a.c.patch")
        self.assertIn("--- a/src/a.c", path.read_text())
        self.assertEqual(patches.apply_patches(self.f.repo, self.f.patch_dir, self.f.out), [])
        self.assertEqual((self.f.out / "src" / "a.c").read_text(), new_text)

    def test_save_without_difference_removes_patch(self):
        self.f.add_patch("src/a.c", PATCH_A)
        edited = pathlib.Path(self.f.tmp.name) / "edited"
        (edited / "src").mkdir(parents=True)
        (edited / "src" / "a.c").write_text(A_TEXT)
        self.assertIsNone(patches.save_patch(self.f.repo, self.f.patch_dir, edited, "src/a.c"))
        self.assertFalse((self.f.patch_dir / "src" / "a.c.patch").exists())


class SplitTest(unittest.TestCase):
    def test_split_diff(self):
        text = (
            "diff --git a/src/a.c b/src/a.c\n"
            "index 1111111..2222222 100644\n" + PATCH_A +
            "diff --git a/include/new.h b/include/new.h\n"
            "new file mode 100644\n"
            "index 0000000..3333333\n"
            "--- /dev/null\n"
            "+++ b/include/new.h\n"
            "@@ -0,0 +1 @@\n"
            "+#define NEW 1\n"
        )
        parts = patches.split_diff(text)
        self.assertEqual(sorted(parts), ["!new:include/new.h", "src/a.c"])
        self.assertTrue(parts["src/a.c"].startswith("--- a/src/a.c\n"))
        self.assertIn("+    return 2;", parts["src/a.c"])


class CliTest(unittest.TestCase):
    def test_check_cli_exit_code(self):
        f = Fixture()
        try:
            f.add_patch("src/a.c", BAD_PATCH_A)
            env = dict(os.environ, PATCH_REPO=str(f.repo), PATCH_DIR=str(f.patch_dir))
            r = subprocess.run([sys.executable, "-B", str(HERE / "patches.py"), "check"],
                               env=env, capture_output=True, text=True)
            self.assertEqual(r.returncode, 1)
            self.assertIn("src/a.c.patch", r.stdout + r.stderr)
        finally:
            f.close()


if __name__ == "__main__":
    unittest.main()
