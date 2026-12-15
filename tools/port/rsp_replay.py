import argparse
import os
import pathlib
import shutil
import struct
import subprocess
import sys

TEXT_OFFSET = 0x9ABE0
TEXT_SIZE = 0xF80
TEXT_ADDRESS = 0x04001080
DATA_OFFSET = 0xA5A00
DATA_SIZE = 0x320
BLOCK_SIZE = 0xA10
RECORD_SIZE = 0x50
RECORDS = 32
KEEP_CAPTURES = 32


def parse_capture(data):
    if data[:8] != b"RS64AUD1":
        raise ValueError("not an RS64AUD1 capture")
    fields = struct.unpack_from(">16I", data, 8)
    count = struct.unpack_from(">I", data, 72)[0]
    at = 76
    regions = []
    for _ in range(count):
        addr, size = struct.unpack_from(">II", data, at)
        regions.append((addr, data[at + 8:at + 8 + size]))
        at += 8 + size
    return {"type": fields[0], "data_ptr": fields[12], "data_size": fields[13], "regions": regions}


def region_at(cap, addr):
    for start, data in cap["regions"]:
        if start <= addr < start + len(data):
            return data[addr - start:]
    return None


def output_slots(cap):
    blocks = region_at(cap, cap["data_ptr"])
    slots = []
    if blocks is None:
        return slots
    for b in range(cap["data_size"]):
        base = b * BLOCK_SIZE
        for r in range(RECORDS):
            off = base + 0x10 + r * RECORD_SIZE + 0x44
            if off + 4 > len(blocks):
                break
            slot = struct.unpack_from(">I", blocks, off)[0]
            if slot:
                slots.append(slot)
                break
    return slots


def parse_replay(data):
    if data[:8] != b"RS64RPL1":
        raise ValueError("not an RS64RPL1 replay")
    count = struct.unpack_from(">I", data, 8)[0]
    at = 12
    ranges = []
    for _ in range(count):
        addr, size = struct.unpack_from(">II", data, at)
        ranges.append((addr, data[at + 8:at + 8 + size]))
        at += 8 + size
    return ranges


def covered(ranges, start, end):
    pos = start
    for addr, data in sorted(ranges):
        if addr <= pos < addr + len(data):
            pos = addr + len(data)
        if pos >= end:
            return True
    return pos >= end


def tool_paths(root):
    out = root / "build" / "rsp_replay"
    return {
        "out": out,
        "rom": pathlib.Path(os.environ.get("RS64_ROM", root / "rogue_squadron.z64")),
        "rsprecomp": pathlib.Path(os.environ.get("RS64_RSPRECOMP", os.path.expanduser("~/ppl-tools/N64Recomp-build/RSPRecomp"))),
        "runtime": pathlib.Path(os.environ.get("RS64_MODERN_RUNTIME", os.path.expanduser("~/ppl-tools/N64ModernRuntime"))),
        "cxx": os.environ.get("RS64_CXX", "clang++"),
        "main": root / "port" / "tests" / "rsp_replay" / "main.cpp",
    }


def write_toml(path, rom, output):
    path.write_text(
        f"text_offset = 0x{TEXT_OFFSET:X}\n"
        f"text_size = 0x{TEXT_SIZE:X}\n"
        f"text_address = 0x{TEXT_ADDRESS:08X}\n"
        f'rom_file_path = "{rom}"\n'
        f'output_file_path = "{output}"\n'
        'output_function_name = "aspMain"\n'
    )


def write_data_inc(path, rom):
    data = rom.read_bytes()[DATA_OFFSET:DATA_OFFSET + DATA_SIZE]
    path.write_text(",".join(str(b) for b in data) + "\n")


def build(root):
    p = tool_paths(root)
    if not p["rom"].is_file() or not p["rsprecomp"].is_file():
        return None
    if not (p["runtime"] / "librecomp" / "include" / "librecomp" / "rsp.hpp").is_file():
        return None
    out = p["out"]
    out.mkdir(parents=True, exist_ok=True)
    toml = out / "aspMain.toml"
    write_toml(toml, p["rom"].resolve(), (out / "gen" / "aspMain.cpp").resolve())
    (out / "gen").mkdir(exist_ok=True)
    subprocess.run([str(p["rsprecomp"]), str(toml)], check=True, capture_output=True)
    write_data_inc(out / "gen" / "aspMain_data.inc", p["rom"])
    tool = out / "replay"
    rt = p["runtime"]
    cmd = [p["cxx"], "-std=c++20", "-O1", "-w", "-msse4.1",
           "-I", str(out / "gen"),
           "-I", str(rt / "librecomp" / "include"),
           "-I", str(rt / "librecomp" / "include" / "librecomp"),
           "-I", str(rt / "N64Recomp" / "include"),
           "-I", str(rt / "ultramodern" / "include"),
           str(p["main"]), "-o", str(tool)]
    subprocess.run(cmd, check=True)
    return tool


def captures_with_voices(root):
    keep = root / "build" / "rsp_replay" / "capture"
    if keep.is_dir() and any(keep.iterdir()):
        return sorted(keep.glob("task_*.bin"))
    rs64 = root / "build" / "native" / "rs64"
    rom = tool_paths(root)["rom"]
    if not rs64.is_file() or not rom.is_file():
        return []
    every = root / "build" / "rsp_replay" / "capture_all"
    shutil.rmtree(every, ignore_errors=True)
    every.mkdir(parents=True)
    save = root / "build" / "rsp_replay" / "save"
    save.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, RS64_AUDIO_CAPTURE=str(every))
    subprocess.run([str(rs64), "--rom", str(rom), "--save-dir", str(save), "--exit-at", "title_screen",
                    "--headless", "--timeout", "150"], env=env, capture_output=True)
    keep.mkdir(parents=True, exist_ok=True)
    kept = 0
    for path in sorted(every.glob("task_*.bin")):
        if kept < KEEP_CAPTURES and output_slots(parse_capture(path.read_bytes())):
            shutil.move(str(path), str(keep / path.name))
            kept += 1
    shutil.rmtree(every, ignore_errors=True)
    return sorted(keep.glob("task_*.bin"))


def main(argv):
    ap = argparse.ArgumentParser(description="Build the local replay of the original audio microcode")
    ap.add_argument("--root", default=str(pathlib.Path(__file__).resolve().parent.parent.parent))
    ap.add_argument("--captures", action="store_true", help="also make captures with voices if none are kept")
    args = ap.parse_args(argv)
    root = pathlib.Path(args.root)
    tool = build(root)
    if tool is None:
        print("rsp_replay: ROM, RSPRecomp or N64ModernRuntime missing")
        return 77
    print(tool)
    if args.captures:
        print(len(captures_with_voices(root)), "captures")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
