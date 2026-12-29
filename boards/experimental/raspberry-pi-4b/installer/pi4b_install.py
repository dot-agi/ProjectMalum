#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage a Raspberry Pi 4B boot folder. Does not write a macOS APFS install.

The Pi 5 installer stays the default. This board is experimental and needs --experimental.
"""
from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BOARD = HERE.parent
ROOT = BOARD.parents[2]
sys.path.insert(0, str(BOARD / "boot"))
sys.path.insert(0, str(HERE))
import pi4b_firmware  # noqa: E402
import pi4b_pack  # noqa: E402

CONFIG = BOARD / "config/config.pi4b.txt"
CMDLINE = BOARD / "config/cmdline.txt"


def stage(out: Path, cache: Path, offline: bool) -> None:
    firmware = cache / "firmware-pi4b"
    if not pi4b_firmware.cached(firmware):
        if offline:
            raise SystemExit(f"Pi 4B firmware is not in {firmware}; run without --offline once")
        pi4b_firmware.fetch(firmware)
    else:
        for name in pi4b_firmware.FILES:
            pi4b_firmware.verify(name, (firmware / name).read_bytes())

    out.mkdir(parents=True, exist_ok=True)
    for name in pi4b_firmware.FILES:
        shutil.copyfile(firmware / name, out / name)
    shutil.copyfile(CONFIG, out / "config.txt")
    shutil.copyfile(CMDLINE, out / "cmdline.txt")
    pi4b_pack.pack(out / pi4b_pack.KERNEL, cache / "pi4b-build")
    print(f"[PI4B] staged boot files in {out}")
    print("[PI4B] This folder is not a macOS install. The stub halts on Cortex-A72.")
    print("[PI4B] BLOCKED: 16 KiB pages, LSE, ARMv8.2, APFS root, USB, Ethernet, Wi-Fi, HDMI, Metal.")


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--experimental", action="store_true", help="required: this board may not start macOS")
    ap.add_argument("--boot-only", action="store_true", help="write the Pi 4B boot files")
    ap.add_argument("--out", type=Path, help="directory that will hold the boot files")
    ap.add_argument("--cache", type=Path, default=ROOT / "build/install")
    ap.add_argument("--offline", action="store_true")
    ap.add_argument("--disk", help="rejected: a Pi 4B macOS drive is not supported")
    args = ap.parse_args(argv)
    if not args.experimental:
        raise SystemExit("raspberry-pi-4b is experimental and may not start at all. Add --experimental.")
    if args.disk:
        raise SystemExit(
            "BLOCKED: refusing to erase a drive for Pi 4B. Cortex-A72 cannot run the 16 KiB vma2 kernel. "
            "Use --boot-only --out DIR to stage firmware and the halt stub."
        )
    if not args.boot_only or not args.out:
        raise SystemExit(
            "Pi 4B cannot follow the Pi 5 macOS install yet. "
            "Stage the boot files with: --board raspberry-pi-4b --experimental --boot-only --out DIR"
        )
    stage(args.out.expanduser(), args.cache.expanduser(), args.offline)
    return 0


if __name__ == "__main__":
    sys.exit(main())
