import os
import pathlib
import stat
import subprocess
import sys
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).with_name("modern-asn64.py")


def preprocess(source: str) -> str:
    with tempfile.TemporaryDirectory() as directory:
        root = pathlib.Path(directory)
        captured = root / "captured.s"
        fake_assembler = root / "fake_as.sh"
        fake_assembler.write_text('#!/bin/sh\ncat > "$ASN64_TEST_OUT"\n')
        fake_assembler.chmod(fake_assembler.stat().st_mode | stat.S_IEXEC)
        input_file = root / "input.s"
        input_file.write_text(source)
        environment = dict(os.environ, ASN64_TEST_OUT=str(captured))
        subprocess.run(
            [sys.executable, str(SCRIPT), str(fake_assembler), str(input_file)],
            check=True,
            env=environment,
        )
        return captured.read_text()


def instructions(output: str) -> list:
    lines = [" ".join(line.split()) for line in output.splitlines()]
    return [line for line in lines if line and not line.startswith(".") and not line.startswith("addu \\")
            and not line.startswith("bgez $0, \\")]


class IndexedSymbolLoadTest(unittest.TestCase):
    def test_indexed_byte_load_goes_through_at(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tlbu\t$2,A($4)\n"))
        self.assertEqual(
            output,
            ["lui $at, %hi(A)", "addu $at, $at, $4", "lbu $2, %lo(A)($at)"],
        )

    def test_indexed_word_load_keeps_symbol_offset(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tlw\t$2,T+4($4)\n"))
        self.assertEqual(
            output,
            ["lui $at, %hi(T+4)", "addu $at, $at, $4", "lw $2, %lo(T+4)($at)"],
        )

    def test_indexed_halfword_load_goes_through_at(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tlh\t$2,C($4)\n"))
        self.assertEqual(
            output,
            ["lui $at, %hi(C)", "addu $at, $at, $4", "lh $2, %lo(C)($at)"],
        )

    def test_plain_symbol_load_is_unchanged(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tlw\t$2,B+12\n"))
        self.assertEqual(output, ["lw $2,B+12"])

    def test_register_offset_load_is_unchanged(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tlw\t$2,4($4)\n"))
        self.assertEqual(output, ["lw $2,4($4)"])

    def test_explicit_lo_relocation_load_is_unchanged(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tlw\t$2,%lo(B+12)($2)\n"))
        self.assertEqual(output, ["lw $2,%lo(B+12)($2)"])

    def test_indexed_store_is_unchanged(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tsb\t$5,A($4)\n"))
        self.assertEqual(output, ["sb $5,A($4)"])


class UnsignedRemainderTest(unittest.TestCase):
    def test_remu_expands_with_zero_check_and_mfhi(self):
        output = instructions(preprocess("\t.set\tnoreorder\n\tremu\t$2,$3,$2\n"))
        self.assertEqual(
            output,
            ["divu $0,$3,$2", "bnez $2,BRANCH_LABEL_0", "nop", "break 0x7", "BRANCH_LABEL_0:", "mfhi $2"],
        )


if __name__ == "__main__":
    unittest.main()
