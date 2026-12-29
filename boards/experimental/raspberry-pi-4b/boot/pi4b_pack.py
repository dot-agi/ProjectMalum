#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build the Pi 4B kernel8.img bring-up stub. Does not pack an Apple kernelcache."""
from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(ROOT / "core/kernel"))
import clang_tools  # noqa: E402

KERNEL = "kernel8.img"
LOAD = 0x80000
SOURCES = (HERE / "pi4b_el2.S", HERE / "pi4b_el2.c")
SCRIPT = (HERE / "pi4b_el2.ld").read_text(encoding="utf-8")
FLAGS = [
    "-ffreestanding",
    "-nostdlib",
    "-fno-builtin",
    "-fno-stack-protector",
    "-mstrict-align",
    "-mcpu=cortex-a72",
    "-Os",
    "-Wall",
    "-Wextra",
    "-Werror",
]


def build_stub(work: Path) -> bytes:
    work.mkdir(parents=True, exist_ok=True)
    if clang_tools.enabled():
        linked = clang_tools.build(work, list(SOURCES), FLAGS, SCRIPT)
        extra = [n for n, s in linked.sections.items() if n not in (".text", ".rodata", ".data", ".bss") and s[2]]
        if extra:
            raise SystemExit(f"Pi 4B stub has unexpected sections: {', '.join(extra)}")
        blob = linked.binary()
        start = min(addr for addr, data, size, nobits in linked.sections.values() if not nobits and data)
        if start != LOAD:
            raise SystemExit(f"Pi 4B stub starts at {start:#x}, firmware loads {LOAD:#x}")
        return blob
    elf = work / "pi4b_el2.elf"
    cc = "aarch64-linux-gnu-gcc" if shutil.which("aarch64-linux-gnu-gcc") else "clang"
    cmd = [cc]
    if cc == "clang":
        cmd.append("--target=aarch64-none-elf")
    subprocess.run([*cmd, *FLAGS, "-Wl,--build-id=none", "-Wl,-T," + str(HERE / "pi4b_el2.ld"),
                    *[str(s) for s in SOURCES], "-o", str(elf)], check=True)
    binary = work / "pi4b_el2.bin"
    objcopy = "aarch64-linux-gnu-objcopy" if cc != "clang" else "llvm-objcopy"
    subprocess.run([objcopy, "-O", "binary", str(elf), str(binary)], check=True)
    return binary.read_bytes()


def pack(out: Path, work: Path) -> Path:
    blob = build_stub(work)
    if not blob:
        raise SystemExit("Pi 4B stub is empty")
    if len(blob) > 0x10000:
        raise SystemExit(f"Pi 4B stub is {len(blob)} bytes; it must stay inside the first 64 KiB")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(blob)
    print(f"[PI4B] wrote {out} ({len(blob)} bytes) load {LOAD:#x}")
    print("[PI4B] BLOCKED: this image halts on Cortex-A72. It is not a macOS kernel.")
    return out


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=ROOT / "build/work" / KERNEL)
    ap.add_argument("--work", type=Path, default=ROOT / "build/pi4b")
    ap.add_argument("--kc", type=Path, help="rejected: packing vma2 for Pi 4B is blocked")
    args = ap.parse_args(argv)
    if args.kc:
        raise SystemExit(
            "BLOCKED: packing macOS 27.2.1 vma2 for Pi 4B needs 16 KiB pages, LSE and ARMv8.2. "
            "Cortex-A72 has none of those. This packer only writes the EL2 halt stub."
        )
    pack(args.out, args.work)
    return 0


if __name__ == "__main__":
    sys.exit(main())
