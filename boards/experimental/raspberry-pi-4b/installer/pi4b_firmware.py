# SPDX-License-Identifier: MIT
"""Pinned Raspberry Pi 4B boot firmware. Same firmware commit as the Pi 5 device trees."""
from __future__ import annotations

import hashlib
import urllib.request
from pathlib import Path

FIRMWARE_URL = "https://raw.githubusercontent.com/raspberrypi/firmware/65b6a5a78b5b8e9e9f1832ade0bb8749bca72c98/boot/"
FILES = {
    "start4.elf": ("b9c512d0dd89c294a019e648ae9d6c7651177de151e0a72be5ffb157a6cbdcd7", 2235008),
    "fixup4.dat": ("c7ef88436750a443456256b3565341032969dfc985e141def01c87db3821beea", 5366),
    "start4cd.elf": ("ed0b743954a5379de9b34383a762830396183814c385c46e7c109242400e30cb", 719996),
    "fixup4cd.dat": ("35bc1b1e28cbb8ce0b8b6ffbc9bf879d135ff8cd5f85937a1dddf9908fe6b3ff", 2887),
    "start4db.elf": ("ca44e020e5b0572038dda05ebfd5b75631371ff0c5bf7304a1fec0920836824a", 3725352),
    "fixup4db.dat": ("2d5efc38f0e9b3a28a8b0e86a16ad9fd0f7064457f4464cc444b0d27d5aa1955", 8360),
    "start4x.elf": ("33e741106603979a1241c84914678a3c6b0c43e1c2bdb1780131507a309f052e", 2982344),
    "fixup4x.dat": ("18af4319815f129b5df54555aae9d4e6a682fa706fb3cf3f988fd91196b0ff65", 8360),
    "bcm2711-rpi-4-b.dtb": ("9b572c00662cd3acab6a2b1ae5187bfb30faa78c3d3f0ded17e6910a5541d8fb", 56431),
}


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def verify(name: str, data: bytes) -> None:
    digest, size = FILES[name]
    if len(data) != size or sha256(data) != digest:
        raise SystemExit(f"{name} does not match the pinned Pi 4B firmware")


def cached(directory: Path) -> bool:
    return all((directory / name).is_file() for name in FILES)


def fetch(directory: Path) -> list[str]:
    directory.mkdir(parents=True, exist_ok=True)
    for name, (digest, size) in FILES.items():
        path = directory / name
        if path.is_file():
            data = path.read_bytes()
            if len(data) == size and sha256(data) == digest:
                continue
        with urllib.request.urlopen(FIRMWARE_URL + name, timeout=60) as response:
            data = response.read()
        verify(name, data)
        path.write_bytes(data)
    return list(FILES)
