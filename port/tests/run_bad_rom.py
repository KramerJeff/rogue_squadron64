import pathlib
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory() as tmp:
    rom = pathlib.Path(tmp) / "bad.v64"
    rom.write_bytes(bytes([0x37, 0x80, 0x40, 0x12]))
    r = subprocess.run([sys.argv[1], "--rom", str(rom)], capture_output=True, text=True)
    if r.returncode != 2 or "byte-swapped" not in r.stderr:
        print(f"exit {r.returncode}: {r.stderr}")
        sys.exit(1)
